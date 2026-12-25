// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "engine/PageDocument.h"

#include <QJSEngine>
#include <QUrl>
#include <QtTest>

using Salama::PageDocument;

namespace {

const char *const FakeFrame = R"(
var listeners = {}, sent = [], content = {}, frame = {};
function addEventListener(name, listener, capture) {
    if (capture) { listeners[name] = listener; }
}
function happen(name, view, address, persisted) {
    var page = { defaultView: view, documentURI: address };
    listeners[name]({ type: name, target: page, persisted: persisted });
    return sent.splice(0);
}
function sendAsyncMessage(name, data) { sent.push({ name: name, data: data }); }
)";

}

class tst_pagedocument : public QObject
{
    Q_OBJECT

private slots:
    void isError();
    void script();
};

void tst_pagedocument::isError()
{
    const auto error = [](const char *address) {
        return PageDocument::isError(
            QVariantMap{{QStringLiteral("address"), QLatin1String(address)}});
    };
    QVERIFY(error("about:neterror?e=dnsNotFound&u=https%3A//a.example/"));
    QVERIFY(error("about:certerror?e=nssBadCert"));
    QVERIFY(!error("about:blank"));
    QVERIFY(!error("https://a.example/about:neterror"));
    QVERIFY(!error("data:text/html,about:neterror"));
    QVERIFY(!PageDocument::isError(QVariant()));
}

void tst_pagedocument::script()
{
    const PageDocument document;
    const QString url = document.scriptUrl();
    QVERIFY(url.startsWith(QLatin1String("data:application/javascript;charset=utf-8,")));
    QCOMPARE(QUrl::fromPercentEncoding(url.mid(url.indexOf(QLatin1Char(',')) + 1).toLatin1()),
             document.script());

    QJSEngine engine;
    QVERIFY(!engine.evaluate(QString::fromUtf8(FakeFrame)).isError());
    const QJSValue loaded = engine.evaluate(document.script());
    QVERIFY2(!loaded.isError(), qPrintable(loaded.toString()));
    const auto told = [&engine](const char *event) {
        return engine.evaluate(QStringLiteral("happen(%1)").arg(QLatin1String(event)))
            .toVariant()
            .toList();
    };
    QVERIFY(told("'DOMWindowCreated', frame, 'https://ad.example/'").isEmpty());
    const QVariantList failed = told("'DOMWindowCreated', content, 'about:neterror?e=dnsNotFound'");
    QCOMPARE(failed.count(), 1);
    QCOMPARE(failed.first().toMap().value(QStringLiteral("name")).toString(), document.message());
    QVERIFY(PageDocument::isError(failed.first().toMap().value(QStringLiteral("data"))));
    const QVariantList page = told("'DOMWindowCreated', content, 'https://a.example/'");
    QCOMPARE(page.count(), 1);
    QCOMPARE(page.first().toMap().value(QStringLiteral("data")).toMap(),
             (QVariantMap{{QStringLiteral("address"), QStringLiteral("https://a.example/")}}));

    QCOMPARE(told("'pageshow', content, 'https://a.example/', true").count(), 1);
    QVERIFY(told("'pageshow', content, 'https://a.example/', false").isEmpty());
    QVERIFY(told("'pageshow', frame, 'https://ad.example/', true").isEmpty());
}

QTEST_GUILESS_MAIN(tst_pagedocument)
#include "tst_pagedocument.moc"
