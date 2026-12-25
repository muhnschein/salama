// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
// Copyright (c) 2013 Jolla Ltd., (c) 2021 Open Mobile Platform LLC: sailfish-browser
// apps/history/declarativetabmodel.{h,cpp}
#pragma once

#include "ModelRoles.h"

#include "Tab.h"

#include <QAbstractListModel>
#include <QHash>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <functional>

namespace Salama {

class ClosedTabModel;
class GroupTabModel;
class TabGroupModel;
class TabPersistence;
class ThumbnailWriter;

class TabModel : public QAbstractListModel // NOSONAR(cpp:S1448)
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int activeTabIndex READ activeTabIndex NOTIFY activeTabChanged)
    Q_PROPERTY(int activeTabId READ activeTabId NOTIFY activeTabChanged)
    Q_PROPERTY(QString activeUrl READ activeUrl NOTIFY activeTabDataChanged)
    Q_PROPERTY(QString activeTitle READ activeTitle NOTIFY activeTabDataChanged)
    Q_PROPERTY(QString activeFavicon READ activeFavicon NOTIFY activeTabDataChanged)
    Q_PROPERTY(
        int currentGroupId READ currentGroupId WRITE setCurrentGroupId NOTIFY currentGroupChanged)
    Q_PROPERTY(int currentGroupIndex READ currentGroupIndex NOTIFY currentGroupChanged)
    Q_PROPERTY(int activeMediaState READ activeMediaState NOTIFY activeMediaChanged)
    Q_PROPERTY(bool activeMuted READ activeMuted NOTIFY activeMediaChanged)
    Q_PROPERTY(QString activeMediaTitle READ activeMediaTitle NOTIFY activeMediaChanged)
    Q_PROPERTY(QString activeMediaArtist READ activeMediaArtist NOTIFY activeMediaChanged)
    Q_PROPERTY(QString activeMediaPicture READ activeMediaPicture NOTIFY activeMediaChanged)

