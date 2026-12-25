// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "Core.h"
#include "notifications/NotificationPermissions.h"
#include "tabs/ClosedTabModel.h"

#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

using Salama::BookmarkModel;
using Salama::Core;
using Salama::DownloadModel;
using Salama::HistoryModel;
using Salama::TabModel;

namespace {

QString findDescription()
{
    const QByteArray xml("<OpenSearchDescription><ShortName>Find</ShortName>"
                         "<Url type=\"text/html\" template=\"https://find.example/results?"
                         "query={searchTerms}\"/></OpenSearchDescription>");
    return QString::fromLatin1(xml.toBase64());
}

}

class tst_core : public QObject
{
    Q_OBJECT

private slots:
    void wiresTabsToHistory();
    void historyRowsGetTitlesAndIcons();
    void wiresFaviconsAndActiveUrlToBookmarks();
    void restoresState();
    void tabsReadAfterARestartReachTheHistory();
    void wiresPlaybackToPageMedia();
    void omnibarSearchesTheModels();
    void historyNotRemembered();
    void clearsOnClose();
    void wiresHistoryAndBookmarksToTheStartPage();
    void startPageWaitsUntilShown();
    void allowedSitesStayLoadedBehindOthers();
    void wiresAddedEnginesToTheStartPage();
};

void tst_core::wiresTabsToHistory()
{
    QTemporaryDir dir;
    const QString downloads = dir.path() + QStringLiteral("/Downloads/Salama");
    Core core(dir.path(), dir.path() + QStringLiteral("/salama.conf"), downloads);
    QVERIFY(core.storage().isOpen());
    QVERIFY(core.engineMessages() != nullptr);
    QVERIFY(core.engineNotices() != nullptr);
    QVERIFY(core.settings() != nullptr);
    QVERIFY(core.tabSearch() != nullptr);
    QCOMPARE(core.tabSearch()->count(), 0);
    QVERIFY(core.downloads() != nullptr);
    QCOMPARE(core.downloads()->count(), 0);
    QCOMPARE(core.downloads()->directory(), downloads);
    QVERIFY(QFileInfo(downloads).isDir());

    const int id = core.tabs()->newTab(QStringLiteral("https://a.example/"));
    QCOMPARE(core.history()->count(), 0);
    core.tabs()->updateUrl(id, QStringLiteral("https://a.example/"));
    QCOMPARE(core.history()->count(), 1);
    QCOMPARE(core.tabSearch()->count(), 1);
    core.tabs()->updateTitle(id, QStringLiteral("Alpha"));
    QCOMPARE(core.history()
                 ->data(core.history()->index(0, 0), roleId(HistoryModel::Role::Title))
                 .toString(),
             QStringLiteral("Alpha"));
}

void tst_core::historyRowsGetTitlesAndIcons()
{
    QTemporaryDir dir;
    Core core(dir.path(), dir.path() + QStringLiteral("/salama.conf"), dir.path());
    HistoryModel *history = core.history();
    const auto row = [history](const QString &url, HistoryModel::Role role) {
        for (int i = 0; i < history->rowCount(); ++i) {
            const QModelIndex index = history->index(i, 0);
            if (history->data(index, roleId(HistoryModel::Role::Url)).toString() == url) {
                return history->data(index, roleId(role)).toString();
            }
        }
        return QStringLiteral("(no row)");
    };
    const QString icon = QStringLiteral("https://a.example/favicon.ico");
    const int id = core.tabs()->newTab(QString());

    core.tabs()->request(id, QStringLiteral("https://a.example"));
    core.tabs()->updateUrl(id, QStringLiteral("https://a.example/"));
    core.tabs()->updateTitle(id, QStringLiteral("Alpha"));
    core.tabs()->updateFavicon(id, icon);
    QCOMPARE(history->count(), 1);
    QCOMPARE(row(QStringLiteral("https://a.example/"), HistoryModel::Role::Favicon), icon);

    core.tabs()->updateUrl(id, QStringLiteral("https://a.example/next"));
    core.tabs()->updateTitle(id, QStringLiteral("Alpha"));
    core.tabs()->updateFavicon(id, icon);
    QCOMPARE(history->count(), 2);
    QCOMPARE(row(QStringLiteral("https://a.example/next"), HistoryModel::Role::Favicon), icon);
    QCOMPARE(row(QStringLiteral("https://a.example/next"), HistoryModel::Role::Title),
             QStringLiteral("Alpha"));

    core.tabs()->updateFavicon(id, QString());
    QCOMPARE(core.tabs()->activeFavicon(), QString());
    QCOMPARE(row(QStringLiteral("https://a.example/next"), HistoryModel::Role::Favicon), icon);
}

