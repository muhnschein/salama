// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "Core.h"

#include "tabs/ClosedTabModel.h"

#include <initializer_list>

namespace Salama {

Core::Core(const QString &dataDirectory, const QString &configFilePath,
           const QString &downloadDirectory, const QString &cacheDirectory, QObject *parent)
    : QObject(parent)
    , m_storage(dataDirectory)
    , m_tabPersistence(m_storage)
    , m_tabs(&m_tabPersistence, cacheDirectory)
    , m_tabSearch(&m_tabs)
    , m_history(m_storage)
    , m_bookmarks(m_storage)
    , m_downloads(m_storage, downloadDirectory)
    , m_settings(configFilePath)
    , m_omnibar(&m_tabs, &m_bookmarks, &m_history, &m_downloads, m_settings.search(),
                m_settings.privacy())
    , m_pageMedia(&m_tabs)
    , m_tabHistory(m_storage)
    , m_reader(*m_settings.reader())
    , m_startPage(m_storage, *m_settings.searchEngines())
    , m_webNotifications(&m_notificationPermissions,
                         cacheDirectory + QStringLiteral("/notifications"))
    , m_siteIcons(m_storage, cacheDirectory + QStringLiteral("/icons"))
{
    connect(&m_tabs, &TabModel::visited, &m_history, [this](const QString &url) {
        if (m_settings.privacy()->rememberHistory()) {
            m_history.visit(url);
        }
    });
    connect(&m_tabs, &TabModel::titleUpdated, &m_history, &HistoryModel::updateTitle);
    connect(&m_tabs, &TabModel::faviconUpdated, &m_bookmarks, &BookmarkModel::updateFavicon);
    connect(&m_tabs, &TabModel::faviconUpdated, &m_history, &HistoryModel::updateFavicon);
    const std::initializer_list<const QAbstractItemModel *> startPageSources{&m_history,
                                                                             &m_bookmarks};
    for (const QAbstractItemModel *source : startPageSources) {
        connect(source, &QAbstractItemModel::modelReset, &m_startPage, &StartPage::sourceChanged);
        connect(source, &QAbstractItemModel::rowsInserted, &m_startPage, &StartPage::sourceChanged);
        connect(source, &QAbstractItemModel::rowsRemoved, &m_startPage, &StartPage::sourceChanged);
        connect(source, &QAbstractItemModel::rowsMoved, &m_startPage, &StartPage::sourceChanged);
        connect(source, &QAbstractItemModel::dataChanged, &m_startPage, &StartPage::sourceChanged);
    }
    connect(m_settings.searchEngines(), &SearchEngines::enginesChanged, &m_startPage,
            &StartPage::sourceChanged);
    connect(&m_tabs, &TabModel::activeTabDataChanged, &m_bookmarks,
            [this]() { m_bookmarks.setActiveUrl(m_tabs.activeUrl()); });
    m_bookmarks.setActiveUrl(m_tabs.activeUrl());

    connect(&m_sitePermissions, &SitePermissions::decided, &m_notificationPermissions,
            [this](int kind, const QString &origin, int decision) {
                if (kind == SitePermissions::Notifications) {
                    m_notificationPermissions.adopt(origin, decision);
                }
            });
    connect(&m_notificationPermissions, &NotificationPermissions::decided, &m_sitePermissions,
            [this](const QString &origin, int capability) {
                m_sitePermissions.adopt(SitePermissions::Notifications, origin, capability);
            });

    m_tabs.setLiveTabLimit(TabModel::LiveTabLimit);
    m_tabs.keepLoaded(
        [this](const QString &url) { return m_notificationPermissions.isAllowed(url); });
    connect(&m_notificationPermissions, &NotificationPermissions::sitesChanged, &m_tabs,
            &TabModel::refreshLive);

    connect(&m_pageActivity, &PageActivity::playStateChanged, &m_pageMedia, &PageMedia::refresh);
    connect(&m_pageActivity, &PageActivity::backgroundChanged, &m_pageMedia,
            [this]() { m_pageMedia.setBackground(m_pageActivity.background()); });

    clearOnClose();
}

void Core::clearOnClose()
{
    if (m_settings.privacy()->clearHistoryOnClose()) {
        m_history.clear();
        m_downloads.clear();
        m_tabs.closedTabs()->clear();
        m_settings.searchEngines()->forgetFoundEngines();
    }
    m_siteIcons.dropUnused();
}

Storage &Core::storage()
{
    return m_storage;
}

TabModel *Core::tabs()
{
    return &m_tabs;
}

TabSearchModel *Core::tabSearch()
{
    return &m_tabSearch;
}

HistoryModel *Core::history()
{
    return &m_history;
}

BookmarkModel *Core::bookmarks()
{
    return &m_bookmarks;
}

DownloadModel *Core::downloads()
{
    return &m_downloads;
}

Settings *Core::settings()
{
    return m_settings.general();
}

SearchEngines *Core::searchEngines()
{
    return m_settings.searchEngines();
}

SearchSettings *Core::searchSettings()
{
    return m_settings.search();
}

ReaderSettings *Core::readerSettings()
{
    return m_settings.reader();
}

CoverSettings *Core::coverSettings()
{
    return m_settings.cover();
}

PrivacySettings *Core::privacySettings()
{
    return m_settings.privacy();
}

DohSettings *Core::dohSettings()
{
    return m_settings.doh();
}

StartPageSettings *Core::startPageSettings()
{
    return m_settings.startPage();
}

SitePermissionSettings *Core::sitePermissionSettings()
{
    return m_settings.sitePermissions();
}

OmnibarModel *Core::omnibar()
{
    return &m_omnibar;
}

EngineMessages *Core::engineMessages()
{
    return &m_engineMessages;
}

EngineNotices *Core::engineNotices()
{
    return &m_engineNotices;
}

PageActivity *Core::pageActivity()
{
    return &m_pageActivity;
}

PageMedia *Core::pageMedia()
{
    return &m_pageMedia;
}

PageDocument *Core::pageDocument()
{
    return &m_pageDocument;
}

TabHistory *Core::tabHistory()
{
    return &m_tabHistory;
}

Reader *Core::reader()
{
    return &m_reader;
}

StartPage *Core::startPage()
{
    return &m_startPage;
}

ShareReceiver *Core::shareReceiver()
{
    return &m_shareReceiver;
}

NotificationPermissions *Core::notificationPermissions()
{
    return &m_notificationPermissions;
}

SitePermissions *Core::sitePermissions()
{
    return &m_sitePermissions;
}

SiteIcons *Core::siteIcons()
{
    return &m_siteIcons;
}

WebNotifications *Core::webNotifications()
{
    return &m_webNotifications;
}

}
