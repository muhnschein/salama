// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "engine/PageScripts.h"

#include <QJSEngine>
#include <QUrl>
#include <QtTest>

using Salama::PageScripts;

namespace {

QString scriptOf(const QString &url)
{
    return QUrl::fromPercentEncoding(url.mid(url.indexOf(QLatin1Char(',')) + 1).toLatin1());
}

}

class tst_pagescripts : public QObject
{
    Q_OBJECT

private slots:
    void pageScriptRunsOutsideThePolicyOfThePage();
    void newTabLinks_data();
    void newTabLinks();
    void windowsOpenedByThePage_data();
    void windowsOpenedByThePage();
    void songsNamedByThePage_data();
    void songsNamedByThePage();
};

void tst_pagescripts::pageScriptRunsOutsideThePolicyOfThePage()
{
    PageScripts scripts;
    QCOMPARE(scripts.runMessage(), QStringLiteral("salama:page-script"));
    QCOMPARE(scripts.resultMessage(), QStringLiteral("salama:page-script-result"));
    const QString script = scriptOf(scripts.runScriptUrl());

    QJSEngine engine;
    QVERIFY(!engine
                 .evaluate(QStringLiteral(
                     "var listeners = {}, sent = [], rooms = [], broken = false;"
                     "var content = { Function: function () { throw new Error('policy'); } };"
                     "var Components = { utils: {"
                     "  Sandbox: function (principal, options) {"
                     "    if (broken) { throw new Error('no page'); }"
                     "    rooms.push({ principal: principal, options: options });"
                     "    return rooms[rooms.length - 1];"
                     "  },"
                     "  evalInSandbox: function (code, room) {"
                     "    if (room !== rooms[rooms.length - 1]) { throw new Error('room'); }"
                     "    return (0, eval)(code);"
                     "  }"
                     "} };"
                     "function addMessageListener(name, listener) { listeners[name] = listener; }"
                     "function sendAsyncMessage(name, data) {"
                     "  if (name !== 'salama:page-script-result') { return; }"
                     "  sent.push(data.id + ' ' + (data.error ? 'failed'"
                     "                             : data.result.replace(/\"/g, '\\'')));"
                     "}"))
                 .isError());
    const QJSValue loaded = engine.evaluate(script);
    QVERIFY2(!loaded.isError(), qPrintable(loaded.toString()));
    const auto run = [&engine](int id, const QString &code) {
        QJSValue asked = engine.newObject();
        QJSValue data = engine.newObject();
        data.setProperty(QStringLiteral("id"), id);
        data.setProperty(QStringLiteral("script"), code);
        asked.setProperty(QStringLiteral("data"), data);
        engine.evaluate(QStringLiteral("listeners['salama:page-script']")).call({asked});
        return engine.evaluate(QStringLiteral("sent.pop()")).toString();
    };

    QCOMPARE(run(1, QStringLiteral("return 'a' + 1; ")), QStringLiteral("1 ['a1']"));
    QVERIFY(engine.evaluate(QStringLiteral("rooms[0].principal === content")).toBool());
    QVERIFY(
        engine.evaluate(QStringLiteral("rooms[0].options.sandboxPrototype === content")).toBool());
    QVERIFY(engine.evaluate(QStringLiteral("rooms[0].options.wantXrays === false")).toBool());
    QCOMPARE(run(2, QStringLiteral("var nothing;")), QStringLiteral("2 [null]"));
    QCOMPARE(run(3, QStringLiteral("throw new Error('oops');")), QStringLiteral("3 failed"));
    engine.evaluate(QStringLiteral("broken = true"));
    QCOMPARE(run(4, QStringLiteral("return 1;")), QStringLiteral("4 failed"));
}

