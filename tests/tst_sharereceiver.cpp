// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "share/ShareReceiver.h"

#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QFile>
#include <QProcess>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QtTest>

using Salama::ShareReceiver;

class tst_sharereceiver : public QObject
{
    Q_OBJECT

private slots:
    void sharedUrl_data();
    void sharedUrl();
    void heldUntilReady();
    void notALinkIsDropped();
    void unwrapLeavesPlainValues();
    void noBusNoService();
    void openUrl_data();
    void openUrl();
    void linkFromAnotherAppKeepsOddCharacters_data();
    void linkFromAnotherAppKeepsOddCharacters();
    void openHeldUntilReady();
    void openWithoutUrlsRaises();
    void openAdaptorAnswersDesktopMethod();
    void desktopFileNamesMatch();
    void busCallsReachReceiver();
};

namespace {
QVariantMap browserShare(const QString &url)
{
    return {{QStringLiteral("mimeType"), QStringLiteral("text/x-url")},
            {QStringLiteral("resources"),
             QVariantList{QVariantMap{{QStringLiteral("type"), QStringLiteral("text/x-url")},
                                      {QStringLiteral("status"), url},
                                      {QStringLiteral("linkTitle"), QStringLiteral("A page")}}}},
            {QStringLiteral("title"), QStringLiteral("Share link")}};
}

QVariantMap dataShare(const QVariant &data)
{
    return {{QStringLiteral("resources"),
             QVariantList{QVariantMap{{QStringLiteral("name"), QStringLiteral("link")},
                                      {QStringLiteral("data"), data}}}}};
}

}

void tst_sharereceiver::sharedUrl_data()
{
    QTest::addColumn<QVariantMap>("arguments");
    QTest::addColumn<QString>("expected");

    QTest::newRow("browser's link") << browserShare(QStringLiteral("https://yle.fi/uutiset"))
                                    << QStringLiteral("https://yle.fi/uutiset");
    QTest::newRow("plain http") << browserShare(QStringLiteral("http://example.org/"))
                                << QStringLiteral("http://example.org/");
    QTest::newRow("spaces round it") << browserShare(QStringLiteral("  https://example.org/a \n"))
                                     << QStringLiteral("https://example.org/a");
    QTest::newRow("as data") << dataShare(QByteArray("https://example.org/b"))
                             << QStringLiteral("https://example.org/b");
    QTest::newRow("as text data") << dataShare(QStringLiteral("https://example.org/c"))
                                  << QStringLiteral("https://example.org/c");
    QTest::newRow("wrapped once more")
        << QVariantMap{{QStringLiteral("resources"),
                        QVariantList{
                            QVariantList{browserShare(QStringLiteral("https://example.org/d"))
                                             .value(QStringLiteral("resources"))
                                             .toList()
                                             .first()}}}}
        << QStringLiteral("https://example.org/d");
    QTest::newRow("words") << dataShare(QStringLiteral("Meet at six by the station")) << QString();
    QTest::newRow("words and a link")
        << dataShare(QStringLiteral("Look https://example.org/")) << QString();
    QTest::newRow("file") << browserShare(QStringLiteral("file:///etc/passwd")) << QString();
    QTest::newRow("javascript") << browserShare(QStringLiteral("javascript:alert(1)")) << QString();
    QTest::newRow("ftp, with a host")
        << browserShare(QStringLiteral("ftp://example.org/file")) << QString();
    QTest::newRow("tel") << browserShare(QStringLiteral("tel:+358401234567")) << QString();
    QTest::newRow("no host") << browserShare(QStringLiteral("https://")) << QString();
    QTest::newRow("no resources") << QVariantMap{} << QString();
    QTest::newRow("empty resources")
        << QVariantMap{{QStringLiteral("resources"), QVariantList{}}} << QString();
    QTest::newRow("empty wrapping")
        << QVariantMap{{QStringLiteral("resources"), QVariantList{QVariantList{}}}} << QString();
}

void tst_sharereceiver::sharedUrl()
{
    QFETCH(QVariantMap, arguments);
    QFETCH(QString, expected);
    QCOMPARE(ShareReceiver::sharedUrl(arguments), expected);
}

void tst_sharereceiver::heldUntilReady()
{
    ShareReceiver receiver;
    QSignalSpy spy(&receiver, &ShareReceiver::linkShared);
    receiver.receive(browserShare(QStringLiteral("https://first.example/")));
    QCOMPARE(spy.count(), 0);
    receiver.setReady();
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.takeFirst().first().toString(), QStringLiteral("https://first.example/"));
    receiver.setReady();
    QCOMPARE(spy.count(), 0);
    receiver.receive(browserShare(QStringLiteral("https://second.example/")));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.takeFirst().first().toString(), QStringLiteral("https://second.example/"));
}

void tst_sharereceiver::notALinkIsDropped()
{
    ShareReceiver receiver;
    QSignalSpy spy(&receiver, &ShareReceiver::linkShared);
    receiver.receive(dataShare(QStringLiteral("not a link")));
    receiver.setReady();
    receiver.receive(dataShare(QStringLiteral("still not")));
    QCOMPARE(spy.count(), 0);
}