public:
    enum class Role
    {
        TabId = Qt::UserRole + 1,
        Url,
        Title,
        Favicon,
        Thumbnail,
        Active,
        Group,
        Live,
        Media,
        Muted,
        DesktopVersion
    };

    enum MediaState // NOSONAR(cpp:S3642)
    {
        NoMedia,
        MediaPlaying,
        MediaPaused
    };
    Q_ENUM(MediaState)

    struct MediaMetadata
    {
        QString title;
        QString artist;
        QString artwork;
        QString picture;

        friend bool operator==(const MediaMetadata &lhs, const MediaMetadata &rhs)
        {
            return lhs.title == rhs.title && lhs.artist == rhs.artist &&
                   lhs.artwork == rhs.artwork && lhs.picture == rhs.picture;
        }

        friend bool operator!=(const MediaMetadata &lhs, const MediaMetadata &rhs)
        {
            return !(lhs == rhs);
        }
    };

    explicit TabModel(TabPersistence *persistence, QString thumbnailDirectory = QString(),
                      QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const;
    int activeTabIndex() const;
    int activeTabId() const;
    QString activeUrl() const;
    QString activeTitle() const;
    QString activeFavicon() const;
    int activeMediaState() const;
    bool activeMuted() const;
    QString activeMediaTitle() const;
    QString activeMediaArtist() const;
    QString activeMediaPicture() const;
    const QList<Tab> &tabs() const;

    Q_INVOKABLE int newTab(const QString &url);
    Q_INVOKABLE int newTabInDefaultGroup(const QString &url);
    Q_INVOKABLE int newTabBehind(const QString &url, const QString &title);
    Q_INVOKABLE void activateTab(int index);
    Q_INVOKABLE bool activateTabById(int tabId);
    Q_INVOKABLE void closeTab(int index);
    Q_INVOKABLE void closeTabById(int tabId);
    Q_INVOKABLE void moveTab(int from, int to);
    Q_INVOKABLE void closeActiveTab();
    Q_INVOKABLE void leaveTab(int tabId);
    Q_INVOKABLE void closeAllTabs();
    Q_INVOKABLE int indexOf(int tabId) const;
    Q_INVOKABLE int tabIdForUrl(const QString &url) const;
    Q_INVOKABLE QString groupNameOf(int tabId) const;

    Q_INVOKABLE void updateUrl(int tabId, const QString &url, bool samePage = false);
    Q_INVOKABLE void request(int tabId, const QString &url);
    Q_INVOKABLE void showTitle(int tabId, const QString &title);
    Q_INVOKABLE void updateTitle(int tabId, const QString &title);
    Q_INVOKABLE bool awaitsVisit(int tabId) const;
    Q_INVOKABLE void updateFavicon(int tabId, const QString &favicon);
    Q_INVOKABLE void showStartPage(int tabId);

    Q_INVOKABLE QString thumbnailPath(int tabId);
    Q_INVOKABLE void updateThumbnail(int tabId, const QString &path);
    Q_INVOKABLE bool storeThumbnail(int tabId, const QVariant &image);
    ThumbnailWriter *thumbnailWriter() const
    {
        return m_thumbnailWriter;
    }

    MediaState mediaState(int tabId) const;
    MediaState shownMediaState(int tabId) const;
    void setMediaState(int tabId, MediaState state);
    MediaMetadata mediaMetadata(int tabId) const;
    void setMediaMetadata(int tabId, const MediaMetadata &metadata);
    bool isMuted(int tabId) const;
    void setMuted(int tabId, bool muted);
    Q_INVOKABLE void setDesktopVersion(int tabId, bool desktop);

    const QList<TabGroup> &groups() const;
    int groupIndexOf(int groupId) const;
    int defaultGroupId() const;
    int tabCountInGroup(int groupId) const;
    int currentGroupId() const;
    int currentGroupIndex() const;
    void setCurrentGroupId(int groupId);
    int addGroup(const QString &name);
    void renameGroup(int groupId, const QString &name);
    bool removeGroup(int groupId);
    bool ungroup(int groupId);
    bool moveGroup(int from, int to);
    bool moveTabToGroup(int tabId, int groupId);
    QStringList groupThumbnails(int groupId, int limit) const;

    static const int LiveTabLimit = 5;
    static const int KeptTabLimit = 3;
    int liveTabLimit() const;
    void setLiveTabLimit(int limit);
    void keepLoaded(std::function<bool(const QString &url)> wanted);
    void refreshLive();

    GroupTabModel *groupTabs() const;
    TabGroupModel *groupModel() const;
    ClosedTabModel *closedTabs() const;

    static bool isExternalUrl(const QString &url);

signals:
    void countChanged();
    void activeTabLeaving(int tabId);
    void activeTabChanged();
    void recentTabsChanged();
    void activeTabDataChanged();
    void activeMediaChanged();
    void tabAdded(int tabId);
    void tabClosed(int tabId);
    void visited(const QString &url);
    void titleUpdated(const QString &url, const QString &title);
    void faviconUpdated(const QString &url, const QString &favicon);
    void currentGroupChanged();
    void groupsChanged();

private:
    void load();
    int insertTab(const QString &url, const QString &title);
    void ensureGroups();
    QSet<int> liveSet() const;
    void setActiveTab(int tabId);
    void applyActiveTab(int tabId);
    void applyCurrentGroup(int groupId);
    int successorOf(int index) const;
    template <typename Wanted> int mostRecentTab(Wanted wanted) const;
    int mostRecentTabId(int groupId) const;
    int mostRecentTabOutside(int groupId) const;
    int groupRowFor(int index) const;
    void stampActive();
    void notifyRow(int index, Role role);
    void showUrl(int index, const QString &url);
    void persist(const Tab &tab) const;
    void discardThumbnail(const QString &path) const;
    void thumbnailWritten(int tabId, const QString &requested, const QString &path, bool saved);

    TabPersistence *m_persistence;
    QString m_thumbnailDirectory;
    QList<Tab> m_tabs;
    QList<TabGroup> m_groups;
    QList<int> m_awaitingVisit;
    GroupTabModel *m_groupTabs;
    TabGroupModel *m_groupModel;
    ClosedTabModel *m_closedTabs;
    QSet<int> m_liveIds;
    QHash<int, MediaState> m_media;
    QSet<int> m_muted;
    QSet<int> m_desktop;
    QHash<int, MediaMetadata> m_metadata;
    std::function<bool(const QString &url)> m_keepsLoaded;
    int m_liveLimit = 0;
    int m_activeTabId = 0;
    int m_currentGroupId = 0;
    int m_nextTabId = 1;
    int m_nextGroupId = 1;
    qint64 m_activationClock = 0;
    int m_thumbnailCounter = 0;
    ThumbnailWriter *m_thumbnailWriter;
    QHash<int, QString> m_pendingThumbnails;
};

}