void tst_core::wiresFaviconsAndActiveUrlToBookmarks()
{
    QTemporaryDir dir;
    Core core(dir.path(), dir.path() + QStringLiteral("/salama.conf"), dir.path());
    QVERIFY(core.bookmarks()->activeUrl().isEmpty());

    const int id = core.tabs()->newTab(QStringLiteral("https://a.example/"));
    QCOMPARE(core.bookmarks()->activeUrl(), QStringLiteral("https://a.example/"));
    core.bookmarks()->add(QStringLiteral("https://a.example/"), QStringLiteral("A"));
    QVERIFY(core.bookmarks()->activeUrlBookmarked());

    core.tabs()->updateFavicon(id, QStringLiteral("https://a.example/icon.png"));
    QCOMPARE(core.bookmarks()
                 ->data(core.bookmarks()->index(0, 0), roleId(BookmarkModel::Role::Favicon))
                 .toString(),
             QStringLiteral("https://a.example/icon.png"));

    core.tabs()->updateUrl(id, QStringLiteral("https://a.example/other"));
    QVERIFY(!core.bookmarks()->activeUrlBookmarked());
}

void tst_core::restoresState()
{
    QTemporaryDir dir;
    const QString config = dir.path() + QStringLiteral("/salama.conf");
    {
        Core core(dir.path(), config, dir.path());
        core.tabs()->newTab(QStringLiteral("https://a.example/"));
        core.downloads()->observe(
            core.downloads()->topic(),
            QVariantMap{{QStringLiteral("msg"), QStringLiteral("dl-start")},
                        {QStringLiteral("id"), 1.0},
                        {QStringLiteral("displayName"), QStringLiteral("a.pdf")}});
    }
    Core core(dir.path(), config, dir.path());
    QCOMPARE(core.tabs()->count(), 1);
    QCOMPARE(core.downloads()->count(), 1);
    QCOMPARE(core.downloads()
                 ->data(core.downloads()->index(0, 0), roleId(DownloadModel::Role::Status))
                 .toInt(),
             static_cast<int>(DownloadModel::Failed));
    QCOMPARE(core.bookmarks()->activeUrl(), QStringLiteral("https://a.example/"));
    QCOMPARE(core.tabs()->liveTabLimit(), 5);
}

void tst_core::tabsReadAfterARestartReachTheHistory()
{
    const auto visits = [](const HistoryModel &history) {
        int total = 0;
        for (const HistoryModel::Entry &entry : history.allEntries()) {
            total += entry.visitCount;
        }
        return total;
    };
    QTemporaryDir dir;
    const QString config = dir.path() + QStringLiteral("/salama.conf");
    const QString front = QStringLiteral("https://news.example/");
    const QString article = QStringLiteral("https://news.example/article");
    int frontId = 0;
    int behind = 0;
    {
        Core core(dir.path(), config, dir.path());
        frontId = core.tabs()->newTab(front);
        core.tabs()->updateUrl(frontId, front);
        behind = core.tabs()->newTabBehind(article, QStringLiteral("Article"));
        QCOMPARE(core.history()->count(), 1);
    }
    {
        Core core(dir.path(), config, dir.path());
        core.tabs()->updateUrl(frontId, front);
        QCOMPARE(visits(*core.history()), 1);
        core.tabs()->activateTabById(behind);
        core.tabs()->updateUrl(behind, article);
        QCOMPARE(core.history()->count(), 2);
    }
    Core core(dir.path(), config, dir.path());
    core.tabs()->updateUrl(behind, article);
    QCOMPARE(visits(*core.history()), 2);
}

