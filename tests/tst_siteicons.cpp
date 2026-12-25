// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "bookmarks/BookmarkModel.h"
#include "history/HistoryModel.h"
#include "storage/SiteIcons.h"
#include "storage/Storage.h"
#include "tabs/ClosedTabModel.h"
#include "tabs/TabModel.h"
#include "tabs/TabPersistence.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QDateTime>
#include <QFile>
#include <QImage>
#include <QJSEngine>
#include <QScopedPointer>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QUrl>
#include <QtTest>

using Salama::BookmarkModel;
using Salama::HistoryModel;
using Salama::SiteIcons;
using Salama::Storage;
using Salama::TabModel;
using Salama::TabPersistence;

namespace {

const QString Icon = QStringLiteral("https://a.example/icon.png");
const QString Page = QStringLiteral("https://a.example/");

const char *const FakeFrame = R"js(
function HttpChannel() {}
var listeners = {}, sent = [], opened = [], drawn = [];
var Components = {
    interfaces: {
        nsIIOService: 1, nsIHttpChannel: HttpChannel, nsIHttpChannelInternal: 3,
        nsIScriptableInputStream: 4, nsIChannel: { LOAD_BYPASS_SERVICE_WORKER: 2 },
        nsILoadInfo: { SEC_ALLOW_CROSS_ORIGIN_INHERITS_SEC_CONTEXT: 16, SEC_DISALLOW_SCRIPT: 64 },
        nsIContentPolicy: { TYPE_INTERNAL_IMAGE_FAVICON: 41 },
        nsIRequest: { LOAD_BACKGROUND: 1 }
    },
    classes: {
        "@mozilla.org/network/io-service;1": { getService: function () {
            return {
                newURI: function (address) { return { spec: address }; },
                newChannelFromURI: function (uri, node, loading, triggering, security, policy) {
                    var channel = /^http/.test(uri.spec) ? new HttpChannel : {};
                    channel.address = uri.spec;
                    channel.node = node;
                    channel.loading = loading;
                    channel.triggering = triggering;
                    channel.security = security;
                    channel.policy = policy;
                    channel.loadFlags = 0;
                    channel.canceled = 0;
                    channel.QueryInterface = function (kind) {
                        if (kind === 3 && !(this instanceof HttpChannel)) {
                            throw new Error("not a web address");
                        }
                        return this;
                    };
                    channel.cancel = function (reason) { this.canceled = reason; };
                    channel.asyncOpen = function (listener) {
                        this.listener = listener;
                        this.promptsBlocked = this.blockAuthPrompt === true;
                        opened.push(this);
                    };
                    return channel;
                }
            };
        } },
        "@mozilla.org/scriptableinputstream;1": { createInstance: function () {
            return {
                init: function (stream) { this.stream = stream; },
                readBytes: function (count) { return this.stream.substr(0, count); }
            };
        } }
    },
    results: { NS_ERROR_FILE_TOO_BIG: 7 },
    utils: {
        Sandbox: function (principals, options) {
            return { principals: principals, page: options.sandboxPrototype.document };
        },
        evalInSandbox: function (code, sandbox) {
            if (code === "new DOMParser()") {
                return { parseFromString: function (text) {
                    parsed = { text: text, viewBox: viewBox };
                    return { documentElement: {
                        getAttribute: function (name) { return parsed[name]; },
                        setAttribute: function (name, value) { parsed[name] = value; }
                    } };
                } };
            }
            if (code === "new XMLSerializer()") {
                return { serializeToString: function () {
                    return [parsed.text, parsed.width, parsed.height].join(" ");
                } };
            }
            if (code.indexOf("new Image") >= 0) {
                sandbox.image = {
                    naturalWidth: natural.width, naturalHeight: natural.height,
                    decode: function () {
                        return { then: function (done) {
                            var failed = natural.width < 0;
                            loads.push(function () { if (!failed) { done(); } });
                            return { catch: function (sorry) {
                                loads.push(function () { if (failed) { sorry(); } });
                            } };
                        } };
                    }
                };
            } else {
                sandbox.image.src = sandbox.source;
                sandbox.image.principals = sandbox.principals;
            }
            return sandbox.image;
        }
    },
    isSuccessCode: function (status) { return status === 0; }
};
var natural = { width: 64, height: 32 }, loads = [], parsed = null, viewBox = null;
function btoa(text) { return Bytes.base64(text); }
function addMessageListener(name, listener) { listeners[name] = listener; }
function sendAsyncMessage(name, data) { sent.push({ name: name, data: data }); }
function pageAt(address, icon, uri) {
    var parts = /^(\w+:)([/][/][^/]*)?/.exec(address);
    return {
        documentURI: uri || address, nodePrincipal: "principal of " + address,
        documentLoadGroup: "loads of " + address,
        location: { protocol: parts[1], origin: parts[1] + (parts[2] || "") },
        querySelector: function (selector) {
            return selector === 'link[rel~="icon"][href]' && icon ? { href: icon } : null;
        },
        createElementNS: function () {
            var canvas = {
                getContext: function () {
                    return { drawImage: function (image, x, y, width, height) {
                        drawn.push({ source: image.src, principals: image.principals,
                                     width: width, height: height,
                                     canvas: [canvas.width, canvas.height] });
                    } };
                },
                toDataURL: function (type) { return "data:" + type + ";base64,DRAWN"; }
            };
            return canvas;
        }
    };
}
var page = null, content = null;
function visit(address, icon, uri) {
    page = pageAt(address, icon, uri);
    content = { document: page };
}
function finish(status, code, type, chunks) {
    var channel = opened[0];
    var request = {
        contentType: type,
        cancel: function (reason) { channel.cancel(reason); },
        QueryInterface: function (kind) {
            if (kind === HttpChannel) {
                if (!(channel instanceof HttpChannel)) {
                    throw new Error("not a web address");
                }
                this.responseStatus = code;
            }
            return this;
        }
    };
    channel.listener.onStartRequest(request);
    chunks.forEach(function (bytes) {
        if (!channel.canceled) {
            channel.listener.onDataAvailable(request, bytes, 0, bytes.length);
        }
    });
    channel.listener.onStopRequest(request, channel.canceled || status);
}
function settle() {
    loads.splice(0).forEach(function (load) { load(); });
}
)js";