void tst_sharereceiver::unwrapLeavesPlainValues()
{
    const QVariantMap map{{QStringLiteral("a"), 1}};
    QCOMPARE(ShareReceiver::unwrap(map), QVariant(map));
    QCOMPARE(ShareReceiver::unwrap(QStringLiteral("x")), QVariant(QStringLiteral("x")));
}

void tst_sharereceiver::noBusNoService()
{
    qputenv("DBUS_SESSION_BUS_ADDRESS", "unix:path=/nonexistent/salama-test-bus");
    ShareReceiver receiver;
    QVERIFY(!receiver.registerService());
}

void tst_sharereceiver::openUrl_data()
{
    QTest::addColumn<QStringList>("urls");
    QTest::addColumn<QStringList>("expected");

    QTest::newRow("https") << QStringList{QStringLiteral("https://yle.fi/uutiset")}
                           << QStringList{QStringLiteral("https://yle.fi/uutiset")};
    QTest::newRow("http") << QStringList{QStringLiteral("http://example.org/")}
                          << QStringList{QStringLiteral("http://example.org/")};
    QTest::newRow("two, one bad") << QStringList{QStringLiteral("file:///etc/passwd"),
                                                 QStringLiteral("https://b.example/")}
                                  << QStringList{QStringLiteral("https://b.example/")};
    QTest::newRow("javascript") << QStringList{QStringLiteral("javascript:alert(1)")}
                                << QStringList{};
    QTest::newRow("no host") << QStringList{QStringLiteral("https://")} << QStringList{};
    QTest::newRow("empty string") << QStringList{QString()} << QStringList{};
}

void tst_sharereceiver::openUrl()
{
    QFETCH(QStringList, urls);
    QFETCH(QStringList, expected);
    ShareReceiver receiver;
    receiver.setReady();
    QSignalSpy links(&receiver, &ShareReceiver::linkShared);
    QSignalSpy raises(&receiver, &ShareReceiver::raiseRequested);
    receiver.open(urls);
    QStringList got;
    for (const auto &args : links) {
        got << args.first().toString();
    }
    QCOMPARE(got, expected);
    QCOMPARE(raises.count(), 0);
}

void tst_sharereceiver::linkFromAnotherAppKeepsOddCharacters_data()
{
    QTest::addColumn<QString>("tapped");

    QTest::newRow("space") << QStringLiteral("https://files.example/Annual%20report.pdf");
    QTest::newRow("bar") << QStringLiteral("https://fonts.example/css?family=Roboto|Open+Sans");
    QTest::newRow("braces") << QStringLiteral("https://shop.example/?filter={red}");
    QTest::newRow("percent") << QStringLiteral("https://shop.example/?q=100%&page=2");
}

void tst_sharereceiver::linkFromAnotherAppKeepsOddCharacters()
{
    QFETCH(QString, tapped);
    ShareReceiver receiver;
    receiver.setReady();
    QSignalSpy spy(&receiver, &ShareReceiver::linkShared);
    receiver.open({QUrl(tapped).toString()});
    receiver.receive(browserShare(tapped));
    QCOMPARE(spy.count(), 2);
    QCOMPARE(QUrl(spy.at(0).first().toString()), QUrl(tapped));
    QCOMPARE(QUrl(spy.at(1).first().toString()), QUrl(tapped));
}

void tst_sharereceiver::openHeldUntilReady()
{
    ShareReceiver receiver;
    QSignalSpy spy(&receiver, &ShareReceiver::linkShared);
    receiver.open({QStringLiteral("https://a.example/")});
    receiver.receive(browserShare(QStringLiteral("https://b.example/")));
    QCOMPARE(spy.count(), 0);
    receiver.setReady();
    QCOMPARE(spy.count(), 2);
    QCOMPARE(spy.at(0).first().toString(), QStringLiteral("https://a.example/"));
    QCOMPARE(spy.at(1).first().toString(), QStringLiteral("https://b.example/"));
}

void tst_sharereceiver::openWithoutUrlsRaises()
{
    ShareReceiver receiver;
    QSignalSpy links(&receiver, &ShareReceiver::linkShared);
    QSignalSpy raises(&receiver, &ShareReceiver::raiseRequested);
    receiver.open({});
    receiver.setReady();
    QCOMPARE(raises.count(), 0);
    receiver.open({});
    QCOMPARE(raises.count(), 1);
    QCOMPARE(links.count(), 0);
}

void tst_sharereceiver::openAdaptorAnswersDesktopMethod()
{
    ShareReceiver receiver;
    receiver.setReady();
    QSignalSpy spy(&receiver, &ShareReceiver::linkShared);
    QObject *target = receiver.openTarget();
    QCOMPARE(receiver.openTarget(), target);
    auto *adaptor = target->findChild<QDBusAbstractAdaptor *>();
    QVERIFY(adaptor);
    const QMetaObject *meta = adaptor->metaObject();
    const int info = meta->indexOfClassInfo("D-Bus Interface");
    QVERIFY(info >= 0);
    QCOMPARE(QString::fromLatin1(meta->classInfo(info).value()),
             QString::fromLatin1(ShareReceiver::OpenInterface));
    QVERIFY(QMetaObject::invokeMethod(adaptor, "openUrl",
                                      Q_ARG(QStringList, {QStringLiteral("https://c.example/")})));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.first().first().toString(), QStringLiteral("https://c.example/"));
}