void tst_core::wiresPlaybackToPageMedia()
{
    QTemporaryDir dir;
    Core core(dir.path(), dir.path() + QStringLiteral("/salama.conf"), dir.path());
    QVERIFY(core.pageMedia() != nullptr);
    core.tabs()->newTab(QStringLiteral("https://a.example/"));
    QSignalSpy requested(core.pageMedia(), &Salama::PageMedia::requested);
    QVERIFY(requested.wait(core.pageMedia()->queryDelay() * 10));
    requested.clear();
    core.pageActivity()->observe(QStringLiteral("media-decoder-info"),
                                 QVariantMap{{QStringLiteral("owner"), QStringLiteral("0x1")},
                                             {QStringLiteral("state"), QStringLiteral("play")}});
    QVERIFY(requested.wait(core.pageMedia()->queryDelay() * 10));
    QCOMPARE(requested.first().at(0).toInt(), 0);
    QCOMPARE(requested.first().at(1).toInt(), static_cast<int>(Salama::PageMedia::Command::Query));

    const int id = core.tabs()->activeTabId();
    core.pageActivity()->setBackground(true);
    QVERIFY(core.pageMedia()
                ->script(id, Salama::PageMedia::Command::Query)
                .contains(QLatin1String("concealed = true;")));
    core.pageActivity()->setBackground(false);
    QVERIFY(core.pageMedia()
                ->script(id, Salama::PageMedia::Command::Query)
                .contains(QLatin1String("concealed = false;")));
}

void tst_core::omnibarSearchesTheModels()
{
    QTemporaryDir dir;
    Core core(dir.path(), dir.path() + QStringLiteral("/salama.conf"), dir.path());
    Salama::OmnibarModel *omnibar = core.omnibar();
    QVERIFY(omnibar != nullptr);
    const int id = core.tabs()->newTab(QStringLiteral("https://core.example/"));
    core.tabs()->updateUrl(id, QStringLiteral("https://core.example/"));
    core.tabs()->newTab(QStringLiteral("https://front.example/"));
    core.bookmarks()->add(QStringLiteral("https://core.example/bookmark"), QStringLiteral("B"));

    omnibar->setQuery(QStringLiteral("core"));
    QCOMPARE(core.history()->count(), 1);
    QCOMPARE(omnibar->count(), 2);
    const auto kinds = [omnibar]() {
        QStringList kinds;
        for (int row = 0; row < omnibar->rowCount(); ++row) {
            kinds.append(
                omnibar
                    ->data(omnibar->index(row, 0), Salama::roleId(Salama::OmnibarModel::Role::Kind))
                    .toString());
        }
        kinds.sort();
        return kinds;
    };
    QCOMPARE(kinds(), (QStringList{QStringLiteral("bookmark"), QStringLiteral("tab")}));

    core.searchSettings()->setOmnibarBookmarks(false);
    QTRY_COMPARE(kinds(), QStringList{QStringLiteral("tab")});
}

void tst_core::historyNotRemembered()
{
    QTemporaryDir dir;
    Core core(dir.path(), dir.path() + QStringLiteral("/salama.conf"), dir.path());
    const auto load = [&core](const QString &url) {
        core.tabs()->updateUrl(core.tabs()->newTab(url), url);
    };
    load(QStringLiteral("https://kept.example/"));
    QCOMPARE(core.history()->count(), 1);
    core.privacySettings()->setRememberHistory(false);
    load(QStringLiteral("https://unkept.example/"));
    QCOMPARE(core.history()->count(), 1);
    core.privacySettings()->setRememberHistory(true);
    load(QStringLiteral("https://kept-again.example/"));
    QCOMPARE(core.history()->count(), 2);
}

