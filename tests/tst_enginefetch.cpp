// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "FakeFrame.h"
#include "engine/EngineFetch.h"

#include <QScopedPointer>
#include <QSize>
#include <QtTest>

using Salama::EngineFetch;

namespace {

const QString File = QStringLiteral("https://cdn.example/ridge.jpg");
const QString Page = QStringLiteral("https://a.example/");
const int Area = 1000 * 2000;

}

class tst_enginefetch : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void picturesAreFetchedAsThePage();
    void textIsFetchedAnonymously_data();
    void textIsFetchedAnonymously();
    void textArrivesUnchanged();
    void everyFetchIsAnswered_data();
    void everyFetchIsAnswered();
    void blockedFetchIsAnswered();
    void seenPictureIsFetchedDespiteThePagesPolicy();
    void largeFilesAreStopped_data();
    void largeFilesAreStopped();
    void picturesAreDrawnToTheAskedArea_data();
    void picturesAreDrawnToTheAskedArea();
    void vectorPicturesFillTheArea();
    void brokenVectorPictureIsAnswered();
    void seeThroughPicturesStayLossless_data();
    void seeThroughPicturesStayLossless();
    void answersCarryTheirNumber();

private:
    void ask(int id, int area, bool seen = false);
    QVariant run(const QString &code);

    QScopedPointer<FakeFrame> m_frame;
};

void tst_enginefetch::init()
{
    m_frame.reset(new FakeFrame);
    QVERIFY(m_frame->load(EngineFetch().scriptUrl()));
    run(QStringLiteral("visit('%1', '')").arg(Page));
}

QVariant tst_enginefetch::run(const QString &code)
{
    return m_frame->run(code);
}

void tst_enginefetch::ask(int id, int area, bool seen)
{
    run(QStringLiteral("listeners['%1']({ data: { id: %2, address: '%3', area: %4, seen: %5 } })")
            .arg(EngineFetch().fetchMessage())
            .arg(id)
            .arg(File)
            .arg(area)
            .arg(seen ? QStringLiteral("true") : QStringLiteral("false")));
}

void tst_enginefetch::picturesAreFetchedAsThePage()
{
    ask(1, Area);
    const QString principal = QStringLiteral("principal of ") + Page;
    QCOMPARE(run(QStringLiteral("opened.length")).toInt(), 1);
    QCOMPARE(run(QStringLiteral("opened[0].address")).toString(), File);
    QVERIFY(run(QStringLiteral("opened[0].node === page")).toBool());
    QCOMPARE(run(QStringLiteral("opened[0].loading")).toString(), principal);
    QCOMPARE(run(QStringLiteral("opened[0].triggering")).toString(), principal);
    QCOMPARE(run(QStringLiteral("opened[0].loadGroup")).toString(),
             QStringLiteral("loads of ") + Page);
    QCOMPARE(run(QStringLiteral("opened[0].policy")).toInt(), 32);
    QCOMPARE(run(QStringLiteral("opened[0].security")).toInt(), 80);
    QCOMPARE(run(QStringLiteral("opened[0].loadFlags")).toInt(), 3);
    QVERIFY(run(QStringLiteral("opened[0].promptsBlocked")).toBool());
}

void tst_enginefetch::textIsFetchedAnonymously_data()
{
    QTest::addColumn<QString>("page");
    QTest::addColumn<QString>("asked");
    QTest::addColumn<QString>("fetched");
    const QString plain = QStringLiteral("http://cdn.example/http:.xml");
    const QString plainPage = QStringLiteral("http://a.example/");
    QTest::newRow("encrypted") << Page << File << File;
    QTest::newRow("plain file") << Page << plain << QStringLiteral("https://cdn.example/http:.xml");
    QTest::newRow("plain page") << plainPage << plain << plain;
}