QByteArray picture(int width, int height, const char *format = "PNG")
{
    QImage image(width, height, QImage::Format_RGB32);
    image.fill(Qt::red);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, format);
    return bytes;
}

QVariantMap answer(const QString &address, const QByteArray &image)
{
    return {{QStringLiteral("address"), address},
            {QStringLiteral("image"), QString::fromLatin1(image.toBase64())}};
}

}

class Bytes : public QObject
{
    Q_OBJECT

public:
    Q_INVOKABLE static QString base64(const QString &text)
    {
        return QString::fromLatin1(text.toLatin1().toBase64());
    }
};

class tst_siteicons : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void pictureIsShownFromThePhone();
    void addressAloneShowsNothing();
    void keptPictureOutlivesAFailedDownload();
    void keptPictureIsRenewed();
    void onlySmallPicturesAreKept_data();
    void onlySmallPicturesAreKept();
    void iconsAreFetchedOnceAWeek_data();
    void iconsAreFetchedOnceAWeek();
    void listsHearOfNewPicturesOnly();
    void unusedPicturesGo_data();
    void unusedPicturesGo();
    void picturesStayWhileTheirUsersAreUnknown();
    void scriptFindsTheAddress_data();
    void scriptFindsTheAddress();
    void scriptDownloadsAsThePage();
    void scriptTellsHowTheDownloadEnded_data();
    void scriptTellsHowTheDownloadEnded();
    void scriptStopsLargeDownloads();
    void scriptDrawsSmallPictures_data();
    void scriptDrawsSmallPictures();
    void scriptSizesVectorPictures_data();
    void scriptSizesVectorPictures();
    void scriptDrawsPicturesInTheAddress();
    void scriptFetchesForThePageOnly();
    void scriptForgetsLeftPages();

