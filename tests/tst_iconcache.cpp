// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "storage/IconCache.h"

#include <QBuffer>
#include <QImage>
#include <QNetworkCacheMetaData>
#include <QNetworkDiskCache>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QScopedPointer>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>

using Salama::IconCache;

namespace {

QByteArray png()
{
    QImage image(2, 2, QImage::Format_RGB32);
    image.fill(Qt::red);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    return bytes;
}

class IconSite : public QObject
{
public:
    explicit IconSite(QByteArray status)
        : m_status(std::move(status))
    {
        m_listening = m_server.listen(QHostAddress::LocalHost);
        connect(&m_server, &QTcpServer::newConnection, this, [this]() {
            while (QTcpSocket *socket = m_server.nextPendingConnection()) {
                connect(socket, &QTcpSocket::readyRead, this, [this, socket]() { answer(socket); });
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            }
        });
    }

    bool isListening() const
    {
        return m_listening;
    }

    QUrl icon() const
    {
        return QUrl(QStringLiteral("http://127.0.0.1:%1/favicon.png").arg(m_server.serverPort()));
    }

    int requests() const
    {
        return m_requests;
    }

private:
    void answer(QTcpSocket *socket)
    {
        socket->readAll();
        ++m_requests;
        const QByteArray body = png();
        socket->write("HTTP/1.1 " + m_status +
                      "\r\nContent-Type: image/png\r\n"
                      "Cache-Control: no-cache, max-age=0, must-revalidate\r\n"
                      "Pragma: no-cache\r\nExpires: 0\r\nConnection: close\r\nContent-Length: " +
                      QByteArray::number(body.size()) + "\r\n\r\n" + body);
        socket->disconnectFromHost();
    }

    QTcpServer m_server;
    QByteArray m_status;
    bool m_listening = false;
    int m_requests = 0;
};

}

class tst_iconcache : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void iconIsFetchedOnce();
    void missingIconIsAskedForOnce_data();
    void missingIconIsAskedForOnce();
    void troubleIsNotKept();
    void iconIsFetchedAgainAfterAMonth();
    void clearsWhatCameSince();
    void clearsEverything();
    void scriptsGetFreshAnswers();

private:
    QString show(const QUrl &icon) const;

    QScopedPointer<QTemporaryDir> m_dir;
};

void tst_iconcache::init()
{
    m_dir.reset(new QTemporaryDir);
    QVERIFY(m_dir->isValid());
}

QString tst_iconcache::show(const QUrl &icon) const
{
    IconCache cache(m_dir->path());
    QQmlEngine engine;
    engine.setNetworkAccessManagerFactory(&cache);
    QQmlComponent component(&engine);
    component.setData("import QtQuick 2.6\n"
                      "Image { cache: false\n"
                      "property string state: status === Image.Ready ? 'shown'\n"
                      ": status === Image.Error ? 'none' : '' }",
                      QUrl());
    QScopedPointer<QObject> image(component.create());
    if (image.isNull()) {
        return component.errorString();
    }
    image->setProperty("source", icon);
    const auto state = [&image]() { return image->property("state").toString(); };
    return QTest::qWaitFor([&state]() { return !state().isEmpty(); }, 10000)
               ? state()
               : QStringLiteral("still loading");
}

void tst_iconcache::iconIsFetchedOnce()
{
    const IconSite site("200 OK");
    QVERIFY(site.isListening());
    QCOMPARE(show(site.icon()), QStringLiteral("shown"));
    QCOMPARE(site.requests(), 1);
    QCOMPARE(show(site.icon()), QStringLiteral("shown"));
    QCOMPARE(site.requests(), 1);
}

void tst_iconcache::missingIconIsAskedForOnce_data()
{
    QTest::addColumn<QByteArray>("status");
    QTest::newRow("not found") << QByteArray("404 Not Found");
    QTest::newRow("gone") << QByteArray("410 Gone");
}

void tst_iconcache::missingIconIsAskedForOnce()
{
    QFETCH(QByteArray, status);
    const IconSite site(status);
    QVERIFY(site.isListening());
    QCOMPARE(show(site.icon()), QStringLiteral("none"));
    QCOMPARE(site.requests(), 1);
    QCOMPARE(show(site.icon()), QStringLiteral("none"));
    QCOMPARE(site.requests(), 1);
}

void tst_iconcache::troubleIsNotKept()
{
    const IconSite site("503 Service Unavailable");
    QVERIFY(site.isListening());
    QCOMPARE(show(site.icon()), QStringLiteral("none"));
    QCOMPARE(site.requests(), 1);
    QCOMPARE(show(site.icon()), QStringLiteral("none"));
    QCOMPARE(site.requests(), 2);
}

void tst_iconcache::iconIsFetchedAgainAfterAMonth()
{
    const IconSite site("200 OK");
    QVERIFY(site.isListening());
    const QDateTime before = QDateTime::currentDateTimeUtc();
    show(site.icon());
    QCOMPARE(site.requests(), 1);
    {
        QNetworkDiskCache kept;
        kept.setCacheDirectory(m_dir->path());
        QNetworkCacheMetaData entry = kept.metaData(site.icon());
        QVERIFY(entry.isValid());
        const qint64 days = before.daysTo(entry.expirationDate());
        QVERIFY(days >= IconCache::DaysKept && days <= IconCache::DaysKept + 1);
        entry.setExpirationDate(before.addSecs(-60));
        kept.updateMetaData(entry);
    }
    show(site.icon());
    QCOMPARE(site.requests(), 2);
}

void tst_iconcache::clearsWhatCameSince()
{
    const IconSite site("200 OK");
    QVERIFY(site.isListening());
    IconCache cache(m_dir->path());
    show(site.icon());
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const qint64 hour = 3600000;
    cache.clearSince(double(now + hour));
    show(site.icon());
    QCOMPARE(site.requests(), 1);
    cache.clearSince(double(now - hour));
    show(site.icon());
    QCOMPARE(site.requests(), 2);
}

void tst_iconcache::clearsEverything()
{
    const IconSite site("200 OK");
    QVERIFY(site.isListening());
    show(site.icon());
    IconCache(m_dir->path()).clear();
    show(site.icon());
    QCOMPARE(site.requests(), 2);
}

void tst_iconcache::scriptsGetFreshAnswers()
{
    const IconSite site("200 OK");
    QVERIFY(site.isListening());
    IconCache cache(m_dir->path());
    QQmlEngine engine;
    engine.setNetworkAccessManagerFactory(&cache);
    QQmlComponent component(&engine);
    component.setData("import QtQml 2.2\n"
                      "QtObject { property int answers: 0\n"
                      "function ask(url) { var request = new XMLHttpRequest()\n"
                      "request.onreadystatechange = function () {\n"
                      "if (request.readyState === XMLHttpRequest.DONE) ++answers }\n"
                      "request.open('GET', url)\nrequest.send() } }",
                      QUrl());
    QScopedPointer<QObject> asker(component.create());
    QVERIFY2(asker, qPrintable(component.errorString()));
    for (int asked = 1; asked <= 2; ++asked) {
        QMetaObject::invokeMethod(asker.data(), "ask", Q_ARG(QVariant, site.icon().toString()));
        QTRY_COMPARE(asker->property("answers").toInt(), asked);
        QCOMPARE(site.requests(), asked);
    }
}

QTEST_MAIN(tst_iconcache)
#include "tst_iconcache.moc"