void tst_sharereceiver::desktopFileNamesMatch()
{
    QFile file(QStringLiteral(SALAMA_SOURCE_DIR "/harbour-salama.desktop"));
    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
    QMap<QString, QString> entry;
    QString section;
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.startsWith(QLatin1Char('['))) {
            section = line;
        } else if (section == QLatin1String("[Desktop Entry]") && line.contains(QLatin1Char('=')) &&
                   !line.startsWith(QLatin1Char('#'))) {
            const int eq = line.indexOf(QLatin1Char('='));
            entry.insert(line.left(eq), line.mid(eq + 1));
        }
    }
    const QStringList mimeTypes = entry.value(QStringLiteral("MimeType")).split(QLatin1Char(';'));
    QVERIFY(mimeTypes.contains(QStringLiteral("x-scheme-handler/http")));
    QVERIFY(mimeTypes.contains(QStringLiteral("x-scheme-handler/https")));
    QCOMPARE(entry.value(QStringLiteral("X-Maemo-Service")),
             QString::fromLatin1(ShareReceiver::ServiceName));
    QCOMPARE(entry.value(QStringLiteral("X-Maemo-Object-Path")),
             QString::fromLatin1(ShareReceiver::OpenPath));
    QCOMPARE(entry.value(QStringLiteral("X-Maemo-Method")),
             QString::fromLatin1(ShareReceiver::OpenInterface) + QStringLiteral(".openUrl"));
}

void tst_sharereceiver::busCallsReachReceiver()
{
    const QString daemon = QStandardPaths::findExecutable(QStringLiteral("dbus-daemon"));
    if (daemon.isEmpty()) {
        if (qgetenv("PACKAGING_LINT_STRICT") == "1") {
            QFAIL("dbus-daemon required in CI (PACKAGING_LINT_STRICT=1)");
        }
        QTest::qSkip("dbus-daemon missing", __FILE__, __LINE__);
        return;
    }
    QProcess bus;
    bus.start(daemon, {QStringLiteral("--session"), QStringLiteral("--nofork"),
                       QStringLiteral("--print-address=1")});
    QVERIFY(bus.waitForStarted());
    QTRY_VERIFY(bus.canReadLine());
    const QString address = QString::fromUtf8(bus.readLine()).trimmed();
    {
        QDBusConnection server =
            QDBusConnection::connectToBus(address, QStringLiteral("salama-test-server"));
        QDBusConnection client =
            QDBusConnection::connectToBus(address, QStringLiteral("salama-test-client"));
        ShareReceiver receiver;
        receiver.setReady();
        QSignalSpy links(&receiver, &ShareReceiver::linkShared);
        QSignalSpy raises(&receiver, &ShareReceiver::raiseRequested);
        QVERIFY(receiver.registerService(server));

        QDBusMessage open = QDBusMessage::createMethodCall(
            QLatin1String(ShareReceiver::ServiceName), QLatin1String(ShareReceiver::OpenPath),
            QLatin1String(ShareReceiver::OpenInterface), QStringLiteral("openUrl"));
        open << QStringList{QStringLiteral("https://chooser.example/")};
        client.asyncCall(open);
        QVERIFY(links.wait());
        QCOMPARE(links.takeFirst().first().toString(), QStringLiteral("https://chooser.example/"));

        QDBusMessage launch = QDBusMessage::createMethodCall(
            QLatin1String(ShareReceiver::ServiceName), QLatin1String(ShareReceiver::OpenPath),
            QLatin1String(ShareReceiver::OpenInterface), QStringLiteral("openUrl"));
        launch << QStringList{};
        client.asyncCall(launch);
        QVERIFY(raises.wait());

        QDBusMessage share = QDBusMessage::createMethodCall(
            QLatin1String(ShareReceiver::ServiceName), QStringLiteral("/share/link"),
            QStringLiteral("org.sailfishos.share"), QStringLiteral("share"));
        share << browserShare(QStringLiteral("https://shared.example/"));
        client.asyncCall(share);
        QVERIFY(links.wait());
        QCOMPARE(links.takeFirst().first().toString(), QStringLiteral("https://shared.example/"));

        ShareReceiver second;
        QVERIFY(!second.registerService(client));
    }
    QDBusConnection::disconnectFromBus(QStringLiteral("salama-test-server"));
    QDBusConnection::disconnectFromBus(QStringLiteral("salama-test-client"));
    bus.kill();
    bus.waitForFinished();
}

QTEST_GUILESS_MAIN(tst_sharereceiver)
#include "tst_sharereceiver.moc"