private:
    QString shown(const QString &address) const;
    void age(const QString &address, int days) const;
    void startScript();
    void fetch(const QString &address);
    QVariant run(const QString &code);

    QScopedPointer<QTemporaryDir> m_dir;
    QScopedPointer<Storage> m_storage;
    QScopedPointer<SiteIcons> m_icons;
    QScopedPointer<QJSEngine> m_engine;
};

void tst_siteicons::init()
{
    m_dir.reset(new QTemporaryDir);
    QVERIFY(m_dir->isValid());
    m_storage.reset(new Storage(m_dir->path()));
    m_icons.reset(new SiteIcons(*m_storage, m_dir->path() + QStringLiteral("/icons")));
}

void tst_siteicons::cleanup()
{
    m_engine.reset();
    m_icons.reset();
    m_storage.reset();
}

QString tst_siteicons::shown(const QString &address) const
{
    return m_icons->source(address, m_icons->revision());
}

void tst_siteicons::pictureIsShownFromThePhone()
{
    m_icons->receive(answer(Icon, picture(32, 16)));
    const QUrl source(shown(Icon));
    QVERIFY(source.isLocalFile());
    const QImage image(source.toLocalFile());
    QCOMPARE(image.size(), QSize(32, 16));
    QCOMPARE(image.pixelColor(3, 3), QColor(Qt::red));
    QCOMPARE(shown(QStringLiteral("https://b.example/icon.png")), QString());
}

void tst_siteicons::addressAloneShowsNothing()
{
    m_icons->receive(QVariantMap{{QStringLiteral("address"), Icon}});
    QCOMPARE(shown(Icon), QString());
    QCOMPARE(shown(QString()), QString());
}

void tst_siteicons::keptPictureOutlivesAFailedDownload()
{
    m_icons->receive(answer(Icon, picture(8, 8)));
    age(Icon, SiteIcons::DaysFresh);
    m_icons->receive(QVariantMap{{QStringLiteral("address"), Icon}});
    QVERIFY(m_icons->wants(QVariantMap{{QStringLiteral("address"), Icon}}));
    m_icons->receive(answer(Icon, QByteArray("<html>")));
    QVERIFY(!m_icons->wants(QVariantMap{{QStringLiteral("address"), Icon}}));
    QVERIFY(!QImage(QUrl(shown(Icon)).toLocalFile()).isNull());
}

void tst_siteicons::keptPictureIsRenewed()
{
    m_icons->receive(answer(Icon, picture(8, 8)));
    age(Icon, SiteIcons::DaysFresh);
    m_icons->receive(answer(Icon, picture(16, 16)));
    QCOMPARE(QImage(QUrl(shown(Icon)).toLocalFile()).size(), QSize(16, 16));
    QVERIFY(!m_icons->wants(QVariantMap{{QStringLiteral("address"), Icon}}));
}

void tst_siteicons::onlySmallPicturesAreKept_data()
{
    const int side = SiteIcons::IconSize;
    QTest::addColumn<QByteArray>("bytes");
    QTest::addColumn<bool>("kept");
    QTest::newRow("largest") << picture(side, side) << true;
    QTest::newRow("too wide") << picture(side + 1, 1) << false;
    QTest::newRow("too tall") << picture(1, side + 1) << false;
    QTest::newRow("page") << QByteArray("<html>Not found</html>") << false;
    QTest::newRow("other format") << picture(8, 8, "BMP") << false;
    QTest::newRow("nothing") << QByteArray() << false;
}

void tst_siteicons::onlySmallPicturesAreKept()
{
    QFETCH(QByteArray, bytes);
    QFETCH(bool, kept);
    m_icons->receive(answer(Icon, bytes));
    QCOMPARE(!shown(Icon).isEmpty(), kept);
    QCOMPARE(m_icons->revision(), kept ? 1 : 0);
}

void tst_siteicons::age(const QString &address, int days) const
{
    const QString name = QString::fromLatin1(
        QCryptographicHash::hash(address.toUtf8(), QCryptographicHash::Sha1).toHex());
    QFile file(m_dir->path() + QStringLiteral("/icons/%1.png").arg(name));
    QVERIFY(file.open(QIODevice::ReadWrite));
    QVERIFY(file.setFileTime(QDateTime::currentDateTime().addDays(-days),
                             QFileDevice::FileModificationTime));
}