void tst_core::clearsOnClose()
{
    QTemporaryDir dir;
    const QString config = dir.path() + QStringLiteral("/salama.conf");
    const QString cache = dir.path() + QStringLiteral("/cache");
    const QString icon = QStringLiteral("https://closed.example/i.png");
    const QString unused = QStringLiteral("https://unused.example/i.png");
    const QString later = QStringLiteral("https://later.example/i.png");
    const auto keepIcon = [](Core &core, const QString &address) {
        QFile picture(QStringLiteral(SALAMA_SOURCE_DIR "/icons/86x86/harbour-salama.png"));
        picture.open(QIODevice::ReadOnly);
        core.siteIcons()->receive(QVariantMap{
            {QStringLiteral("address"), address},
            {QStringLiteral("image"), QString::fromLatin1(picture.readAll().toBase64())}});
    };
    const auto keepsIcon = [](Core &core, const QString &address) {
        return !core.siteIcons()->source(address, 0).isEmpty();
    };
    {
        Core core(dir.path(), config, dir.path(), cache);
        const auto load = [&core](const QString &url) {
            const int id = core.tabs()->newTab(url);
            core.tabs()->updateUrl(id, url);
            return id;
        };
        const int closed = load(QStringLiteral("https://closed.example/"));
        load(QStringLiteral("https://open.example/"));
        keepIcon(core, icon);
        core.tabs()->updateFavicon(closed, icon);
        core.tabs()->closeTabById(closed);
        core.bookmarks()->add(QStringLiteral("https://mark.example/"), QStringLiteral("Mark"));
        core.downloads()->observe(
            core.downloads()->topic(),
            QVariantMap{{QStringLiteral("msg"), QStringLiteral("dl-start")},
                        {QStringLiteral("id"), 1.0},
                        {QStringLiteral("displayName"), QStringLiteral("a.pdf")},
                        {QStringLiteral("sourceUrl"), QStringLiteral("https://f.example/a.pdf")},
                        {QStringLiteral("targetPath"), QString()}});
        QVERIFY(core.searchEngines()->askForEngine(QStringLiteral("Find"),
                                                   QStringLiteral("https://find.example/o")));
        QVERIFY(core.searchEngines()->offerEngine(QStringLiteral("Find"),
                                                  QStringLiteral("https://find.example/o"),
                                                  QString(), findDescription()));
        QCOMPARE(core.history()->count(), 2);
        QCOMPARE(core.downloads()->count(), 1);
        QCOMPARE(core.tabs()->closedTabs()->count(), 1);

        QVERIFY(!core.privacySettings()->clearHistoryOnClose());
        core.clearOnClose();
        QCOMPARE(core.searchEngines()->foundEngines().count(), 1);
        QCOMPARE(core.history()->count(), 2);
        QCOMPARE(core.downloads()->count(), 1);

        QVERIFY(keepsIcon(core, icon));
        keepIcon(core, unused);
        core.clearOnClose();
        QVERIFY(keepsIcon(core, icon));
        QVERIFY(!keepsIcon(core, unused));
        core.privacySettings()->setClearHistoryOnClose(true);
        core.clearOnClose();
        QVERIFY(!keepsIcon(core, icon));
        QCOMPARE(core.history()->count(), 0);
        QCOMPARE(core.downloads()->count(), 0);
        QCOMPARE(core.tabs()->closedTabs()->count(), 0);
        QVERIFY(core.searchEngines()->foundEngines().isEmpty());
        QCOMPARE(core.tabs()->count(), 1);
        QCOMPARE(core.bookmarks()->count(), 1);

        load(QStringLiteral("https://later.example/"));
        QCOMPARE(core.history()->count(), 1);
        keepIcon(core, later);
        QVERIFY(keepsIcon(core, later));
    }
    Core again(dir.path(), config, dir.path(), cache);
    QVERIFY(!keepsIcon(again, later));
    QCOMPARE(again.history()->count(), 0);
    QCOMPARE(again.bookmarks()->count(), 1);

    again.privacySettings()->setClearHistoryOnClose(false);
    keepIcon(again, unused);
    QVERIFY(keepsIcon(again, unused));
    Core third(dir.path(), config, dir.path(), cache);
    QVERIFY(!keepsIcon(third, unused));
}

void tst_core::wiresHistoryAndBookmarksToTheStartPage()
{
    QTemporaryDir dir;
    Core core(dir.path(), dir.path() + QStringLiteral("/salama.conf"), dir.path());
    Salama::StartPage *start = core.startPage();
    QVERIFY(start != nullptr);
    QCOMPARE(start->topSites()->count(), 0);
    start->watch();

    const int id = core.tabs()->newTab(QString());
    core.tabs()->updateUrl(id, QStringLiteral("https://a.example/"));
    QCOMPARE(start->topSites()->count(), 1);
    QCOMPARE(start->recentPages()->count(), 1);
    core.tabs()->updateTitle(id, QStringLiteral("Alpha"));
    QCOMPARE(start->recentPages()->sites().first().title, QStringLiteral("Alpha"));
    core.tabs()->updateFavicon(id, QStringLiteral("https://a.example/icon.png"));
    QCOMPARE(start->topSites()->sites().first().favicon,
             QStringLiteral("https://a.example/icon.png"));

    const int mark =
        core.bookmarks()->add(QStringLiteral("https://a.example/"), QStringLiteral("A"));
    QCOMPARE(start->bookmarks()->count(), 1);
    core.bookmarks()->edit(mark, QStringLiteral("https://a.example/"), QStringLiteral("Mark"));
    QCOMPARE(start->bookmarks()->sites().first().title, QStringLiteral("Mark"));
    core.bookmarks()->remove(0);
    QCOMPARE(start->bookmarks()->count(), 0);

    core.history()->removeUrl(QStringLiteral("https://a.example/"));
    QCOMPARE(start->topSites()->count(), 0);
    QCOMPARE(start->recentPages()->count(), 0);
}

