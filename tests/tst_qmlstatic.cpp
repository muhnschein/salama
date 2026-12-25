// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "Core.h"
#include "downloads/DownloadSearch.h"
#include "tabs/ClosedTabModel.h"
#include "tabs/GroupTabModel.h"
#include "tabs/TabGroupModel.h"

#include <QDirIterator>
#include <QMetaEnum>
#include <QMetaMethod>
#include <QMetaProperty>
#include <QRegularExpression>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

using Salama::BookmarkModel;
using Salama::ClosedTabModel;
using Salama::CoverSettings;
using Salama::DownloadModel;
using Salama::DownloadSearch;
using Salama::EngineMessages;
using Salama::EngineNotices;
using Salama::GroupTabModel;
using Salama::HistoryModel;
using Salama::NotificationPermissions;
using Salama::OmnibarModel;
using Salama::PageActivity;
using Salama::PageMedia;
using Salama::PrivacySettings;
using Salama::Reader;
using Salama::ReaderSettings;
using Salama::SearchEngines;
using Salama::SearchSettings;
using Salama::Settings;
using Salama::SiteListModel;
using Salama::SitePermissions;
using Salama::SitePermissionSettings;
using Salama::StartPage;
using Salama::StartPageSettings;
using Salama::Storage;
using Salama::TabGroupModel;
using Salama::TabModel;
using Salama::TabSearchModel;
using Salama::WebNotifications;

namespace {

const char *const QmlDir = SALAMA_SOURCE_DIR "/qml";

QStringList qmlFiles()
{
    QStringList files;
    QDirIterator it(QLatin1String(QmlDir), QStringList{QStringLiteral("*.qml")}, QDir::Files,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        files.append(QDir(QLatin1String(QmlDir)).relativeFilePath(it.next()));
    }
    files.sort();
    return files;
}

QString readFile(const QString &relative)
{
    QFile file(QLatin1String(QmlDir) + QLatin1Char('/') + relative);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    return QString::fromUtf8(file.readAll());
}

QSet<QString> metaMembers(const QMetaObject *meta)
{
    QSet<QString> members;
    for (int i = 0; i < meta->propertyCount(); ++i) {
        members.insert(QString::fromLatin1(meta->property(i).name()));
    }
    for (int i = 0; i < meta->methodCount(); ++i) {
        members.insert(QString::fromLatin1(meta->method(i).name()));
    }
    for (int i = 0; i < meta->enumeratorCount(); ++i) {
        const QMetaEnum metaEnum = meta->enumerator(i);
        members.insert(QString::fromLatin1(metaEnum.name()));
        for (int key = 0; key < metaEnum.keyCount(); ++key) {
            members.insert(QString::fromLatin1(metaEnum.key(key)));
        }
    }
    return members;
}

QSet<QString> roleSet(const QAbstractItemModel &model)
{
    QSet<QString> roles;
    for (const QByteArray &role : model.roleNames()) {
        roles.insert(QString::fromLatin1(role));
    }
    return roles;
}

}

class tst_qmlstatic : public QObject
{
    Q_OBJECT

private slots:
    void filesExist();
    void webViewImportOnlyInBrowserPage();
    void delegateRolesExist();
    void singletonMembersExist();
    void textsDoNotMeasureThemselves();
    void siteIconsComeFromThePhone();
};

void tst_qmlstatic::filesExist()
{
    const QStringList files = qmlFiles();
    QVERIFY(files.contains(QStringLiteral("harbour-salama.qml")));
    QVERIFY(files.contains(QStringLiteral("pages/BrowserPage.qml")));
    QVERIFY(files.count() >= 10);
}