void tst_siteicons::iconsAreFetchedOnceAWeek_data()
{
    QTest::addColumn<QByteArray>("bytes");
    QTest::newRow("picture") << picture(8, 8);
    QTest::newRow("no picture") << QByteArray();
}

void tst_siteicons::iconsAreFetchedOnceAWeek()
{
    QFETCH(QByteArray, bytes);
    const QVariantMap asked{{QStringLiteral("address"), Icon}};
    QVERIFY(m_icons->wants(asked));
    QVERIFY(!m_icons->wants(QVariantMap{{QStringLiteral("address"), QString()}}));
    QVERIFY(!m_icons->wants(answer(Icon, bytes)));
    m_icons->receive(answer(Icon, bytes));
    QVERIFY(!m_icons->wants(asked));
    age(Icon, SiteIcons::DaysFresh - 1);
    QVERIFY(!m_icons->wants(asked));
    age(Icon, SiteIcons::DaysFresh);
    QVERIFY(m_icons->wants(asked));
}

void tst_siteicons::listsHearOfNewPicturesOnly()
{
    QSignalSpy heard(m_icons.data(), &SiteIcons::revisionChanged);
    m_icons->receive(answer(Icon, picture(8, 8)));
    QCOMPARE(heard.count(), 1);
    QCOMPARE(m_icons->revision(), 1);
    m_icons->receive(answer(Icon, picture(8, 8)));
    QCOMPARE(heard.count(), 1);
    m_icons->receive(answer(QStringLiteral("https://b.example/icon.png"), picture(8, 8)));
    QCOMPARE(m_icons->revision(), 2);
}

void tst_siteicons::unusedPicturesGo_data()
{
    QTest::addColumn<QString>("user");
    QTest::newRow("history") << QStringLiteral("history");
    QTest::newRow("bookmark") << QStringLiteral("bookmark");
    QTest::newRow("tab") << QStringLiteral("tab");
    QTest::newRow("closed tab") << QStringLiteral("closed tab");
}

void tst_siteicons::unusedPicturesGo()
{
    QFETCH(QString, user);
    m_icons->receive(answer(Icon, picture(8, 8)));
    TabPersistence persistence(*m_storage);
    TabModel tabs(&persistence, QString());
    HistoryModel history(*m_storage);
    BookmarkModel bookmarks(*m_storage);
    if (user == QLatin1String("history")) {
        history.visit(Page);
        history.updateFavicon(Page, Icon);
    } else if (user == QLatin1String("bookmark")) {
        bookmarks.add(Page, QStringLiteral("A"), Icon);
    } else {
        tabs.newTab(QStringLiteral("https://b.example/"));
        const int tab = tabs.newTab(Page);
        tabs.updateFavicon(tab, Icon);
        if (user == QLatin1String("closed tab")) {
            tabs.closeTabById(tab);
        }
    }
    m_icons->dropUnused();
    QVERIFY(!shown(Icon).isEmpty());

    history.clear();
    bookmarks.removeByUrl(Page);
    tabs.closeAllTabs();
    tabs.closedTabs()->clear();
    m_icons->dropUnused();
    QCOMPARE(shown(Icon), QString());
}

void tst_siteicons::picturesStayWhileTheirUsersAreUnknown()
{
    m_icons->receive(answer(Icon, picture(8, 8)));
    QVERIFY(QSqlQuery(m_storage->database()).exec(QStringLiteral("DROP TABLE closed_tab")));
    m_icons->dropUnused();
    QVERIFY(!shown(Icon).isEmpty());
}

void tst_siteicons::startScript()
{
    const QString url = m_icons->scriptUrl();
    const QString start = QStringLiteral("data:application/javascript;charset=utf-8,");
    QVERIFY(url.startsWith(start));
    m_engine.reset(new QJSEngine);
    m_engine->globalObject().setProperty(QStringLiteral("Bytes"), m_engine->newQObject(new Bytes));
    run(QString::fromUtf8(FakeFrame));
    run(QUrl::fromPercentEncoding(url.mid(start.size()).toLatin1()));
}