void tst_pagescripts::newTabLinks_data()
{
    QTest::addColumn<QString>("click");
    QTest::addColumn<QString>("address");

    const QString address = QStringLiteral("https://a.example/x");
    const auto on = [](const QString &attributes, const QString &event = QString()) {
        return QStringLiteral("{ composedTarget: link({ %1 }), %2 }").arg(attributes, event);
    };
    QTest::newRow("new tab") << on(QStringLiteral("target: '_blank'")) << address;
    QTest::newRow("capitals") << on(QStringLiteral("target: '_BLANK'")) << address;
    QTest::newRow("same tab") << on(QString()) << QString();
    QTest::newRow("named frame") << on(QStringLiteral("target: 'side'")) << QString();
    QTest::newRow("inside the link")
        << QStringLiteral("{ composedTarget: { localName: 'b',"
                          " flattenedTreeParentNode: link({ target: '_blank' }) } }")
        << address;
    QTest::newRow("no link") << QStringLiteral("{ composedTarget: { localName: 'p' } }")
                             << QString();
    QTest::newRow("target of the page") << on(QStringLiteral("base: '_blank'")) << address;
    QTest::newRow("own target wins")
        << on(QStringLiteral("base: '_blank', target: '_self'")) << QString();
    QTest::newRow("download") << on(QStringLiteral("target: '_blank', download: ''")) << QString();
    QTest::newRow("mail") << on(QStringLiteral("target: '_blank', href: 'mailto:a@a.example'"))
                          << QString();
    QTest::newRow("page said no") << on(QStringLiteral("target: '_blank'"),
                                        QStringLiteral("defaultPrevented: true"))
                                  << QString();
    QTest::newRow("no real tap") << on(QStringLiteral("target: '_blank'"),
                                       QStringLiteral("isTrusted: false"))
                                 << QString();
    QTest::newRow("other button") << on(QStringLiteral("target: '_blank'"),
                                        QStringLiteral("button: 1"))
                                  << QString();
}

void tst_pagescripts::newTabLinks()
{
    QFETCH(QString, click);
    QFETCH(QString, address);

    PageScripts scripts;
    QCOMPARE(scripts.newTabMessage(), QStringLiteral("salama:new-tab"));
    const QString script = scriptOf(scripts.newTabScriptUrl());

    QJSEngine engine;
    QVERIFY(!engine
                 .evaluate(QStringLiteral(
                     "var clicked = null, options = null, sent = [], stopped = 0;"
                     "var Components = { utils: {} };"
                     "function addEventListener(name, listener, how) {"
                     "  if (name === 'click') { clicked = listener; options = how; }"
                     "}"
                     "function sendAsyncMessage(name, data) { sent.push(name, data.address); }"
                     "function link(has) {"
                     "  return { localName: 'a', href: has.href || 'https://a.example/x',"
                     "           ownerDocument: { querySelector: function (selector) {"
                     "             return selector === 'base[target]' && has.base"
                     "                 ? { getAttribute: function () { return has.base; } } : null;"
                     "           } },"
                     "           hasAttribute: function (name) { return name in has; },"
                     "           getAttribute: function (name) {"
                     "             return name in has ? has[name] : null;"
                     "           } };"
                     "}"))
                 .isError());
    const QJSValue loaded = engine.evaluate(script);
    QVERIFY2(!loaded.isError(), qPrintable(loaded.toString()));
    QVERIFY(engine.evaluate(QStringLiteral("options.capture && options.mozSystemGroup")).toBool());

    const QJSValue tapped = engine.evaluate(
        QStringLiteral("var event = Object.assign({ isTrusted: true, defaultPrevented: false,"
                       " button: 0, preventDefault: function () { ++stopped; } }, ") +
        click + QStringLiteral("); clicked(event);"));
    QVERIFY2(!tapped.isError(), qPrintable(tapped.toString()));
    QCOMPARE(engine.evaluate(QStringLiteral("sent.join(' ')")).toString(),
             address.isEmpty() ? QString() : QStringLiteral("salama:new-tab ") + address);
    QCOMPARE(engine.evaluate(QStringLiteral("stopped")).toInt(), address.isEmpty() ? 0 : 1);
}