void tst_qmlstatic::webViewImportOnlyInBrowserPage()
{
    const QRegularExpression webView(QStringLiteral("^\\s*import\\s+Sailfish\\.WebView\\b"),
                                     QRegularExpression::MultilineOption);
    const QRegularExpression webEngine(QStringLiteral("^\\s*import\\s+Sailfish\\.WebEngine\\b"),
                                       QRegularExpression::MultilineOption);
    const QStringList engineAllowed{QStringLiteral("pages/BrowserPage.qml"),
                                    QStringLiteral("components/BrowsingDataClearer.qml"),
                                    QStringLiteral("components/NotificationCenter.qml"),
                                    QStringLiteral("components/EnginePreferences.qml")};

    bool browserPageImportsWebView = false;
    for (const QString &file : qmlFiles()) {
        const QString source = readFile(file);
        if (webView.match(source).hasMatch()) {
            QVERIFY2(file == QStringLiteral("pages/BrowserPage.qml"),
                     qPrintable(QStringLiteral("Sailfish.WebView imported in %1").arg(file)));
            browserPageImportsWebView = true;
        }
        if (webEngine.match(source).hasMatch()) {
            QVERIFY2(engineAllowed.contains(file),
                     qPrintable(QStringLiteral("Sailfish.WebEngine imported in %1").arg(file)));
        }
    }
    QVERIFY(browserPageImportsWebView);
}

void tst_qmlstatic::delegateRolesExist()
{
    QTemporaryDir dir;
    Storage storage(dir.path());
    TabModel tabs(nullptr);
    TabSearchModel search(&tabs);
    HistoryModel history(storage);
    BookmarkModel bookmarks(storage);
    DownloadModel downloads(storage, dir.path());
    DownloadSearch downloadSearch;
    downloadSearch.setDownloads(&downloads);
    QSettings file(dir.path() + QStringLiteral("/salama.conf"), QSettings::IniFormat);
    SearchEngines searchEngines(file);
    SearchSettings searchSettings(file, searchEngines);
    PrivacySettings privacySettings(file);
    OmnibarModel omnibar(&tabs, &bookmarks, &history, &downloads, &searchSettings,
                         &privacySettings);
    SiteListModel sites;
    NotificationPermissions notificationSites;
    SitePermissions sitePermissions;

    const QHash<QString, QSet<QString>> expected{
        {QStringLiteral("pages/BrowserPage.qml"), roleSet(tabs)},
        {QStringLiteral("components/TabViewLoader.qml"), roleSet(tabs)},
        {QStringLiteral("components/TabsView.qml"), roleSet(*tabs.groupTabs()) + roleSet(search)},
        {QStringLiteral("components/TabPreview.qml"), roleSet(*tabs.groupTabs())},
        {QStringLiteral("components/TabGroupStrip.qml"), roleSet(*tabs.groupModel())},
        {QStringLiteral("components/TabGroupDelegate.qml"), roleSet(*tabs.groupModel())},
        {QStringLiteral("pages/TabGroupsPage.qml"), roleSet(*tabs.groupModel())},
        {QStringLiteral("components/TabSearchDelegate.qml"), roleSet(search)},
        {QStringLiteral("components/ClosedTabDelegate.qml"), roleSet(*tabs.closedTabs())},
        {QStringLiteral("components/RecentlyClosedPanel.qml"), roleSet(*tabs.closedTabs())},
        {QStringLiteral("pages/HistoryPage.qml"), roleSet(history)},
        {QStringLiteral("components/HistoryDelegate.qml"), roleSet(history)},
        {QStringLiteral("pages/BookmarksPage.qml"), roleSet(bookmarks)},
        {QStringLiteral("components/BookmarkDelegate.qml"), roleSet(bookmarks)},
        {QStringLiteral("pages/DownloadsPage.qml"), roleSet(downloadSearch)},
        {QStringLiteral("components/DownloadDelegate.qml"), roleSet(downloadSearch)},
        {QStringLiteral("components/OmnibarView.qml"), roleSet(omnibar)},
        {QStringLiteral("components/OmnibarResultRow.qml"), roleSet(omnibar)},
        {QStringLiteral("components/StartPageView.qml"), roleSet(sites)},
        {QStringLiteral("components/StartPagePreview.qml"), roleSet(sites)},
        {QStringLiteral("pages/NotificationSettingsPage.qml"), roleSet(notificationSites)},
        {QStringLiteral("pages/SiteExceptionsPage.qml"), roleSet(sitePermissions)},
    };

    const QRegularExpression reference(QStringLiteral("\\bmodel\\.([A-Za-z_][A-Za-z0-9_]*)"));
    int checked = 0;
    for (const QString &file : qmlFiles()) {
        const QString source = readFile(file);
        QRegularExpressionMatchIterator it = reference.globalMatch(source);
        while (it.hasNext()) {
            const QString role = it.next().captured(1);
            QVERIFY2(expected.contains(file),
                     qPrintable(QStringLiteral("%1 binds model.%2 but is not mapped to a model")
                                    .arg(file, role)));
            QVERIFY2(
                expected.value(file).contains(role),
                qPrintable(
                    QStringLiteral("%1 binds model.%2 which its model lacks").arg(file, role)));
            ++checked;
        }
    }
    QVERIFY(checked > 10);
}