void tst_siteicons::fetch(const QString &address)
{
    run(QStringLiteral("listeners['%1']({ data: { address: '%2' } })")
            .arg(m_icons->fetchMessage(), address));
}

QVariant tst_siteicons::run(const QString &code)
{
    const QJSValue value = m_engine->evaluate(code);
    if (value.isError()) {
        QTest::qFail(qPrintable(value.toString()), __FILE__, __LINE__);
    }
    return value.toVariant();
}

void tst_siteicons::scriptFindsTheAddress_data()
{
    QTest::addColumn<QString>("place");
    QTest::addColumn<QString>("document");
    QTest::addColumn<QString>("link");
    QTest::addColumn<QString>("address");
    const QString page = QStringLiteral("https://a.example/deep/page");
    const QString guess = QStringLiteral("https://a.example/favicon.ico");
    const QString other = QStringLiteral("http://cdn.example/i.ico");
    const QString data = QStringLiteral("data:image/png;base64,AAAA");
    QTest::newRow("named") << page << page << Icon << Icon;
    QTest::newRow("other site") << page << page << other
                                << QStringLiteral("https://cdn.example/i.ico");
    QTest::newRow("guessed") << page << page << QString() << guess;
    QTest::newRow("script") << page << page << QStringLiteral("javascript:x") << guess;
    QTest::newRow("file") << page << page << QStringLiteral("file:///x.png") << guess;
    QTest::newRow("without encryption") << page << page << QStringLiteral("http://a.example/i.png")
                                        << QStringLiteral("https://a.example/i.png");
    QTest::newRow("site without encryption")
        << QStringLiteral("http://a.example/") << QString() << other << other;
    QTest::newRow("in the page") << page << page << data << data;
    QTest::newRow("reader view") << data << data << Icon << Icon;
    QTest::newRow("no site") << data << data << QString() << QString();
    QTest::newRow("error page") << page << QStringLiteral("about:neterror?e=x") << Icon
                                << QString();
}

void tst_siteicons::scriptFindsTheAddress()
{
    QFETCH(QString, place);
    QFETCH(QString, document);
    QFETCH(QString, link);
    QFETCH(QString, address);
    startScript();
    run(QStringLiteral("visit('%1', '%2', '%3')").arg(place, link, document));
    run(QStringLiteral("listeners['%1']({})").arg(m_icons->askMessage()));
    QCOMPARE(run(QStringLiteral("sent.length")).toInt(), 1);
    QCOMPARE(run(QStringLiteral("sent[0].name")).toString(), m_icons->answerMessage());
    QCOMPARE(run(QStringLiteral("sent[0].data")).toMap(),
             (QVariantMap{{QStringLiteral("address"), address}}));
    QCOMPARE(run(QStringLiteral("opened.length")).toInt(), 0);
}

void tst_siteicons::scriptDownloadsAsThePage()
{
    startScript();
    run(QStringLiteral("visit('%1', '%2')").arg(Page, Icon));
    fetch(Icon);
    const auto channel = [this](const char *code) {
        return run(QStringLiteral("opened[0].") + QLatin1String(code));
    };
    const QString principal = QStringLiteral("principal of ") + Page;
    QCOMPARE(run(QStringLiteral("opened.length")).toInt(), 1);
    QCOMPARE(channel("address").toString(), Icon);
    QVERIFY(channel("node === page").toBool());
    QCOMPARE(channel("loading").toString(), principal);
    QCOMPARE(channel("triggering").toString(), principal);
    QCOMPARE(channel("loadGroup").toString(), QStringLiteral("loads of ") + Page);
    QCOMPARE(channel("policy").toInt(), 41);
    QCOMPARE(channel("security").toInt(), 80);
    QCOMPARE(channel("loadFlags").toInt(), 3);
    QVERIFY(channel("promptsBlocked").toBool());
}