void tst_pagescripts::windowsOpenedByThePage_data()
{
    QTest::addColumn<QString>("call");
    QTest::addColumn<QString>("address");
    QTest::addColumn<QString>("engineCalls");

    const QString tapped = QStringLiteral("page.hasValidTransientUserGestureActivation = true; ");
    const QString address = QStringLiteral("https://a.example/x");
    QTest::newRow("tap") << tapped + QStringLiteral("window.open('/x')") << address << QString();
    QTest::newRow("tap, new window by name")
        << tapped + QStringLiteral("window.open('/x', '_blank', 'width=300')") << address
        << QString();
    QTest::newRow("only the first per tap")
        << tapped + QStringLiteral("window.open('/x') === null && window.open('/y')") << address
        << QStringLiteral("true /y");
    QTest::newRow("no tap") << QStringLiteral("window.open('/x')") << QString()
                            << QStringLiteral("true /x");
    QTest::newRow("named frame") << tapped + QStringLiteral("window.open('/x', 'side')")
                                 << QString() << QStringLiteral("true /x side");
    QTest::newRow("no address") << tapped + QStringLiteral("window.open()") << QString()
                                << QStringLiteral("true");
    QTest::newRow("not a web address") << tapped + QStringLiteral("window.open('about:blank')")
                                       << QString() << QStringLiteral("true about:blank");
    QTest::newRow("broken address") << tapped + QStringLiteral("window.open('broken')") << QString()
                                    << QStringLiteral("true broken");
}

void tst_pagescripts::windowsOpenedByThePage()
{
    QFETCH(QString, call);
    QFETCH(QString, address);
    QFETCH(QString, engineCalls);

    QJSEngine engine;
    QVERIFY(!engine
                 .evaluate(QStringLiteral(
                     "var created = null, sent = [], native = [], takesOver = null;"
                     "var window = { open: function () {"
                     "  native.push([this === window].concat([].slice.call(arguments)).join(' '));"
                     "  return 'native';"
                     "} };"
                     "var content = window;"
                     "content.URL = function (address, base) {"
                     "  if (address === 'broken') { throw new TypeError(address); }"
                     "  this.href = /^[a-z]+:/.test(address) ? address : base + address;"
                     "};"
                     "var Components = { utils: {"
                     "  Sandbox: function (principal) { return { of: principal }; },"
                     "  exportFunction: function (exported, sandbox, how) {"
                     "    if (sandbox.of === content && how.defineAs === 'takesOver') {"
                     "      takesOver = exported;"
                     "    }"
                     "  },"
                     "  evalInSandbox: function (code, sandbox) { return (0, eval)(code); }"
                     "} };"
                     "function addEventListener(name, listener) {"
                     "  if (name === 'DOMWindowCreated') { created = listener; }"
                     "}"
                     "function sendAsyncMessage(name, data) { sent.push(data.address); }"
                     "var page = {"
                     "  defaultView: window, baseURI: 'https://a.example',"
                     "  hasValidTransientUserGestureActivation: false,"
                     "  consumeTransientUserGestureActivation: function () {"
                     "    this.hasValidTransientUserGestureActivation = false;"
                     "  }"
                     "};"))
                 .isError());
    const QJSValue loaded = engine.evaluate(scriptOf(PageScripts().newTabScriptUrl()));
    QVERIFY2(!loaded.isError(), qPrintable(loaded.toString()));

    QVERIFY(!engine
                 .evaluate(QStringLiteral("var before = window.open;"
                                          "created({ target: { defaultView: {} } });"))
                 .isError());
    QVERIFY(engine.evaluate(QStringLiteral("window.open === before")).toBool());
    const QJSValue taken = engine.evaluate(QStringLiteral("created({ target: page });"));
    QVERIFY2(!taken.isError(), qPrintable(taken.toString()));
    QVERIFY(engine.evaluate(QStringLiteral("window.open !== before")).toBool());

    const QJSValue result = engine.evaluate(call);
    QVERIFY2(!result.isError(), qPrintable(result.toString()));
    QCOMPARE(engine.evaluate(QStringLiteral("sent.join(' ')")).toString(), address);
    QCOMPARE(engine.evaluate(QStringLiteral("native.join('; ')")).toString(), engineCalls);
    QCOMPARE(result.toString(),
             engineCalls.isEmpty() ? QStringLiteral("null") : QStringLiteral("native"));
}

void tst_pagescripts::songsNamedByThePage_data()
{
    QTest::addColumn<QString>("code");
    QTest::addColumn<int>("told");
    QTest::addColumn<QString>("song");

    QTest::newRow("new song") << QStringLiteral("session.metadata = song('b')") << 1
                              << QStringLiteral("b by ? ");
    QTest::newRow("title in place")
        << QStringLiteral("session.metadata.title = 'c'") << 1 << QStringLiteral("c by ? ");
    QTest::newRow("artist in place")
        << QStringLiteral("session.metadata.artist = 'd'") << 1 << QStringLiteral("a by d ");
    QTest::newRow("artwork in place")
        << QStringLiteral("session.metadata.artwork = 'e'") << 1 << QStringLiteral("a by ? e");
    QTest::newRow("refused by the engine")
        << QStringLiteral("try { session.metadata = 5; } catch (e) { refused = e.message; }") << 0
        << QStringLiteral("a by ? not a song");
    QTest::newRow("only read") << QStringLiteral("session.metadata.title") << 0
                               << QStringLiteral("a by ? ");
}