void tst_enginefetch::textIsFetchedAnonymously()
{
    QFETCH(QString, page);
    QFETCH(QString, asked);
    QFETCH(QString, fetched);
    run(QStringLiteral("visit('%1', '')").arg(page));
    run(QStringLiteral("listeners['%1']({ data: { id: 1, address: '%2', area: 0 } })")
            .arg(EngineFetch().fetchMessage(), asked));
    const QString principal = QStringLiteral("principal of ") + page;
    QCOMPARE(run(QStringLiteral("opened.length")).toInt(), 1);
    QCOMPARE(run(QStringLiteral("opened[0].address")).toString(), fetched);
    QVERIFY(run(QStringLiteral("opened[0].node === null")).toBool());
    QCOMPARE(run(QStringLiteral("opened[0].loadGroup")).toString(),
             QStringLiteral("loads of ") + page);
    QCOMPARE(run(QStringLiteral("opened[0].loadInfo.cookieJarSettings")).toString(),
             QStringLiteral("cookies of ") + page);
    QCOMPARE(run(QStringLiteral("opened[0].loading")).toString(), principal);
    QCOMPARE(run(QStringLiteral("opened[0].triggering")).toString(), principal);
    QCOMPARE(run(QStringLiteral("opened[0].policy")).toInt(), 1);
    QCOMPARE(run(QStringLiteral("opened[0].security")).toInt(), 80);
    QCOMPARE(run(QStringLiteral("opened[0].loadFlags")).toInt(), 7);
    QVERIFY(run(QStringLiteral("opened[0].promptsBlocked")).toBool());
}

void tst_enginefetch::textArrivesUnchanged()
{
    ask(1, 0);
    run(QStringLiteral("finish(0, 200, 'text/xml', ['<a>\\xc3', '\\xa4</a>'])"));
    QCOMPARE(run(QStringLiteral("sent.length")).toInt(), 1);
    QCOMPARE(QByteArray::fromBase64(run(QStringLiteral("sent[0].data.data")).toByteArray()),
             QByteArray("<a>\xc3\xa4</a>"));
    QCOMPARE(run(QStringLiteral("drawn.length")).toInt(), 0);
}

void tst_enginefetch::everyFetchIsAnswered_data()
{
    QTest::addColumn<int>("area");
    QTest::addColumn<QString>("end");
    QTest::addColumn<QString>("data");
    const QString end = QStringLiteral("finish(%1, %2, 'image/png', ['x']); settle()");
    const QString broken = QStringLiteral("natural = { width: -1, height: -1 }; ");
    QTest::newRow("picture") << Area << end.arg(0).arg(200)
                             << QStringLiteral("data:image/jpeg;base64,DRAWN");
    QTest::newRow("text") << 0 << end.arg(0).arg(200) << QStringLiteral("eA==");
    const QString missing = QString::fromLatin1(QByteArray("<missing/>").toBase64());
    QTest::newRow("text not found") << 0 << end.arg(0).arg(404) << missing;
    QTest::newRow("empty text") << 0 << QStringLiteral("finish(0, 200, 'text/xml', [])") << missing;
    QTest::newRow("text, server busy") << 0 << end.arg(0).arg(503) << QString();
    QTest::newRow("text, server broken") << 0 << end.arg(0).arg(500) << QString();
    QTest::newRow("text, no connection") << 0 << end.arg(1).arg(200) << QString();
    QTest::newRow("picture not found") << Area << end.arg(0).arg(404) << QString();
    QTest::newRow("picture, no connection") << Area << end.arg(1).arg(200) << QString();
    QTest::newRow("not a picture") << Area << broken + end.arg(0).arg(200) << QString();
    QTest::newRow("too many pixels")
        << Area << QStringLiteral("natural = { width: 8192, height: 4097 }; ") + end.arg(0).arg(200)
        << QString();
    QTest::newRow("undecodable") << Area
                                 << QStringLiteral("undecodable = true; ") + end.arg(0).arg(200)
                                 << QString();
    QTest::newRow("empty picture")
        << Area << QStringLiteral("natural = { width: 0, height: 0 }; ") + end.arg(0).arg(200)
        << QString();
}