void tst_siteicons::scriptTellsHowTheDownloadEnded_data()
{
    QTest::addColumn<QString>("end");
    QTest::addColumn<QString>("source");
    QTest::addColumn<QVariant>("image");
    const QString end = QStringLiteral("%1, %2, 'image/x-icon', ['\\x89P', 'NG']");
    const QString png = QStringLiteral("data:image/png;base64,iVBORw==");
    QTest::newRow("picture") << end.arg(0).arg(200) << png << QVariant(QStringLiteral("DRAWN"));
    QTest::newRow("not found") << end.arg(0).arg(404) << QString() << QVariant(QString());
    QTest::newRow("gone") << end.arg(0).arg(410) << QString() << QVariant(QString());
    QTest::newRow("busy") << end.arg(0).arg(503) << QString() << QVariant();
    QTest::newRow("refused") << end.arg(0).arg(403) << QString() << QVariant();
    QTest::newRow("no connection") << end.arg(1).arg(200) << QString() << QVariant();
}

void tst_siteicons::scriptTellsHowTheDownloadEnded()
{
    QFETCH(QString, end);
    QFETCH(QString, source);
    QFETCH(QVariant, image);
    startScript();
    run(QStringLiteral("visit('%1', '%2')").arg(Page, Icon));
    fetch(Icon);
    run(QStringLiteral("finish(%1); settle()").arg(end));
    QCOMPARE(run(QStringLiteral("drawn.length ? drawn[0].source : ''")).toString(), source);
    QCOMPARE(run(QStringLiteral("sent.length")).toInt(), image.isValid() ? 1 : 0);
    if (image.isValid()) {
        QCOMPARE(run(QStringLiteral("sent[0].name")).toString(), m_icons->answerMessage());
        QCOMPARE(
            run(QStringLiteral("sent[0].data")).toMap(),
            (QVariantMap{{QStringLiteral("address"), Icon}, {QStringLiteral("image"), image}}));
    }
}

void tst_siteicons::scriptStopsLargeDownloads()
{
    startScript();
    run(QStringLiteral("visit('%1', '%2')").arg(Page, Icon));
    run(QStringLiteral("var full = new Array(%1 + 1).join('x')").arg(SiteIcons::DownloadLimit));
    fetch(Icon);
    run(QStringLiteral("finish(0, 200, 'image/png', [full]); settle()"));
    QCOMPARE(run(QStringLiteral("opened[0].canceled")).toInt(), 0);
    QCOMPARE(run(QStringLiteral("sent[0].data.image")).toString(), QStringLiteral("DRAWN"));

    run(QStringLiteral("opened = []; sent = []; drawn = []"));
    fetch(Icon);
    run(QStringLiteral("finish(0, 200, 'image/png', [full, 'x', 'x']); settle()"));
    QCOMPARE(run(QStringLiteral("opened[0].canceled")).toInt(), 7);
    QCOMPARE(run(QStringLiteral("drawn.length")).toInt(), 0);
    QCOMPARE(run(QStringLiteral("sent.length")).toInt(), 1);
    QCOMPARE(run(QStringLiteral("sent[0].data.image")).toString(), QString());
}

void tst_siteicons::scriptDrawsSmallPictures_data()
{
    QTest::addColumn<QSize>("natural");
    QTest::addColumn<QSize>("drawn");
    const int side = SiteIcons::IconSize;
    QTest::newRow("small") << QSize(16, 8) << QSize(16, 8);
    QTest::newRow("wide") << QSize(1024, 256) << QSize(side, side / 4);
    QTest::newRow("tall") << QSize(256, 1024) << QSize(side / 4, side);
    QTest::newRow("sliver") << QSize(4000, 1) << QSize(side, 1);
    QTest::newRow("no width") << QSize(0, 8) << QSize();
    QTest::newRow("no height") << QSize(8, 0) << QSize();
    QTest::newRow("broken") << QSize(-1, -1) << QSize();
}