void tst_pagescripts::songsNamedByThePage()
{
    QFETCH(QString, code);
    QFETCH(int, told);
    QFETCH(QString, song);

    const PageScripts scripts;
    QCOMPARE(scripts.songMessage(), QStringLiteral("salama:song"));
    QJSEngine engine;
    QVERIFY(!engine
                 .evaluate(QStringLiteral(
                     "var created = null, sent = [], songChanged = null, refused = '';"
                     "function property(type, name, check) {"
                     "  Object.defineProperty(type.prototype, name, {"
                     "    configurable: true, enumerable: true,"
                     "    get: function () { return this['own ' + name]; },"
                     "    set: function (value) { check(value); this['own ' + name] = value; }"
                     "  });"
                     "}"
                     "function MediaSession() {}"
                     "function MediaMetadata() {}"
                     "property(MediaSession, 'metadata', function (value) {"
                     "  if (value === 5) { throw new TypeError('not a song'); }"
                     "});"
                     "['title', 'artist', 'artwork'].forEach(function (name) {"
                     "  property(MediaMetadata, name, function () {});"
                     "});"
                     "function song(title) {"
                     "  var made = new MediaMetadata;"
                     "  made['own title'] = title;"
                     "  made['own artist'] = '?';"
                     "  made['own artwork'] = '';"
                     "  return made;"
                     "}"
                     "var session = new MediaSession, content = {};"
                     "session['own metadata'] = song('a');"
                     "var window = { MediaSession: MediaSession, MediaMetadata: MediaMetadata };"
                     "var Components = { utils: {"
                     "  Sandbox: function (principal) { return { of: principal }; },"
                     "  exportFunction: function (exported, sandbox, how) {"
                     "    if (sandbox.of === content && how.defineAs === 'songChanged') {"
                     "      songChanged = exported;"
                     "    }"
                     "  },"
                     "  evalInSandbox: function (code, sandbox) { return (0, eval)(code); }"
                     "} };"
                     "function addEventListener(name, listener) {"
                     "  if (name === 'DOMWindowCreated') { created = listener; }"
                     "}"
                     "function sendAsyncMessage(name) { sent.push(name); }"))
                 .isError());
    const QJSValue loaded = engine.evaluate(scriptOf(scripts.songScriptUrl()));
    QVERIFY2(!loaded.isError(), qPrintable(loaded.toString()));
    QVERIFY(!engine
                 .evaluate(QStringLiteral("created({ target: { defaultView: {} } });"
                                          "session.metadata = song('a');"))
                 .isError());
    QCOMPARE(engine.evaluate(QStringLiteral("sent.length")).toInt(), 0);
    const QJSValue taken =
        engine.evaluate(QStringLiteral("created({ target: { defaultView: content } });"));
    QVERIFY2(!taken.isError(), qPrintable(taken.toString()));

    const QJSValue result = engine.evaluate(code);
    QVERIFY2(!result.isError(), qPrintable(result.toString()));
    QCOMPARE(engine.evaluate(QStringLiteral("sent.length")).toInt(), told);
    QCOMPARE(engine
                 .evaluate(QStringLiteral("sent.every(function (name) {"
                                          "  return name === 'salama:song'; })"))
                 .toBool(),
             true);
    QCOMPARE(engine
                 .evaluate(QStringLiteral("var now = session.metadata;"
                                          "now.title + ' by ' + now.artist + ' ' + now.artwork"
                                          " + refused"))
                 .toString(),
             song);

    QVERIFY(!engine
                 .evaluate(QStringLiteral("window = {};"
                                          "created({ target: { defaultView: content } });"))
                 .isError());
}

QTEST_GUILESS_MAIN(tst_pagescripts)
#include "tst_pagescripts.moc"