void tst_enginefetch::everyFetchIsAnswered()
{
    QFETCH(int, area);
    QFETCH(QString, end);
    QFETCH(QString, data);
    const QString ask =
        QStringLiteral("listeners['%1']({ data: { id: 7, address: '%2', area: %3 } })")
            .arg(EngineFetch().fetchMessage(), File)
            .arg(area);
    const int split = end.indexOf(QStringLiteral("finish"));
    run(end.left(split) + ask);
    run(end.mid(split));
    QCOMPARE(run(QStringLiteral("sent.length")).toInt(), 1);
    QCOMPARE(run(QStringLiteral("sent[0].name")).toString(), EngineFetch().answerMessage());
    QCOMPARE(run(QStringLiteral("sent[0].data")).toMap(),
             (QVariantMap{{QStringLiteral("id"), 7}, {QStringLiteral("data"), data}}));
}

void tst_enginefetch::blockedFetchIsAnswered()
{
    run(QStringLiteral("blocked = true"));
    ask(1, 0);
    run(QStringLiteral("blocked = 'page'"));
    ask(2, Area);
    QCOMPARE(run(QStringLiteral("opened.length")).toInt(), 0);
    QCOMPARE(
        run(QStringLiteral("sent.map(function (s) { return s.data.data; }).join('|')")).toString(),
        QStringLiteral("|"));
}

void tst_enginefetch::seenPictureIsFetchedDespiteThePagesPolicy()
{
    run(QStringLiteral("blocked = 'page'"));
    ask(1, Area, true);
    QCOMPARE(run(QStringLiteral("opened.length")).toInt(), 1);
    QVERIFY(run(QStringLiteral("opened[0].node === null")).toBool());
    QCOMPARE(run(QStringLiteral("opened[0].policy")).toInt(), 32);
    QCOMPARE(run(QStringLiteral("opened[0].loadFlags")).toInt(), 7);
    run(QStringLiteral("finish(0, 200, 'image/png', ['x']); settle()"));
    QCOMPARE(run(QStringLiteral("sent[0].data.data")).toString(),
             QStringLiteral("data:image/jpeg;base64,DRAWN"));

    run(QStringLiteral("opened = []; sent = []; blocked = false"));
    ask(2, Area, true);
    run(QStringLiteral("finish(0, 404, 'image/png', ['x']); settle()"));
    QCOMPARE(run(QStringLiteral("opened.length")).toInt(), 1);
    QCOMPARE(run(QStringLiteral("sent[0].data.data")).toString(), QString());
}

void tst_enginefetch::largeFilesAreStopped_data()
{
    QTest::addColumn<int>("area");
    QTest::addColumn<int>("limit");
    QTest::addColumn<QString>("refused");
    QTest::newRow("text") << 0 << int(EngineFetch::TextLimit)
                          << QString::fromLatin1(QByteArray("<missing/>").toBase64());
    QTest::newRow("picture") << Area << int(EngineFetch::PictureLimit) << QString();
}

void tst_enginefetch::largeFilesAreStopped()
{
    QFETCH(int, area);
    QFETCH(int, limit);
    QFETCH(QString, refused);
    run(QStringLiteral("var full = 'x'; while (full.length < %1) { full += full; }").arg(limit));
    ask(1, area);
    run(QStringLiteral("finish(0, 200, 'image/png', [full]); settle()"));
    QCOMPARE(run(QStringLiteral("opened[0].canceled")).toInt(), 0);
    QVERIFY(run(QStringLiteral("sent[0].data.data")).toString() != refused);

    run(QStringLiteral("opened = []; sent = []"));
    ask(2, area);
    run(QStringLiteral("finish(0, 200, 'image/png', [full, 'x', 'x']); settle()"));
    QCOMPARE(run(QStringLiteral("opened[0].canceled")).toInt(), 7);
    QCOMPARE(run(QStringLiteral("sent[0].data.data")).toString(), refused);
}