void tst_qmlstatic::singletonMembersExist()
{
    const QHash<QString, QSet<QString>> members{
        {QStringLiteral("TabModel"), metaMembers(&TabModel::staticMetaObject)},
        {QStringLiteral("GroupTabs"), metaMembers(&GroupTabModel::staticMetaObject)},
        {QStringLiteral("ClosedTabs"), metaMembers(&ClosedTabModel::staticMetaObject)},
        {QStringLiteral("TabGroups"), metaMembers(&TabGroupModel::staticMetaObject)},
        {QStringLiteral("TabSearch"), metaMembers(&TabSearchModel::staticMetaObject)},
        {QStringLiteral("HistoryModel"), metaMembers(&HistoryModel::staticMetaObject)},
        {QStringLiteral("BookmarkModel"), metaMembers(&BookmarkModel::staticMetaObject)},
        {QStringLiteral("DownloadModel"), metaMembers(&DownloadModel::staticMetaObject)},
        {QStringLiteral("Settings"), metaMembers(&Settings::staticMetaObject)},
        {QStringLiteral("SearchEngines"), metaMembers(&SearchEngines::staticMetaObject)},
        {QStringLiteral("SearchSettings"), metaMembers(&SearchSettings::staticMetaObject)},
        {QStringLiteral("ReaderSettings"), metaMembers(&ReaderSettings::staticMetaObject)},
        {QStringLiteral("CoverSettings"), metaMembers(&CoverSettings::staticMetaObject)},
        {QStringLiteral("PrivacySettings"), metaMembers(&PrivacySettings::staticMetaObject)},
        {QStringLiteral("StartPageSettings"), metaMembers(&StartPageSettings::staticMetaObject)},
        {QStringLiteral("Omnibar"), metaMembers(&OmnibarModel::staticMetaObject)},
        {QStringLiteral("EngineMessages"), metaMembers(&EngineMessages::staticMetaObject)},
        {QStringLiteral("EngineNotices"), metaMembers(&EngineNotices::staticMetaObject)},
        {QStringLiteral("PageActivity"), metaMembers(&PageActivity::staticMetaObject)},
        {QStringLiteral("PageMedia"), metaMembers(&PageMedia::staticMetaObject)},
        {QStringLiteral("Reader"), metaMembers(&Reader::staticMetaObject)},
        {QStringLiteral("StartPage"), metaMembers(&StartPage::staticMetaObject)},
        {QStringLiteral("NotificationPermissions"),
         metaMembers(&NotificationPermissions::staticMetaObject)},
        {QStringLiteral("WebNotifications"), metaMembers(&WebNotifications::staticMetaObject)},
        {QStringLiteral("SitePermissions"), metaMembers(&SitePermissions::staticMetaObject)},
        {QStringLiteral("SitePermissionSettings"),
         metaMembers(&SitePermissionSettings::staticMetaObject)},
    };
    const QRegularExpression reference(QStringLiteral(
        "\\b(TabModel|GroupTabs|TabGroups|TabSearch|ClosedTabs|HistoryModel|"
        "BookmarkModel|DownloadModel|Settings|SearchEngines|SearchSettings|ReaderSettings|"
        "CoverSettings|PrivacySettings|StartPageSettings|Omnibar|EngineMessages|EngineNotices|"
        "PageActivity|PageMedia|Reader|StartPage|NotificationPermissions|"
        "WebNotifications|SitePermissions|SitePermissionSettings)\\."
        "([A-Za-z_][A-Za-z0-9_]*)"));

    int checked = 0;
    for (const QString &file : qmlFiles()) {
        const QString source = readFile(file);
        QRegularExpressionMatchIterator it = reference.globalMatch(source);
        while (it.hasNext()) {
            const QRegularExpressionMatch match = it.next();
            const QString singleton = match.captured(1);
            const QString member = match.captured(2);
            QVERIFY2(members.value(singleton).contains(member),
                     qPrintable(QStringLiteral("%1 uses %2.%3 which does not exist")
                                    .arg(file, singleton, member)));
            ++checked;
        }
    }
    QVERIFY(checked > 20);
}