void tst_core::allowedSitesStayLoadedBehindOthers()
{
    QTemporaryDir dir;
    Core core(dir.path(), dir.path() + QStringLiteral("/salama.conf"), dir.path());
    TabModel *tabs = core.tabs();
    const auto isLive = [tabs](int tabId) {
        return tabs->data(tabs->index(tabs->indexOf(tabId), 0), roleId(TabModel::Role::Live))
            .toBool();
    };
    const QString chat = QStringLiteral("https://chat.example");
    core.notificationPermissions()->setAllowed(chat, true);
    core.notificationPermissions()->setAllowed(QStringLiteral("https://blocked.example"), false);
    QList<int> chats;
    for (int i = 0; i <= TabModel::KeptTabLimit; ++i) {
        chats.append(tabs->newTab(chat + QStringLiteral("/room%1").arg(i)));
    }
    const int blocked = tabs->newTab(QStringLiteral("https://blocked.example/"));
    QList<int> others;
    for (int i = 0; i < TabModel::LiveTabLimit; ++i) {
        others.append(tabs->newTab(QStringLiteral("https://other%1.example/").arg(i)));
    }

    QVERIFY(!isLive(blocked));
    QVERIFY(!isLive(chats.takeFirst()));
    for (const int tabId : chats + others) {
        QVERIFY(isLive(tabId));
    }

    core.notificationPermissions()->remove(chat);
    for (const int tabId : chats) {
        QVERIFY(!isLive(tabId));
    }
    for (const int tabId : others) {
        QVERIFY(isLive(tabId));
    }
}

void tst_core::startPageWaitsUntilShown()
{
    QTemporaryDir dir;
    Core core(dir.path(), dir.path() + QStringLiteral("/salama.conf"), dir.path());
    Salama::StartPage *start = core.startPage();
    QSignalSpy reads(start->recentPages(), &QAbstractItemModel::modelReset);
    const int id = core.tabs()->newTab(QString());
    core.tabs()->updateUrl(id, QStringLiteral("https://a.example/"));
    core.tabs()->updateTitle(id, QStringLiteral("Alpha"));
    core.bookmarks()->add(QStringLiteral("https://b.example/"), QStringLiteral("B"));
    QCOMPARE(reads.count(), 0);
    QCOMPARE(start->recentPages()->count(), 0);

    start->watch();
    QCOMPARE(reads.count(), 1);
    QCOMPARE(start->recentPages()->sites().first().title, QStringLiteral("Alpha"));
    QCOMPARE(start->bookmarks()->count(), 1);
    start->watch();
    start->unwatch();
    core.tabs()->updateUrl(id, QStringLiteral("https://c.example/"));
    QCOMPARE(start->recentPages()->sites().first().url, QStringLiteral("https://c.example/"));
    start->unwatch();
    const int counted = reads.count();
    core.tabs()->updateUrl(id, QStringLiteral("https://d.example/"));
    QCOMPARE(reads.count(), counted);
    start->unwatch();
    start->watch();
    QCOMPARE(start->recentPages()->sites().first().url, QStringLiteral("https://d.example/"));
    core.tabs()->updateUrl(id, QStringLiteral("https://e.example/"));
    QCOMPARE(start->recentPages()->sites().first().url, QStringLiteral("https://e.example/"));
}

void tst_core::wiresAddedEnginesToTheStartPage()
{
    QTemporaryDir dir;
    Core core(dir.path(), dir.path() + QStringLiteral("/salama.conf"), dir.path());
    core.startPage()->watch();
    const int id = core.tabs()->newTab(QString());
    core.tabs()->updateUrl(id, QStringLiteral("https://find.example/results?query=forest"));
    QCOMPARE(core.startPage()->topSites()->count(), 1);

    const QString href = QStringLiteral("https://find.example/opensearch.xml");
    QVERIFY(core.searchEngines()->askForEngine(QStringLiteral("Find"), href));
    QVERIFY(core.searchEngines()->offerEngine(QStringLiteral("Find"), href, QString(),
                                              findDescription()));
    QVERIFY(core.searchEngines()->addFoundEngine(href));
    QCOMPARE(core.startPage()->topSites()->count(), 0);

    core.searchEngines()->removeAddedEngines();
    QCOMPARE(core.startPage()->topSites()->count(), 1);
}

QTEST_GUILESS_MAIN(tst_core)
#include "tst_core.moc"