void tst_enginefetch::picturesAreDrawnToTheAskedArea_data()
{
    QTest::addColumn<QSize>("natural");
    QTest::addColumn<QSize>("drawn");
    QTest::newRow("small") << QSize(300, 200) << QSize(300, 200);
    QTest::newRow("exact") << QSize(1000, 2000) << QSize(1000, 2000);
    QTest::newRow("photo") << QSize(4000, 2000) << QSize(2000, 1000);
    QTest::newRow("comic") << QSize(1000, 32000) << QSize(250, 8000);
    QTest::newRow("sliver") << QSize(20000000, 1) << QSize(6324555, 1);
    QTest::newRow("largest") << QSize(8192, 4096) << QSize(2000, 1000);
}

void tst_enginefetch::picturesAreDrawnToTheAskedArea()
{
    QFETCH(QSize, natural);
    QFETCH(QSize, drawn);
    run(QStringLiteral("natural = { width: %1, height: %2 }")
            .arg(natural.width())
            .arg(natural.height()));
    ask(1, Area);
    run(QStringLiteral("finish(0, 200, 'image/png', ['x']); settle()"));
    QCOMPARE(run(QStringLiteral("drawn[0].canvas")).toList(),
             (QVariantList{drawn.width(), drawn.height()}));
    QCOMPARE(run(QStringLiteral("drawn[0].source")).toString(),
             QStringLiteral("data:image/png;base64,eA=="));
    QCOMPARE(run(QStringLiteral("drawn[0].principals")).toList(),
             QVariantList{QStringLiteral("principal of ") + Page});
}

void tst_enginefetch::vectorPicturesFillTheArea()
{
    run(QStringLiteral("viewBox = '0 0 20 10'"));
    ask(1, Area);
    run(QStringLiteral("finish(0, 200, 'image/svg+xml', ['x']); settle()"));
    QCOMPARE(run(QStringLiteral("drawn[0].source")).toString(),
             QStringLiteral("data:image/svg+xml,x%202000%201000"));
}

void tst_enginefetch::brokenVectorPictureIsAnswered()
{
    ask(1, Area);
    run(QStringLiteral("finish(0, 200, 'image/svg+xml', ['\\xff'])"));
    QCOMPARE(run(QStringLiteral("sent.length")).toInt(), 1);
    QCOMPARE(run(QStringLiteral("sent[0].data.data")).toString(), QString());
}

void tst_enginefetch::seeThroughPicturesStayLossless_data()
{
    QTest::addColumn<QString>("type");
    QTest::addColumn<int>("alpha");
    QTest::addColumn<QString>("drawn");
    const QString png = QStringLiteral("data:image/png;base64,DRAWN");
    const QString jpeg = QStringLiteral("data:image/jpeg;base64,DRAWN");
    QTest::newRow("see-through dot") << QStringLiteral("image/webp") << 254 << png;
    QTest::newRow("solid") << QStringLiteral("image/webp") << 255 << jpeg;
    QTest::newRow("photo") << QStringLiteral("image/jpeg") << 0 << jpeg;
}

void tst_enginefetch::seeThroughPicturesStayLossless()
{
    QFETCH(QString, type);
    QFETCH(int, alpha);
    QFETCH(QString, drawn);
    run(QStringLiteral("alpha = %1").arg(alpha));
    ask(1, Area);
    run(QStringLiteral("finish(0, 200, '%1', ['x']); settle()").arg(type));
    QCOMPARE(run(QStringLiteral("sent[0].data.data")).toString(), drawn);
    QCOMPARE(run(QStringLiteral("drawn.length")).toInt(), 1);
}

void tst_enginefetch::answersCarryTheirNumber()
{
    ask(4, 0);
    ask(5, 0);
    run(QStringLiteral("opened.shift(); finish(0, 200, 'text/xml', ['b'])"));
    QCOMPARE(run(QStringLiteral("sent[0].data.id")).toInt(), 5);
}

QTEST_GUILESS_MAIN(tst_enginefetch)
#include "moc_FakeFrame.cpp"
#include "tst_enginefetch.moc"