void tst_qmlstatic::textsDoNotMeasureThemselves()
{
    const QRegularExpression opening(QStringLiteral("\\b(?:Label|Text)\\s*\\{"));
    const QRegularExpression named(QStringLiteral("^[^{]*\\{\\s*id:\\s*(\\w+)"));
    const QString measure = QStringLiteral("(?:implicit|content|painted)(?:Width|Height)\\b");
    const QStringList files = qmlFiles();
    QStringList offences;
    int texts = 0;
    for (const QString &file : files) {
        const QString source = readFile(file);
        QRegularExpressionMatchIterator it = opening.globalMatch(source);
        while (it.hasNext()) {
            const QRegularExpressionMatch match = it.next();
            int depth = 1;
            int end = match.capturedEnd();
            for (; end < source.size() && depth > 0; ++end) {
                if (source.at(end) == QLatin1Char('{')) {
                    ++depth;
                } else if (source.at(end) == QLatin1Char('}')) {
                    --depth;
                }
            }
            const QString block = source.mid(match.capturedStart(), end - match.capturedStart());
            const QString id = named.match(block).captured(1);
            const QString own = QStringLiteral("(?<![\\w.])") +
                                (id.isEmpty() ? QString() : QStringLiteral("(?:%1\\.)?").arg(id));
            ++texts;
            if (QRegularExpression(own + measure).match(block).hasMatch()) {
                offences.append(file);
            }
        }
    }
    QVERIFY(texts > 50);
    QVERIFY2(offences.isEmpty(), qPrintable(offences.join(QLatin1Char(' '))));
}

void tst_qmlstatic::siteIconsComeFromThePhone()
{
    const QRegularExpression address(
        QStringLiteral("\\b(source|address):[^\\n]*(?:[fF]avicon|\\bfetched|\\brow\\.icon)\\b"));
    const QStringList files = qmlFiles();
    QStringList offences;
    int icons = 0;
    for (const QString &file : files) {
        QRegularExpressionMatchIterator it = address.globalMatch(readFile(file));
        while (it.hasNext()) {
            if (it.next().captured(1) == QLatin1String("address")) {
                ++icons;
            } else {
                offences.append(file);
            }
        }
    }
    QVERIFY2(offences.isEmpty(), qPrintable(offences.join(QLatin1Char(' '))));
    QVERIFY(icons > 0);
}

QTEST_GUILESS_MAIN(tst_qmlstatic)
#include "tst_qmlstatic.moc"