void tst_siteicons::scriptDrawsSmallPictures()
{
    QFETCH(QSize, natural);
    QFETCH(QSize, drawn);
    startScript();
    run(QStringLiteral("visit('%1', '%2')").arg(Page, Icon));
    run(QStringLiteral("natural = { width: %1, height: %2 }")
            .arg(natural.width())
            .arg(natural.height()));
    fetch(Icon);
    run(QStringLiteral("finish(0, 200, 'image/png', ['x']); settle()"));
    QCOMPARE(run(QStringLiteral("sent.length")).toInt(), 1);
    QCOMPARE(run(QStringLiteral("drawn.length")).toInt(), drawn.isValid() ? 1 : 0);
    QCOMPARE(run(QStringLiteral("sent[0].data.image")).toString(),
             drawn.isValid() ? QStringLiteral("DRAWN") : QString());
    if (drawn.isValid()) {
        const QVariantList size{drawn.width(), drawn.height()};
        QCOMPARE(run(QStringLiteral("[drawn[0].width, drawn[0].height]")).toList(), size);
        QCOMPARE(run(QStringLiteral("drawn[0].canvas")).toList(), size);
        QCOMPARE(run(QStringLiteral("drawn[0].principals")).toList(),
                 QVariantList{QStringLiteral("principal of ") + Page});
    }
}

void tst_siteicons::scriptSizesVectorPictures_data()
{
    QTest::addColumn<QString>("viewBox");
    QTest::addColumn<QString>("source");
    const QString start = QStringLiteral("data:image/svg+xml,%F0%9F%8E%AF%20");
    QTest::newRow("wide") << QStringLiteral("0 0 16 8") << start + QStringLiteral("128%2064");
    QTest::newRow("tall") << QStringLiteral(" 0,0, 1,2 ") << start + QStringLiteral("64%20128");
    QTest::newRow("without viewBox") << QString() << start + QStringLiteral("%20");
}

void tst_siteicons::scriptSizesVectorPictures()
{
    QFETCH(QString, viewBox);
    QFETCH(QString, source);
    startScript();
    run(QStringLiteral("viewBox = '%1'").arg(viewBox));
    run(QStringLiteral("visit('%1', '%2')").arg(Page, Icon));
    fetch(Icon);
    run(QStringLiteral("finish(0, 200, 'image/svg+xml', ['\\xf0\\x9f', '\\x8e\\xaf']); settle()"));
    QCOMPARE(run(QStringLiteral("drawn[0].source")).toString(), source);
}

void tst_siteicons::scriptDrawsPicturesInTheAddress()
{
    const QString address = QStringLiteral("data:image/png;base64,eA==");
    startScript();
    run(QStringLiteral("visit('%1', '%2')").arg(Page, address));
    fetch(address);
    run(QStringLiteral("finish(0, 0, 'image/png', ['x']); settle()"));
    QCOMPARE(run(QStringLiteral("drawn[0].source")).toString(), address);
    QCOMPARE(run(QStringLiteral("sent[0].data")).toMap(),
             (QVariantMap{{QStringLiteral("address"), address},
                          {QStringLiteral("image"), QStringLiteral("DRAWN")}}));
}

void tst_siteicons::scriptFetchesForThePageOnly()
{
    startScript();
    run(QStringLiteral("visit('%1', '%2')").arg(Page, Icon));
    fetch(QStringLiteral("https://b.example/icon.png"));
    QCOMPARE(run(QStringLiteral("opened.length")).toInt(), 0);
    fetch(Icon);
    QCOMPARE(run(QStringLiteral("opened.length")).toInt(), 1);
}

void tst_siteicons::scriptForgetsLeftPages()
{
    startScript();
    for (const char *const next : {"visit('https://b.example/', '')", "content = null"}) {
        run(QStringLiteral("opened = []"));
        run(QStringLiteral("visit('%1', '%2')").arg(Page, Icon));
        fetch(Icon);
        run(QStringLiteral("finish(0, 200, 'image/png', ['x'])"));
        run(QString::fromLatin1(next));
        run(QStringLiteral("settle()"));
        QCOMPARE(run(QStringLiteral("drawn.length")).toInt(), 1);
        QCOMPARE(run(QStringLiteral("sent.length")).toInt(), 0);
        run(QStringLiteral("drawn = []"));
    }
}

QTEST_GUILESS_MAIN(tst_siteicons)
#include "tst_siteicons.moc"
