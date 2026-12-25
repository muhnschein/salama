// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "settings/CoverSettings.h"
#include "settings/DohSettings.h"
#include "settings/PrivacySettings.h"
#include "settings/ReaderSettings.h"
#include "settings/SearchSettings.h"
#include "settings/Settings.h"
#include "settings/SettingsSections.h"
#include "settings/StartPageSettings.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QPolygonF>
#include <QRegularExpression>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QUrl>
#include <QtTest>

#include <algorithm>

using Salama::CoverSettings;
using Salama::DohSettings;
using Salama::PrivacySettings;
using Salama::ReaderSettings;
using Salama::SearchSettings;
using Salama::Settings;
using Salama::StartPageSettings;
using Sections = Salama::SettingsSections;

class tst_settings : public QObject
{
    Q_OBJECT

private slots:
    void defaults();
    void persistsValues();
    void searchEngineSelection();
    void searchUrl();
    void urlForInput_data();
    void urlForInput();
    void displayAddress_data();
    void displayAddress();
    void trackingProtection();
    void readerStyle();
    void readerColorsOfAnEarlierRelease();
    void isAddress_data();
    void isAddress();
    void omnibarSources();
    void historySwitches();
    void blockNotificationRequests();
    void pageZoom();
    void quickAction();
    void quickActionBookmark();
    void quickActionIcon();
    void coverIconPath_data();
    void coverIconPath();
    void coverIconSourceDrawsEveryGlyph();
    void ownCoverIconsAreAsBoldAsPlatforms();
    void coverIconUrlsCarryDrawingStamp();
    void artworkShowsLauncherBolt();
    void startPage();
    void retiresTheHomePage();
    void tutorialShown();
    void websiteColors();
    void isSearchUrl_data();
    void isSearchUrl();
    void notchGuard();
    void notchGuardOfAnEarlierRelease_data();
    void notchGuardOfAnEarlierRelease();
    void fixedToolbar();
    void linkPreview();
    void contentSwitches();
    void globalPrivacyControlTakesDoNotTracksPlace_data();
    void globalPrivacyControlTakesDoNotTracksPlace();
    void httpsOnly();
    void dohProtection();
    void dohProvider();
    void dohProviderProblem_data();
    void dohProviderProblem();
    void dohDomainOf_data();
    void dohDomainOf();
    void dohExceptions();
};

void tst_settings::defaults()
{
    QTemporaryDir dir;
    Sections settings(dir.path() + QStringLiteral("/salama.conf"));
    QCOMPARE(settings.search()->engine(), SearchSettings::defaultEngine());
    QCOMPARE(settings.search()->engineIndex(), 0);
    QCOMPARE(settings.general()->notchGuard(), int(Settings::NotchGuardAutomatic));
    QVERIFY(settings.general()->cutoutGuard());
    QVERIFY(!settings.general()->fixedToolbar());
    QVERIFY(settings.general()->linkPreview());
    QVERIFY(settings.privacy()->globalPrivacyControl());
    QVERIFY(settings.privacy()->javascript());
    QVERIFY(settings.privacy()->httpsOnly());
    QCOMPARE(settings.doh()->protection(), int(DohSettings::ProtectionIncreased));
    QCOMPARE(settings.doh()->provider(), DohSettings::defaultProvider());
    QVERIFY(settings.doh()->exceptions().isEmpty());
    QCOMPARE(settings.searchEngines()->engineNames().count(),
             settings.searchEngines()->engineKeys().count());
    QCOMPARE(settings.searchEngines()->engineNames().first(), QStringLiteral("Qwant"));
    QVERIFY(settings.searchEngines()->engineNames().contains(QStringLiteral("Ecosia")));
    QVERIFY(!settings.searchEngines()->engineKeys().contains(QStringLiteral("google")));
    QVERIFY(!settings.searchEngines()->engineKeys().contains(QStringLiteral("bing")));
    QVERIFY(!settings.searchEngines()->engineKeys().contains(QStringLiteral("duckduckgo")));
    QVERIFY(!settings.searchEngines()->engineKeys().contains(QStringLiteral("wikipedia")));
    QVERIFY(settings.searchEngines()->engineKeys().contains(QStringLiteral("startpage")));
}

void tst_settings::persistsValues()
{
    QTemporaryDir dir;
    const QString path = dir.path() + QStringLiteral("/salama.conf");
    {
        Sections settings(path);
        QSignalSpy guardSpy(settings.general(), &Settings::notchGuardChanged);

        settings.general()->setNotchGuard(Settings::NotchGuardDisabled);
        settings.general()->setNotchGuard(Settings::NotchGuardDisabled);
        QCOMPARE(guardSpy.count(), 1);
        settings.search()->setEngine(QStringLiteral("startpage"));
    }
    Sections reloaded(path);
    QCOMPARE(reloaded.general()->notchGuard(), int(Settings::NotchGuardDisabled));
    QVERIFY(!reloaded.general()->cutoutGuard());
    QCOMPARE(reloaded.search()->engine(), QStringLiteral("startpage"));
}

void tst_settings::searchEngineSelection()
{
    QTemporaryDir dir;
    Sections settings(dir.path() + QStringLiteral("/salama.conf"));
    QSignalSpy spy(settings.search(), &SearchSettings::engineChanged);

    settings.search()->setEngine(QStringLiteral("nonsense"));
    QCOMPARE(spy.count(), 0);
    settings.search()->setEngineIndex(-1);
    settings.search()->setEngineIndex(99);
    QCOMPARE(spy.count(), 0);

    settings.search()->setEngineIndex(2);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(settings.search()->engine(), QStringLiteral("startpage"));
    QCOMPARE(settings.search()->engineIndex(), 2);
    settings.search()->setEngine(QStringLiteral("startpage"));
    QCOMPARE(spy.count(), 1);
}

void tst_settings::searchUrl()
{
    QTemporaryDir dir;
    Sections settings(dir.path() + QStringLiteral("/salama.conf"));
    QCOMPARE(settings.search()->searchUrl(QStringLiteral("sailfish os")),
             QStringLiteral("https://www.qwant.com/?q=sailfish%20os"));
    settings.search()->setEngine(QStringLiteral("ecosia"));
    QCOMPARE(settings.search()->searchUrl(QStringLiteral(" a&b ")),
             QStringLiteral("https://www.ecosia.org/search?q=a%26b"));
}

void tst_settings::urlForInput_data()
{
    QTest::addColumn<QString>("input");
    QTest::addColumn<QString>("expected");

    QTest::newRow("empty") << QString() << QString();
    QTest::newRow("blank") << QStringLiteral("   ") << QString();
    QTest::newRow("https") << QStringLiteral("https://example.org/a?b=c#d")
                           << QStringLiteral("https://example.org/a?b=c#d");
    QTest::newRow("http") << QStringLiteral("http://example.org")
                          << QStringLiteral("http://example.org");
    QTest::newRow("about") << QStringLiteral("about:blank") << QStringLiteral("about:blank");
    QTest::newRow("host") << QStringLiteral("example.org") << QStringLiteral("http://example.org");
    QTest::newRow("host path") << QStringLiteral("example.org/path?q=1")
                               << QStringLiteral("http://example.org/path?q=1");
    QTest::newRow("host port") << QStringLiteral("example.org:8443")
                               << QStringLiteral("https://example.org:8443");
    QTest::newRow("localhost") << QStringLiteral("localhost:8080")
                               << QStringLiteral("http://localhost:8080");
    QTest::newRow("ipv4") << QStringLiteral("192.168.1.1/admin")
                          << QStringLiteral("http://192.168.1.1/admin");
    QTest::newRow("trimmed") << QStringLiteral("  example.org  ")
                             << QStringLiteral("http://example.org");
    QTest::newRow("word") << QStringLiteral("sailfish")
                          << QStringLiteral("https://www.qwant.com/?q=sailfish");
    QTest::newRow("words") << QStringLiteral("jolla phone 2026")
                           << QStringLiteral("https://www.qwant.com/?q=jolla%20phone%202026");
    QTest::newRow("dotted words") << QStringLiteral("what is example.org")
                                  << QStringLiteral(
                                         "https://www.qwant.com/?q=what%20is%20example.org");
    QTest::newRow("question") << QStringLiteral("how? really")
                              << QStringLiteral("https://www.qwant.com/?q=how%3F%20really");
    QTest::newRow("port out of range")
        << QStringLiteral("example.org:99999")
        << QStringLiteral("https://www.qwant.com/?q=example.org%3A99999");
    QTest::newRow("year") << QStringLiteral("1984")
                          << QStringLiteral("https://www.qwant.com/?q=1984");
    QTest::newRow("phone number") << QStringLiteral("0401234567")
                                  << QStringLiteral("https://www.qwant.com/?q=0401234567");
    QTest::newRow("fraction") << QStringLiteral("3.14")
                              << QStringLiteral("https://www.qwant.com/?q=3.14");
    QTest::newRow("always") << QStringLiteral("24/7")
                            << QStringLiteral("https://www.qwant.com/?q=24%2F7");
    QTest::newRow("ratio") << QStringLiteral("16:9")
                           << QStringLiteral("https://www.qwant.com/?q=16%3A9");
    QTest::newRow("hex") << QStringLiteral("0xff")
                         << QStringLiteral("https://www.qwant.com/?q=0xff");
    QTest::newRow("e-mail") << QStringLiteral("me@example.org")
                            << QStringLiteral("https://www.qwant.com/?q=me%40example.org");
    QTest::newRow("ipv4 port") << QStringLiteral("192.168.1.1:8080")
                               << QStringLiteral("http://192.168.1.1:8080");
    QTest::newRow("typed number address")
        << QStringLiteral("http://1984") << QStringLiteral("http://0.0.7.192");
    QTest::newRow("name port") << QStringLiteral("nas:5000") << QStringLiteral("http://nas:5000");
    QTest::newRow("name port path") << QStringLiteral("my-nas:5000/photos?a=b@c")
                                    << QStringLiteral("http://my-nas:5000/photos?a=b@c");
    QTest::newRow("domain port") << QStringLiteral("nas.example:5000")
                                 << QStringLiteral("https://nas.example:5000");
    QTest::newRow("host query") << QStringLiteral("example.org?q=1")
                                << QStringLiteral("http://example.org?q=1");
    QTest::newRow("host fragment")
        << QStringLiteral("example.org#a") << QStringLiteral("http://example.org#a");
    QTest::newRow("ipv6") << QStringLiteral("[::1]:80") << QStringLiteral("http://[::1]:80");
    QTest::newRow("at in path") << QStringLiteral("example.org/@me")
                                << QStringLiteral("http://example.org/@me");
    QTest::newRow("home name port")
        << QStringLiteral("octopi.local:5000") << QStringLiteral("http://octopi.local:5000");
    QTest::newRow("home domain port")
        << QStringLiteral("tv.home.arpa:8123/a") << QStringLiteral("http://tv.home.arpa:8123/a");
    QTest::newRow("public name like home")
        << QStringLiteral("local.example:8443") << QStringLiteral("https://local.example:8443");
}

void tst_settings::urlForInput()
{
    QFETCH(QString, input);
    QFETCH(QString, expected);
    QTemporaryDir dir;
    Sections settings(dir.path() + QStringLiteral("/salama.conf"));
    QCOMPARE(settings.search()->urlForInput(input), expected);
}

void tst_settings::displayAddress_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<QString>("expected");

    QTest::newRow("www") << QStringLiteral("https://www.bellard.org/")
                         << QStringLiteral("bellard.org");
    QTest::newRow("path and query")
        << QStringLiteral("https://example.org/a/b?c=d#e") << QStringLiteral("example.org");
    QTest::newRow("subdomain kept") << QStringLiteral("https://en.wikipedia.org/wiki/Sailfish")
                                    << QStringLiteral("en.wikipedia.org");
    QTest::newRow("wwwsomething") << QStringLiteral("https://wwwhat.example/")
                                  << QStringLiteral("wwwhat.example");
    QTest::newRow("http") << QStringLiteral("http://example.org/") << QStringLiteral("example.org");
    QTest::newRow("port") << QStringLiteral("http://localhost:8080/app")
                          << QStringLiteral("localhost");
    QTest::newRow("default port") << QStringLiteral("https://example.org:443/")
                                  << QStringLiteral("example.org");
    QTest::newRow("ipv4") << QStringLiteral("http://192.168.1.1/admin")
                          << QStringLiteral("192.168.1.1");
    QTest::newRow("about") << QStringLiteral("about:blank") << QStringLiteral("about:blank");
    QTest::newRow("file") << QStringLiteral("file:///home/user/page.html")
                          << QStringLiteral("file:///home/user/page.html");
    QTest::newRow("empty") << QString() << QString();
}

void tst_settings::displayAddress()
{
    QFETCH(QString, url);
    QFETCH(QString, expected);
    QCOMPARE(SearchSettings::displayAddress(url), expected);
}

void tst_settings::trackingProtection()
{
    QTemporaryDir dir;
    const QString path = QDir(dir.path()).absoluteFilePath(QStringLiteral("salama.conf"));
    Sections settings(path);
    QSignalSpy spy(settings.privacy(), &PrivacySettings::trackingProtectionChanged);

    QCOMPARE(settings.privacy()->trackingProtection(),
             int(PrivacySettings::TrackingProtectionStandard));

    settings.privacy()->setTrackingProtection(PrivacySettings::TrackingProtectionStrict);
    QCOMPARE(settings.privacy()->trackingProtection(),
             int(PrivacySettings::TrackingProtectionStrict));
    QCOMPARE(spy.count(), 1);
    settings.privacy()->setTrackingProtection(PrivacySettings::TrackingProtectionStrict);
    QCOMPARE(spy.count(), 1);

    settings.privacy()->setTrackingProtection(3);
    settings.privacy()->setTrackingProtection(-1);
    QCOMPARE(settings.privacy()->trackingProtection(),
             int(PrivacySettings::TrackingProtectionStrict));
    QCOMPARE(spy.count(), 1);

    settings.privacy()->setTrackingProtection(PrivacySettings::TrackingProtectionOff);
    QCOMPARE(spy.count(), 2);
    {
        Sections again(path);
        QCOMPARE(again.privacy()->trackingProtection(),
                 int(PrivacySettings::TrackingProtectionOff));
    }

    {
        QSettings raw(path, QSettings::IniFormat);
        raw.setValue(QStringLiteral("trackingProtection"), 9);
    }
    {
        Sections again(path);
        QCOMPARE(again.privacy()->trackingProtection(),
                 int(PrivacySettings::TrackingProtectionStandard));
    }
}

void tst_settings::readerStyle()
{
    QTemporaryDir dir;
    const QString path = QDir(dir.path()).absoluteFilePath(QStringLiteral("salama.conf"));
    {
        Sections settings(path);
        QCOMPARE(settings.reader()->colors(), int(ReaderSettings::Ambience));
        QCOMPARE(settings.reader()->typeface(), int(ReaderSettings::SansSerif));
        QCOMPARE(settings.reader()->textSize(), int(ReaderSettings::TextSizeDefault));
        QCOMPARE(int(ReaderSettings::TextSizeDefault), 5);

        QSignalSpy colors(settings.reader(), &ReaderSettings::colorsChanged);
        QSignalSpy typeface(settings.reader(), &ReaderSettings::typefaceChanged);
        QSignalSpy size(settings.reader(), &ReaderSettings::textSizeChanged);

        settings.reader()->setColors(ReaderSettings::Sepia);
        settings.reader()->setColors(ReaderSettings::Sepia);
        settings.reader()->setColors(ReaderSettings::Ambience + 1);
        settings.reader()->setColors(-1);
        QCOMPARE(settings.reader()->colors(), int(ReaderSettings::Sepia));
        QCOMPARE(colors.count(), 1);

        settings.reader()->setTypeface(ReaderSettings::Serif);
        settings.reader()->setTypeface(ReaderSettings::Serif);
        settings.reader()->setTypeface(2);
        settings.reader()->setTypeface(-1);
        QCOMPARE(settings.reader()->typeface(), int(ReaderSettings::Serif));
        QCOMPARE(typeface.count(), 1);

        settings.reader()->setTextSize(ReaderSettings::TextSizeMax);
        settings.reader()->setTextSize(ReaderSettings::TextSizeMax);
        settings.reader()->setTextSize(ReaderSettings::TextSizeMax + 1);
        settings.reader()->setTextSize(ReaderSettings::TextSizeMin - 1);
        QCOMPARE(settings.reader()->textSize(), int(ReaderSettings::TextSizeMax));
        QCOMPARE(size.count(), 1);
        settings.reader()->setTextSize(ReaderSettings::TextSizeMin);
        QCOMPARE(size.count(), 2);
    }
    {
        Sections again(path);
        QCOMPARE(again.reader()->colors(), int(ReaderSettings::Sepia));
        QCOMPARE(again.reader()->typeface(), int(ReaderSettings::Serif));
        QCOMPARE(again.reader()->textSize(), int(ReaderSettings::TextSizeMin));
    }
    {
        QSettings raw(path, QSettings::IniFormat);
        raw.setValue(QStringLiteral("readerColorScheme"), 9);
        raw.setValue(QStringLiteral("readerTypeface"), 5);
        raw.setValue(QStringLiteral("readerTextSize"), 40);
    }
    {
        Sections again(path);
        QCOMPARE(again.reader()->colors(), int(ReaderSettings::Ambience));
        QCOMPARE(again.reader()->typeface(), int(ReaderSettings::SansSerif));
        QCOMPARE(again.reader()->textSize(), int(ReaderSettings::TextSizeDefault));
    }
}

void tst_settings::readerColorsOfAnEarlierRelease()
{
    QTemporaryDir dir;
    const QString path = QDir(dir.path()).absoluteFilePath(QStringLiteral("salama.conf"));
    const auto earlier = [&path](int colors) {
        QSettings raw(path, QSettings::IniFormat);
        raw.clear();
        raw.setValue(QStringLiteral("readerColors"), colors);
    };
    const auto kept = [&path]() {
        return QSettings(path, QSettings::IniFormat).contains(QStringLiteral("readerColors"));
    };

    earlier(ReaderSettings::Automatic);
    {
        Sections settings(path);
        QCOMPARE(settings.reader()->colors(), int(ReaderSettings::Ambience));
        settings.reader()->setColors(ReaderSettings::Automatic);
    }
    QVERIFY(!kept());
    {
        Sections again(path);
        QCOMPARE(again.reader()->colors(), int(ReaderSettings::Automatic));
    }

    earlier(ReaderSettings::Sepia);
    {
        Sections settings(path);
        QCOMPARE(settings.reader()->colors(), int(ReaderSettings::Sepia));
    }
    QVERIFY(!kept());
    {
        Sections again(path);
        QCOMPARE(again.reader()->colors(), int(ReaderSettings::Sepia));
    }
}

void tst_settings::isAddress_data()
{
    QTest::addColumn<QString>("input");
    QTest::addColumn<bool>("expected");

    QTest::newRow("host") << QStringLiteral("example.org") << true;
    QTest::newRow("host path") << QStringLiteral("example.org/path?q=1") << true;
    QTest::newRow("host port") << QStringLiteral("example.org:8443") << true;
    QTest::newRow("localhost") << QStringLiteral("localhost") << true;
    QTest::newRow("localhost port") << QStringLiteral("localhost:8080") << true;
    QTest::newRow("ipv4") << QStringLiteral("192.168.1.1") << true;
    QTest::newRow("https") << QStringLiteral("https://example.org/a?b=c#d") << true;
    QTest::newRow("about") << QStringLiteral("about:blank") << true;
    QTest::newRow("trimmed") << QStringLiteral("  example.org  ") << true;
    QTest::newRow("word") << QStringLiteral("sailfish") << false;
    QTest::newRow("words") << QStringLiteral("jolla phone 2026") << false;
    QTest::newRow("dotted words") << QStringLiteral("what is example.org") << false;
    QTest::newRow("unknown scheme") << QStringLiteral("gopher:hole") << false;
    QTest::newRow("port out of range") << QStringLiteral("example.org:99999") << false;
    QTest::newRow("empty") << QString() << false;
    QTest::newRow("blank") << QStringLiteral("   ") << false;
    QTest::newRow("ipv4 highest") << QStringLiteral("255.255.255.255") << true;
    QTest::newRow("ipv4 part too big") << QStringLiteral("192.168.1.256") << false;
    QTest::newRow("ipv4 leading zero") << QStringLiteral("192.168.01.1") << false;
    QTest::newRow("ipv4 five parts") << QStringLiteral("01.23.45.67.89") << false;
    QTest::newRow("version") << QStringLiteral("5.2.0.22.1") << false;
    QTest::newRow("mixed version") << QStringLiteral("v5.2") << false;
    QTest::newRow("hex port") << QStringLiteral("0xff:80") << false;
    QTest::newRow("dotted hex") << QStringLiteral("a.0xff") << false;
    QTest::newRow("trailing dots") << QStringLiteral("hello...") << false;
    QTest::newRow("digit name port") << QStringLiteral("raspberry4:3000") << true;
    QTest::newRow("digit domain") << QStringLiteral("1und1.example") << true;
    QTest::newRow("port zero") << QStringLiteral("nas:0") << false;
    QTest::newRow("port past last") << QStringLiteral("nas:65536") << false;
    QTest::newRow("last port") << QStringLiteral("nas:65535") << true;
    QTest::newRow("fraction and port") << QStringLiteral("3.14:80") << false;
    QTest::newRow("umlaut name port") << QStringLiteral("küche:80") << true;
    QTest::newRow("language and port") << QStringLiteral("c++:17") << false;
    QTest::newRow("name alone with path") << QStringLiteral("nas/photos") << false;
    QTest::newRow("question mark last") << QStringLiteral("node.js?") << false;
    QTest::newRow("user and password") << QStringLiteral("me:secret@example.org") << false;
    QTest::newRow("ipv6") << QStringLiteral("[fe80::1]") << true;
    QTest::newRow("ipv6 port") << QStringLiteral("[::1]:80") << true;
    QTest::newRow("ipv6 broken") << QStringLiteral("[::1::2]") << false;
    QTest::newRow("ipv4 in brackets") << QStringLiteral("[1.2.3.4]") << false;
}

void tst_settings::isAddress()
{
    QFETCH(QString, input);
    QFETCH(bool, expected);
    QTemporaryDir dir;
    Sections settings(dir.path() + QStringLiteral("/salama.conf"));
    QCOMPARE(settings.search()->isAddress(input), expected);
    const QString url = settings.search()->urlForInput(input);
    if (!input.trimmed().isEmpty()) {
        QCOMPARE(url == settings.search()->searchUrl(input), !expected);
    }
}

void tst_settings::omnibarSources()
{
    QTemporaryDir dir;
    const QString path = QDir(dir.path()).absoluteFilePath(QStringLiteral("salama.conf"));
    {
        Sections settings(path);
        QVERIFY(settings.search()->omnibarTabs());
        QVERIFY(settings.search()->omnibarBookmarks());
        QVERIFY(settings.search()->omnibarHistory());
        QVERIFY(settings.search()->omnibarDownloads());

        QSignalSpy tabs(settings.search(), &SearchSettings::omnibarTabsChanged);
        QSignalSpy bookmarks(settings.search(), &SearchSettings::omnibarBookmarksChanged);
        QSignalSpy history(settings.search(), &SearchSettings::omnibarHistoryChanged);
        QSignalSpy downloads(settings.search(), &SearchSettings::omnibarDownloadsChanged);

        settings.search()->setOmnibarTabs(true);
        QCOMPARE(tabs.count(), 0);
        settings.search()->setOmnibarTabs(false);
        settings.search()->setOmnibarTabs(false);
        QCOMPARE(tabs.count(), 1);
        settings.search()->setOmnibarHistory(false);
        settings.search()->setOmnibarHistory(false);
        QCOMPARE(history.count(), 1);
        settings.search()->setOmnibarBookmarks(false);
        settings.search()->setOmnibarBookmarks(true);
        QCOMPARE(bookmarks.count(), 2);
        settings.search()->setOmnibarDownloads(false);
        QCOMPARE(downloads.count(), 1);
        QCOMPARE(tabs.count(), 1);
        QCOMPARE(history.count(), 1);
    }
    {
        Sections again(path);
        QVERIFY(!again.search()->omnibarTabs());
        QVERIFY(again.search()->omnibarBookmarks());
        QVERIFY(!again.search()->omnibarHistory());
        QVERIFY(!again.search()->omnibarDownloads());
    }
    QSettings raw(path, QSettings::IniFormat);
    QCOMPARE(raw.value(QStringLiteral("omnibarTabs")).toBool(), false);
    QCOMPARE(raw.value(QStringLiteral("omnibarBookmarks")).toBool(), true);
    QCOMPARE(raw.value(QStringLiteral("omnibarHistory")).toBool(), false);
    QCOMPARE(raw.value(QStringLiteral("omnibarDownloads")).toBool(), false);
}

void tst_settings::historySwitches()
{
    QTemporaryDir dir;
    const QString path = QDir(dir.path()).absoluteFilePath(QStringLiteral("salama.conf"));
    {
        Sections settings(path);
        QVERIFY(settings.privacy()->rememberHistory());
        QVERIFY(!settings.privacy()->clearHistoryOnClose());
        QSignalSpy remember(settings.privacy(), &PrivacySettings::rememberHistoryChanged);
        QSignalSpy clear(settings.privacy(), &PrivacySettings::clearHistoryOnCloseChanged);

        settings.privacy()->setRememberHistory(true);
        settings.privacy()->setClearHistoryOnClose(false);
        QCOMPARE(remember.count(), 0);
        QCOMPARE(clear.count(), 0);
        settings.privacy()->setRememberHistory(false);
        settings.privacy()->setRememberHistory(false);
        settings.privacy()->setClearHistoryOnClose(true);
        settings.privacy()->setClearHistoryOnClose(true);
        QCOMPARE(remember.count(), 1);
        QCOMPARE(clear.count(), 1);
    }
    Sections again(path);
    QVERIFY(!again.privacy()->rememberHistory());
    QVERIFY(again.privacy()->clearHistoryOnClose());
    QSettings raw(path, QSettings::IniFormat);
    QCOMPARE(raw.value(QStringLiteral("rememberHistory")).toBool(), false);
    QCOMPARE(raw.value(QStringLiteral("clearHistoryOnClose")).toBool(), true);
}

void tst_settings::blockNotificationRequests()
{
    QTemporaryDir dir;
    const QString path = QDir(dir.path()).absoluteFilePath(QStringLiteral("salama.conf"));
    {
        Sections settings(path);
        QVERIFY(!settings.privacy()->blockNotificationRequests());
        QSignalSpy spy(settings.privacy(), &PrivacySettings::blockNotificationRequestsChanged);
        settings.privacy()->setBlockNotificationRequests(false);
        QCOMPARE(spy.count(), 0);
        settings.privacy()->setBlockNotificationRequests(true);
        settings.privacy()->setBlockNotificationRequests(true);
        QCOMPARE(spy.count(), 1);
    }
    Sections again(path);
    QVERIFY(again.privacy()->blockNotificationRequests());
    QSettings raw(path, QSettings::IniFormat);
    QCOMPARE(raw.value(QStringLiteral("blockNotificationRequests")).toBool(), true);
}

void tst_settings::pageZoom()
{
    QCOMPARE(Settings::pageZoom(1.0), 2.0);
    QCOMPARE(Settings::pageZoom(1.5), 2.5);
    QCOMPARE(Settings::pageZoom(2.0), 3.5);
    QCOMPARE(Settings::pageZoom(2.25), 4.0);
}

void tst_settings::quickAction()
{
    QTemporaryDir dir;
    const QString path = QDir(dir.path()).absoluteFilePath(QStringLiteral("salama.conf"));
    Sections settings(path);
    QSignalSpy spy(settings.cover(), &CoverSettings::quickActionChanged);

    QCOMPARE(settings.cover()->quickAction(), int(CoverSettings::QuickActionSearch));
    QCOMPARE(int(CoverSettings::QuickActionNone), 0);
    QCOMPARE(int(CoverSettings::QuickActionSearch), 1);
    QCOMPARE(int(CoverSettings::QuickActionBookmarks), 2);
    QCOMPARE(int(CoverSettings::QuickActionBookmark), 3);
    QCOMPARE(int(CoverSettings::QuickActionDownloads), 4);
    QCOMPARE(int(CoverSettings::QuickActionHistory), 5);

    settings.cover()->setQuickAction(CoverSettings::QuickActionHistory);
    settings.cover()->setQuickAction(CoverSettings::QuickActionHistory);
    QCOMPARE(settings.cover()->quickAction(), int(CoverSettings::QuickActionHistory));
    QCOMPARE(spy.count(), 1);
    settings.cover()->setQuickAction(CoverSettings::QuickActionHistory + 1);
    settings.cover()->setQuickAction(-1);
    QCOMPARE(settings.cover()->quickAction(), int(CoverSettings::QuickActionHistory));
    QCOMPARE(spy.count(), 1);
    settings.cover()->setQuickAction(CoverSettings::QuickActionNone);
    QCOMPARE(spy.count(), 2);
    {
        Sections again(path);
        QCOMPARE(again.cover()->quickAction(), int(CoverSettings::QuickActionNone));
    }
    {
        QSettings raw(path, QSettings::IniFormat);
        QCOMPARE(raw.value(QStringLiteral("quickAction")).toInt(), 0);
        raw.setValue(QStringLiteral("quickAction"), 12);
    }
    {
        Sections again(path);
        QCOMPARE(again.cover()->quickAction(), int(CoverSettings::QuickActionSearch));
    }
}

void tst_settings::quickActionBookmark()
{
    QTemporaryDir dir;
    const QString path = QDir(dir.path()).absoluteFilePath(QStringLiteral("salama.conf"));
    {
        Sections settings(path);
        QSignalSpy spy(settings.cover(), &CoverSettings::quickActionBookmarkChanged);
        QCOMPARE(settings.cover()->quickActionBookmark(), 0);
        QVERIFY(settings.cover()->quickActionBookmarkUrl().isEmpty());
        QVERIFY(settings.cover()->quickActionBookmarkTitle().isEmpty());

        settings.cover()->setQuickActionBookmark(4, QStringLiteral("https://a.example/"),
                                                 QStringLiteral("A"));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(settings.cover()->quickActionBookmark(), 4);
        QCOMPARE(settings.cover()->quickActionBookmarkUrl(), QStringLiteral("https://a.example/"));
        QCOMPARE(settings.cover()->quickActionBookmarkTitle(), QStringLiteral("A"));
        settings.cover()->setQuickActionBookmark(4, QStringLiteral("https://a.example/"),
                                                 QStringLiteral("A"));
        QCOMPARE(spy.count(), 1);
        settings.cover()->setQuickActionBookmark(-2, QStringLiteral("https://b.example/"),
                                                 QStringLiteral("B"));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(settings.cover()->quickActionBookmark(), 4);

        settings.cover()->setQuickActionBookmark(9, QStringLiteral("https://a.example/"),
                                                 QStringLiteral("A"));
        QCOMPARE(spy.count(), 2);
        settings.cover()->setQuickActionBookmark(9, QStringLiteral("https://a.example/"),
                                                 QStringLiteral("Alpha"));
        QCOMPARE(spy.count(), 3);
        QCOMPARE(settings.cover()->quickAction(), int(CoverSettings::QuickActionSearch));
    }
    {
        Sections again(path);
        QCOMPARE(again.cover()->quickActionBookmark(), 9);
        QCOMPARE(again.cover()->quickActionBookmarkUrl(), QStringLiteral("https://a.example/"));
        QCOMPARE(again.cover()->quickActionBookmarkTitle(), QStringLiteral("Alpha"));

        QSignalSpy spy(again.cover(), &CoverSettings::quickActionBookmarkChanged);
        again.cover()->setQuickActionBookmark(0, QStringLiteral("https://a.example/"),
                                              QStringLiteral("Alpha"));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(again.cover()->quickActionBookmark(), 0);
        QVERIFY(again.cover()->quickActionBookmarkUrl().isEmpty());
        QVERIFY(again.cover()->quickActionBookmarkTitle().isEmpty());
        again.cover()->setQuickActionBookmark(0, QString(), QString());
        QCOMPARE(spy.count(), 1);
    }
    {
        QSettings raw(path, QSettings::IniFormat);
        raw.setValue(QStringLiteral("quickActionBookmark"), -5);
    }
    Sections again(path);
    QCOMPARE(again.cover()->quickActionBookmark(), 0);
}

void tst_settings::quickActionIcon()
{
    QTemporaryDir dir;
    const QString path = QDir(dir.path()).absoluteFilePath(QStringLiteral("salama.conf"));
    Sections settings(path);
    QSignalSpy spy(settings.cover(), &CoverSettings::quickActionIconChanged);

    QCOMPARE(settings.cover()->quickActionIcons(),
             (QStringList{QStringLiteral("globe"), QStringLiteral("heart"), QStringLiteral("home"),
                          QStringLiteral("work"), QStringLiteral("news"), QStringLiteral("music"),
                          QStringLiteral("shop"), QStringLiteral("star")}));
    QCOMPARE(settings.cover()->quickActionIcon(), QStringLiteral("globe"));

    settings.cover()->setQuickActionIcon(QStringLiteral("music"));
    settings.cover()->setQuickActionIcon(QStringLiteral("music"));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(settings.cover()->quickActionIcon(), QStringLiteral("music"));
    settings.cover()->setQuickActionIcon(QStringLiteral("rocket"));
    settings.cover()->setQuickActionIcon(QString());
    QCOMPARE(spy.count(), 1);
    QCOMPARE(settings.cover()->quickActionIcon(), QStringLiteral("music"));
    {
        Sections again(path);
        QCOMPARE(again.cover()->quickActionIcon(), QStringLiteral("music"));
    }
    {
        QSettings raw(path, QSettings::IniFormat);
        raw.setValue(QStringLiteral("quickActionIcon"), QStringLiteral("Music"));
    }
    Sections again(path);
    QCOMPARE(again.cover()->quickActionIcon(), QStringLiteral("globe"));
}

void tst_settings::coverIconPath_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<qreal>("size");
    QTest::addColumn<bool>("onDark");
    QTest::addColumn<QString>("expected");

    QTest::newRow("exact") << QStringLiteral("news") << qreal(48) << true
                           << QStringLiteral("art/cover/news-48-white.png");
    QTest::newRow("black") << QStringLiteral("shop") << qreal(40) << false
                           << QStringLiteral("art/cover/shop-40-black.png");
    QTest::newRow("down") << QStringLiteral("globe") << qreal(51.9) << true
                          << QStringLiteral("art/cover/globe-48-white.png");
    QTest::newRow("up") << QStringLiteral("globe") << qreal(52.1) << true
                        << QStringLiteral("art/cover/globe-56-white.png");
    QTest::newRow("halfway") << QStringLiteral("globe") << qreal(36) << false
                             << QStringLiteral("art/cover/globe-40-black.png");
    QTest::newRow("small") << QStringLiteral("history") << qreal(12) << true
                           << QStringLiteral("art/cover/history-32-white.png");
    QTest::newRow("large") << QStringLiteral("downloads") << qreal(200) << true
                           << QStringLiteral("art/cover/downloads-64-white.png");
    QTest::newRow("absurd") << QStringLiteral("home") << qreal(1e300) << false
                            << QStringLiteral("art/cover/home-64-black.png");
    QTest::newRow("negative") << QStringLiteral("home") << qreal(-8) << false
                              << QStringLiteral("art/cover/home-32-black.png");
}

void tst_settings::coverIconPath()
{
    QFETCH(QString, name);
    QFETCH(qreal, size);
    QFETCH(bool, onDark);
    QFETCH(QString, expected);
    QCOMPARE(CoverSettings::iconPath(name, size, onDark), expected);
}

namespace {
const QStringList &platformCoverIcons()
{
    static const QStringList names{
        QStringLiteral("alarm"),         QStringLiteral("answer"),    QStringLiteral("backup"),
        QStringLiteral("camera"),        QStringLiteral("cancel"),    QStringLiteral("dialer"),
        QStringLiteral("favorite"),      QStringLiteral("hangup"),    QStringLiteral("location"),
        QStringLiteral("message"),       QStringLiteral("mute"),      QStringLiteral("new"),
        QStringLiteral("next"),          QStringLiteral("next-song"), QStringLiteral("pause"),
        QStringLiteral("people"),        QStringLiteral("play"),      QStringLiteral("previous"),
        QStringLiteral("previous-song"), QStringLiteral("record"),    QStringLiteral("refresh"),
        QStringLiteral("reject"),        QStringLiteral("search"),    QStringLiteral("shuffle"),
        QStringLiteral("subview"),       QStringLiteral("sync"),      QStringLiteral("timer"),
        QStringLiteral("transfers"),     QStringLiteral("unmute"),
    };
    return names;
}

QStringList coverGlyphs(Sections &settings)
{
    return QStringList{QStringLiteral("search"),     QStringLiteral("bookmarks"),
                       QStringLiteral("downloads"),  QStringLiteral("history"),
                       QStringLiteral("speaker-on"), QStringLiteral("speaker-mute")} +
           settings.cover()->quickActionIcons();
}

}

void tst_settings::coverIconSourceDrawsEveryGlyph()
{
    QTemporaryDir dir;
    Sections settings(dir.path() + QStringLiteral("/salama.conf"));
    const QDir source(QStringLiteral(SALAMA_SOURCE_DIR));
    const QString base = QUrl::fromLocalFile(source.absolutePath() + QLatin1Char('/')).toString();
    const QStringList names = coverGlyphs(settings);
    QCOMPARE(names.count(), 14);
    const auto contents = [&source](const QString &path) {
        QFile file(source.absoluteFilePath(path));
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    };
    QStringList themed;
    QStringList own;
    for (const QString &name : names) {
        const QString theme = CoverSettings::iconSource(name, 32, true, base);
        if (theme.startsWith(QStringLiteral("image://theme/icon-cover-"))) {
            themed.append(name + QLatin1Char('=') + theme.mid(14));
            QVERIFY2(platformCoverIcons().contains(theme.mid(25)), qPrintable(theme));
            QVERIFY2(!source.exists(QStringLiteral("icons/cover/%1.svg").arg(name)),
                     qPrintable(name));
            for (int size = 32; size <= 64; size += 8) {
                QCOMPARE(CoverSettings::iconSource(name, size, true, base), theme);
                QCOMPARE(CoverSettings::iconSource(name, size, false, base), theme);
            }
            continue;
        }
        own.append(name);
        QVERIFY2(source.exists(QStringLiteral("icons/cover/%1.svg").arg(name)), qPrintable(name));
        for (int size = 32; size <= 64; size += 8) {
            for (const bool onDark : {true, false}) {
                const QUrl url(CoverSettings::iconSource(name, size, onDark, base));
                const QString path = CoverSettings::iconPath(name, size, onDark);
                QCOMPARE(url.adjusted(QUrl::RemoveQuery).toString(), base + path);
                QVERIFY2(url.hasQuery(), qPrintable(url.toString()));
            }
            const QString white = CoverSettings::iconPath(name, size, true);
            const QString black = CoverSettings::iconPath(name, size, false);
            QVERIFY2(white.endsWith(QStringLiteral("-%1-white.png").arg(size)), qPrintable(white));
            QVERIFY2(black.endsWith(QStringLiteral("-%1-black.png").arg(size)), qPrintable(black));
            const QByteArray whiteFile = contents(white);
            const QByteArray blackFile = contents(black);
            QVERIFY2(!whiteFile.isEmpty(), qPrintable(white));
            QVERIFY2(!blackFile.isEmpty(), qPrintable(black));
            QVERIFY2(whiteFile != blackFile, qPrintable(black));
        }
    }
    QCOMPARE(themed, QStringList({QStringLiteral("search=icon-cover-search"),
                                  QStringLiteral("star=icon-cover-favorite")}));
    QStringList drawings = QDir(source.absoluteFilePath(QStringLiteral("icons/cover")))
                               .entryList({QStringLiteral("*.svg")}, QDir::Files, QDir::Name);
    drawings.replaceInStrings(QStringLiteral(".svg"), QString());
    own.sort();
    QCOMPARE(drawings, own);
}

void tst_settings::ownCoverIconsAreAsBoldAsPlatforms()
{
    const QDir icons(QStringLiteral(SALAMA_SOURCE_DIR "/icons/cover"));
    const QStringList files = icons.entryList({QStringLiteral("*.svg")}, QDir::Files, QDir::Name);
    QCOMPARE(files.count(), 12);
    const QRegularExpression width(QStringLiteral("stroke-width=\"([^\"]*)\""));
    const QRegularExpression tone(QStringLiteral("opacity=\"([^\"]*)\""));
    int lines = 0;
    int tones = 0;
    for (const QString &name : files) {
        QFile file(icons.absoluteFilePath(name));
        QVERIFY2(file.open(QIODevice::ReadOnly), qPrintable(name));
        const QString text = QString::fromUtf8(file.readAll());
        QVERIFY2(text.contains(QStringLiteral("viewBox=\"0 0 32 32\"")), qPrintable(name));
        for (auto match = width.globalMatch(text); match.hasNext();) {
            bool number = false;
            const qreal pixels = match.next().captured(1).toDouble(&number);
            QVERIFY2(number && pixels >= 4,
                     qPrintable(name + QLatin1Char(' ') + QString::number(pixels)));
            ++lines;
        }
        for (auto match = tone.globalMatch(text); match.hasNext();) {
            const QString value = match.next().captured(1);
            QVERIFY2(value == QStringLiteral("0.4") || value == QStringLiteral("0.6"),
                     qPrintable(name + QLatin1Char(' ') + value));
            ++tones;
        }
    }
    QVERIFY(lines > 0);
    QVERIFY(tones > 0);
}

void tst_settings::coverIconUrlsCarryDrawingStamp()
{
    QDir pictures(QStringLiteral(SALAMA_SOURCE_DIR "/art/cover"));
    QStringList files = pictures.entryList({QStringLiteral("*-*.png")}, QDir::Files);
    std::sort(files.begin(), files.end());
    QVERIFY(files.count() >= 100);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    for (const QString &name : files) {
        QFile file(pictures.absoluteFilePath(name));
        QVERIFY2(file.open(QIODevice::ReadOnly), qPrintable(name));
        hash.addData(file.readAll());
    }
    const QString stamp = QString::fromLatin1(hash.result().toHex().left(12));
    for (const QString &name : {QStringLiteral("globe"), QStringLiteral("speaker-on")}) {
        const QUrl url(CoverSettings::iconSource(name, 40, false, QStringLiteral("file:///app/")));
        QCOMPARE(url.query(), stamp);
    }
}

void tst_settings::artworkShowsLauncherBolt()
{
    const QDir source(QStringLiteral(SALAMA_SOURCE_DIR));
    QFile svg(source.absoluteFilePath(QStringLiteral("icons/harbour-salama.svg")));
    QVERIFY(svg.open(QIODevice::ReadOnly));
    const QRegularExpressionMatch match =
        QRegularExpression(QStringLiteral("id=\"bolt\" points=\"([^\"]+)\""))
            .match(QString::fromUtf8(svg.readAll()));
    QVERIFY(match.hasMatch());
    const QStringList numbers = match.captured(1).split(QLatin1Char(' '));
    QPolygonF bolt;
    for (int i = 0; i + 1 < numbers.count(); i += 2) {
        bolt << QPointF(numbers.at(i).toDouble(), numbers.at(i + 1).toDouble());
    }
    QCOMPARE(bolt.count(), 6);
    const QRectF box = bolt.boundingRect();
    QVERIFY(bolt.containsPoint(box.center(), Qt::OddEvenFill));

    const QStringList icons{QStringLiteral("icons/86x86/harbour-salama.png"),
                            QStringLiteral("icons/108x108/harbour-salama.png"),
                            QStringLiteral("icons/128x128/harbour-salama.png"),
                            QStringLiteral("icons/172x172/harbour-salama.png"),
                            QStringLiteral("art/logo.png")};
    for (const QString &path : icons) {
        const QImage image(source.absoluteFilePath(path));
        QVERIFY2(!image.isNull() && image.width() == image.height(), qPrintable(path));
        const qreal scale = image.width() / 86.0;
        const auto at = [&image, scale](qreal x, qreal y) {
            return image.pixelColor(qRound(x * scale), qRound(y * scale));
        };
        const QColor spark = at(box.center().x(), box.center().y());
        QVERIFY2(spark.red() > 230 && spark.green() > 150 && spark.blue() < 120, qPrintable(path));
        const QColor ground = at(12, 43);
        QVERIFY2(ground.alpha() == 255 && ground.blue() > 150 && ground.red() < 110,
                 qPrintable(path));
        QVERIFY2(at(3, 3).alpha() == 0, qPrintable(path));
        QVERIFY2(at(83, 3).alpha() == 255, qPrintable(path));
    }

    const QImage halftone(source.absoluteFilePath(QStringLiteral("art/cover/halftone.png")));
    QCOMPARE(halftone.size(), QSize(704, 1280));
    const qreal perUnit = 12.8;
    const QPointF shift = QRectF(halftone.rect()).center() - box.center() * perUnit;
    int solid = 0;
    for (int y = 16; y < halftone.height(); y += 32) {
        for (int x = 16; x < halftone.width(); x += 32) {
            const bool inside =
                bolt.containsPoint((QPointF(x, y) - shift) / perUnit, Qt::OddEvenFill);
            const bool drawnSolid = halftone.pixelColor(x, y).alpha() > 245;
            QVERIFY2(inside == drawnSolid, qPrintable(QStringLiteral("%1,%2").arg(x).arg(y)));
            solid += drawnSolid ? 1 : 0;
        }
    }
    QVERIFY(solid > 40);
}

void tst_settings::startPage()
{
    QTemporaryDir dir;
    const QString path = dir.path() + QStringLiteral("/salama.conf");
    {
        Sections settings(path);
        QVERIFY(!settings.startPage()->blank());
        QVERIFY(settings.startPage()->topSites());
        QVERIFY(settings.startPage()->bookmarks());
        QVERIFY(settings.startPage()->recent());
        QCOMPARE(settings.startPage()->topSiteRows(), 2);

        QSignalSpy spy(settings.startPage(), &StartPageSettings::changed);
        settings.startPage()->setTopSites(true);
        settings.startPage()->setBlank(false);
        QCOMPARE(spy.count(), 0);
        settings.startPage()->setBlank(true);
        settings.startPage()->setBlank(true);
        QCOMPARE(spy.count(), 1);
        settings.startPage()->setTopSites(false);
        settings.startPage()->setBookmarks(false);
        settings.startPage()->setRecent(false);
        QCOMPARE(spy.count(), 4);
        settings.startPage()->setRecent(true);
        QCOMPARE(spy.count(), 5);

        settings.startPage()->setTopSiteRows(2);
        settings.startPage()->setTopSiteRows(0);
        settings.startPage()->setTopSiteRows(3);
        QCOMPARE(spy.count(), 5);
        QCOMPARE(settings.startPage()->topSiteRows(), 2);
        settings.startPage()->setTopSiteRows(1);
        settings.startPage()->setTopSiteRows(1);
        QCOMPARE(spy.count(), 6);
    }
    {
        Sections reloaded(path);
        QVERIFY(reloaded.startPage()->blank());
        QVERIFY(!reloaded.startPage()->topSites());
        QVERIFY(!reloaded.startPage()->bookmarks());
        QVERIFY(reloaded.startPage()->recent());
        QCOMPARE(reloaded.startPage()->topSiteRows(), 1);
    }
    {
        QSettings file(path, QSettings::IniFormat);
        file.setValue(QStringLiteral("startPageTopSiteRows"), 5);
    }
    Sections edited(path);
    QCOMPARE(edited.startPage()->topSiteRows(), 2);
}

void tst_settings::retiresTheHomePage()
{
    QTemporaryDir dir;
    const QString path = dir.path() + QStringLiteral("/salama.conf");
    {
        QSettings old(path, QSettings::IniFormat);
        old.setValue(QStringLiteral("homePage"), QStringLiteral("https://sailfishos.org/"));
        old.setValue(QStringLiteral("cutoutGuard"), false);
    }
    {
        Sections settings(path);
        QVERIFY(!settings.general()->cutoutGuard());
    }
    QSettings file(path, QSettings::IniFormat);
    QVERIFY(!file.contains(QStringLiteral("homePage")));
    QVERIFY(file.contains(QStringLiteral("notchGuard")));
}

void tst_settings::tutorialShown()
{
    QTemporaryDir dir;
    const QString path = dir.path() + QStringLiteral("/salama.conf");
    {
        Sections settings(path);
        QVERIFY(!settings.general()->tutorialShown());
        QSignalSpy spy(settings.general(), &Settings::tutorialShownChanged);
        settings.general()->setTutorialShown(false);
        QCOMPARE(spy.count(), 0);
        settings.general()->setTutorialShown(true);
        settings.general()->setTutorialShown(true);
        QCOMPARE(spy.count(), 1);
    }
    Sections reloaded(path);
    QVERIFY(reloaded.general()->tutorialShown());
}

void tst_settings::websiteColors()
{
    QTemporaryDir dir;
    const QString path = dir.path() + QStringLiteral("/salama.conf");
    {
        Sections settings(path);
        QCOMPARE(settings.general()->websiteColors(), int(Settings::WebsiteColorsAutomatic));
        QSignalSpy spy(settings.general(), &Settings::websiteColorsChanged);
        settings.general()->setWebsiteColors(Settings::WebsiteColorsAutomatic);
        settings.general()->setWebsiteColors(Settings::WebsiteColorsDark + 1);
        settings.general()->setWebsiteColors(-1);
        QCOMPARE(spy.count(), 0);
        settings.general()->setWebsiteColors(Settings::WebsiteColorsDark);
        settings.general()->setWebsiteColors(Settings::WebsiteColorsDark);
        QCOMPARE(spy.count(), 1);
    }
    {
        Sections reloaded(path);
        QCOMPARE(reloaded.general()->websiteColors(), int(Settings::WebsiteColorsDark));
    }
    {
        QSettings raw(path, QSettings::IniFormat);
        raw.setValue(QStringLiteral("websiteColors"), 7);
    }
    Sections again(path);
    QCOMPARE(again.general()->websiteColors(), int(Settings::WebsiteColorsAutomatic));
}

void tst_settings::isSearchUrl_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<bool>("search");

    QTemporaryDir dir;
    Sections settings(dir.path() + QStringLiteral("/salama.conf"));
    for (int i = 0; i < settings.searchEngines()->engineKeys().count(); ++i) {
        settings.search()->setEngineIndex(i);
        const QString results = settings.search()->searchUrl(QStringLiteral("sailfish os"));
        QTest::newRow(qPrintable(settings.searchEngines()->engineKeys().at(i))) << results << true;
    }
    QTest::newRow("qwant, redirected")
        << QStringLiteral("https://qwant.com/?t=web&q=sailfish") << true;
    QTest::newRow("ecosia, redirected")
        << QStringLiteral("https://www.ecosia.org/search?method=index&q=sailfish") << true;
    QTest::newRow("qwant, front page") << QStringLiteral("https://www.qwant.com/") << false;
    QTest::newRow("ecosia, elsewhere")
        << QStringLiteral("https://www.ecosia.org/trees?q=sailfish") << false;
    QTest::newRow("another site's q")
        << QStringLiteral("https://example.org/search?q=sailfish") << false;
    QTest::newRow("no host") << QStringLiteral("about:blank") << false;
    QTest::newRow("empty") << QString() << false;
}

void tst_settings::isSearchUrl()
{
    QFETCH(QString, url);
    QFETCH(bool, search);
    QTemporaryDir dir;
    Sections settings(dir.path() + QStringLiteral("/salama.conf"));
    QCOMPARE(settings.searchEngines()->isSearchUrl(url), search);
}

void tst_settings::notchGuard()
{
    QTemporaryDir dir;
    const QString path = dir.path() + QStringLiteral("/salama.conf");
    {
        Sections settings(path);
        QSignalSpy spy(settings.general(), &Settings::notchGuardChanged);
        settings.general()->setNotchGuard(Settings::NotchGuardForced);
        QCOMPARE(spy.count(), 1);
        QVERIFY(settings.general()->cutoutGuard());
        settings.general()->setNotchGuard(3);
        settings.general()->setNotchGuard(-1);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(settings.general()->notchGuard(), int(Settings::NotchGuardForced));
    }
    Sections reloaded(path);
    QCOMPARE(reloaded.general()->notchGuard(), int(Settings::NotchGuardForced));
    {
        QSettings file(path, QSettings::IniFormat);
        file.setValue(QStringLiteral("notchGuard"), 7);
    }
    Sections edited(path);
    QCOMPARE(edited.general()->notchGuard(), int(Settings::NotchGuardAutomatic));
}

void tst_settings::notchGuardOfAnEarlierRelease_data()
{
    QTest::addColumn<QVariant>("cutoutGuard");
    QTest::addColumn<QVariant>("notchGuard");
    QTest::addColumn<int>("expected");

    QTest::newRow("switched on") << QVariant(true) << QVariant() << int(Settings::NotchGuardForced);
    QTest::newRow("switched off") << QVariant(false) << QVariant()
                                  << int(Settings::NotchGuardDisabled);
    QTest::newRow("never switched")
        << QVariant() << QVariant() << int(Settings::NotchGuardAutomatic);
    QTest::newRow("both") << QVariant(false) << QVariant(int(Settings::NotchGuardAutomatic))
                          << int(Settings::NotchGuardAutomatic);
}

void tst_settings::notchGuardOfAnEarlierRelease()
{
    QFETCH(QVariant, cutoutGuard);
    QFETCH(QVariant, notchGuard);
    QFETCH(int, expected);

    QTemporaryDir dir;
    const QString path = dir.path() + QStringLiteral("/salama.conf");
    {
        QSettings old(path, QSettings::IniFormat);
        if (cutoutGuard.isValid()) {
            old.setValue(QStringLiteral("cutoutGuard"), cutoutGuard);
        }
        if (notchGuard.isValid()) {
            old.setValue(QStringLiteral("notchGuard"), notchGuard);
        }
    }
    {
        Sections settings(path);
        QCOMPARE(settings.general()->notchGuard(), expected);
    }
    QSettings file(path, QSettings::IniFormat);
    QVERIFY(!file.contains(QStringLiteral("cutoutGuard")));
    Sections reloaded(path);
    QCOMPARE(reloaded.general()->notchGuard(), expected);
}

void tst_settings::fixedToolbar()
{
    QTemporaryDir dir;
    const QString path = dir.path() + QStringLiteral("/salama.conf");
    {
        Sections settings(path);
        QSignalSpy spy(settings.general(), &Settings::fixedToolbarChanged);
        settings.general()->setFixedToolbar(true);
        settings.general()->setFixedToolbar(true);
        QCOMPARE(spy.count(), 1);
    }
    Sections reloaded(path);
    QVERIFY(reloaded.general()->fixedToolbar());
}

void tst_settings::linkPreview()
{
    QTemporaryDir dir;
    const QString path = dir.path() + QStringLiteral("/salama.conf");
    {
        Sections settings(path);
        QSignalSpy spy(settings.general(), &Settings::linkPreviewChanged);
        settings.general()->setLinkPreview(true);
        QCOMPARE(spy.count(), 0);
        settings.general()->setLinkPreview(false);
        settings.general()->setLinkPreview(false);
        QCOMPARE(spy.count(), 1);
    }
    {
        Sections reloaded(path);
        QVERIFY(!reloaded.general()->linkPreview());
        reloaded.general()->setLinkPreview(true);
    }
    Sections again(path);
    QVERIFY(again.general()->linkPreview());
}

void tst_settings::contentSwitches()
{
    QTemporaryDir dir;
    const QString path = dir.path() + QStringLiteral("/salama.conf");
    {
        Sections settings(path);
        QSignalSpy gpcSpy(settings.privacy(), &PrivacySettings::globalPrivacyControlChanged);
        QSignalSpy scriptSpy(settings.privacy(), &PrivacySettings::javascriptChanged);
        settings.privacy()->setGlobalPrivacyControl(false);
        settings.privacy()->setGlobalPrivacyControl(false);
        settings.privacy()->setJavascript(false);
        settings.privacy()->setJavascript(false);
        QCOMPARE(gpcSpy.count(), 1);
        QCOMPARE(scriptSpy.count(), 1);
    }
    Sections reloaded(path);
    QVERIFY(!reloaded.privacy()->globalPrivacyControl());
    QVERIFY(!reloaded.privacy()->javascript());
}

void tst_settings::globalPrivacyControlTakesDoNotTracksPlace_data()
{
    QTest::addColumn<QVariant>("doNotTrack");
    QTest::addColumn<QVariant>("globalPrivacyControl");
    QTest::addColumn<bool>("expected");
    QTest::newRow("neither") << QVariant() << QVariant() << true;
    QTest::newRow("do not track on") << QVariant(true) << QVariant() << true;
    QTest::newRow("do not track off") << QVariant(false) << QVariant() << false;
    QTest::newRow("both, gpc wins") << QVariant(true) << QVariant(false) << false;
    QTest::newRow("gpc alone") << QVariant() << QVariant(true) << true;
}

void tst_settings::globalPrivacyControlTakesDoNotTracksPlace()
{
    QFETCH(QVariant, doNotTrack);
    QFETCH(QVariant, globalPrivacyControl);
    QFETCH(bool, expected);
    QTemporaryDir dir;
    const QString path = dir.path() + QStringLiteral("/salama.conf");
    {
        QSettings file(path, QSettings::IniFormat);
        if (doNotTrack.isValid()) {
            file.setValue(QStringLiteral("doNotTrack"), doNotTrack);
        }
        if (globalPrivacyControl.isValid()) {
            file.setValue(QStringLiteral("globalPrivacyControl"), globalPrivacyControl);
        }
    }
    {
        Sections settings(path);
        QCOMPARE(settings.privacy()->globalPrivacyControl(), expected);
    }
    QSettings file(path, QSettings::IniFormat);
    QVERIFY(!file.contains(QStringLiteral("doNotTrack")));
    Sections reloaded(path);
    QCOMPARE(reloaded.privacy()->globalPrivacyControl(), expected);
}

void tst_settings::httpsOnly()
{
    QTemporaryDir dir;
    const QString path = dir.path() + QStringLiteral("/salama.conf");
    {
        Sections settings(path);
        QSignalSpy spy(settings.privacy(), &PrivacySettings::httpsOnlyChanged);
        settings.privacy()->setHttpsOnly(false);
        settings.privacy()->setHttpsOnly(false);
        QCOMPARE(spy.count(), 1);
    }
    Sections reloaded(path);
    QVERIFY(!reloaded.privacy()->httpsOnly());
}

void tst_settings::dohProtection()
{
    QTemporaryDir dir;
    const QString path = dir.path() + QStringLiteral("/salama.conf");
    {
        Sections settings(path);
        QSignalSpy spy(settings.doh(), &DohSettings::protectionChanged);
        settings.doh()->setProtection(DohSettings::ProtectionMax);
        settings.doh()->setProtection(DohSettings::ProtectionMax);
        settings.doh()->setProtection(3);
        settings.doh()->setProtection(-1);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(settings.doh()->protection(), int(DohSettings::ProtectionMax));
    }
    {
        Sections reloaded(path);
        QCOMPARE(reloaded.doh()->protection(), int(DohSettings::ProtectionMax));
        reloaded.doh()->setProtection(DohSettings::ProtectionOff);
    }
    {
        Sections reloaded(path);
        QCOMPARE(reloaded.doh()->protection(), int(DohSettings::ProtectionOff));
    }
    {
        QSettings file(path, QSettings::IniFormat);
        file.setValue(QStringLiteral("dohProtection"), 7);
    }
    Sections edited(path);
    QCOMPARE(edited.doh()->protection(), int(DohSettings::ProtectionIncreased));

    const QString fresh = dir.path() + QStringLiteral("/fresh.conf");
    {
        Sections settings(fresh);
        QSignalSpy spy(settings.doh(), &DohSettings::protectionChanged);
        settings.doh()->setProtection(DohSettings::ProtectionOff);
        QCOMPARE(spy.count(), 1);
    }
    Sections reloaded(fresh);
    QCOMPARE(reloaded.doh()->protection(), int(DohSettings::ProtectionOff));
}

void tst_settings::dohProvider()
{
    QTemporaryDir dir;
    const QString path = dir.path() + QStringLiteral("/salama.conf");
    const QString nextDns = QStringLiteral("https://firefox.dns.nextdns.io/");
    const QString cloudflare = QStringLiteral("https://mozilla.cloudflare-dns.com/dns-query");
    const QString own = QStringLiteral("https://dns.example.org/dns-query");
    {
        Sections settings(path);
        const QVariantList providers = settings.doh()->providers();
        QCOMPARE(providers.count(), 3);
        QCOMPARE(providers.at(0).toMap().value(QStringLiteral("name")).toString(),
                 QStringLiteral("Quad9"));
        QCOMPARE(providers.at(0).toMap().value(QStringLiteral("url")).toString(),
                 QStringLiteral("https://dns.quad9.net/dns-query"));
        QCOMPARE(DohSettings::defaultProvider(),
                 providers.at(0).toMap().value(QStringLiteral("url")).toString());
        QCOMPARE(settings.doh()->provider(), DohSettings::defaultProvider());
        QCOMPARE(providers.at(1).toMap().value(QStringLiteral("name")).toString(),
                 QStringLiteral("Cloudflare"));
        QCOMPARE(providers.at(1).toMap().value(QStringLiteral("url")).toString(), cloudflare);
        QCOMPARE(providers.at(2).toMap().value(QStringLiteral("name")).toString(),
                 QStringLiteral("NextDNS"));
        QCOMPARE(providers.at(2).toMap().value(QStringLiteral("url")).toString(), nextDns);
        QVERIFY(!settings.doh()->customProvider());

        QSignalSpy spy(settings.doh(), &DohSettings::providerChanged);
        settings.doh()->setProvider(nextDns);
        settings.doh()->setProvider(nextDns);
        QCOMPARE(spy.count(), 1);
        QVERIFY(!settings.doh()->customProvider());
        settings.doh()->setProvider(QStringLiteral("http://dns.example.org/"));
        settings.doh()->setProvider(QStringLiteral("not an address"));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(settings.doh()->provider(), nextDns);
        settings.doh()->setProvider(QStringLiteral("  ") + own + QStringLiteral(" "));
        QCOMPARE(spy.count(), 2);
        QCOMPARE(settings.doh()->provider(), own);
        QVERIFY(settings.doh()->customProvider());
    }
    {
        Sections reloaded(path);
        QCOMPARE(reloaded.doh()->provider(), own);
    }
    {
        QSettings file(path, QSettings::IniFormat);
        file.setValue(QStringLiteral("dohProvider"), QStringLiteral("ftp://nope"));
    }
    Sections edited(path);
    QCOMPARE(edited.doh()->provider(), DohSettings::defaultProvider());
    QVERIFY(!edited.doh()->customProvider());
    edited.doh()->setProvider(cloudflare);
    Sections chosen(path);
    QCOMPARE(chosen.doh()->provider(), cloudflare);
    QVERIFY(!chosen.doh()->customProvider());
}

void tst_settings::dohProviderProblem_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<int>("problem");
    QTest::newRow("valid") << QStringLiteral("https://dns.example.org/dns-query")
                           << int(DohSettings::ProviderValid);
    QTest::newRow("bare host") << QStringLiteral("https://dns.example.org")
                               << int(DohSettings::ProviderValid);
    QTest::newRow("http") << QStringLiteral("http://dns.example.org/")
                          << int(DohSettings::ProviderNotHttps);
    QTest::newRow("no scheme") << QStringLiteral("dns.example.org")
                               << int(DohSettings::ProviderNotHttps);
    QTest::newRow("one slash") << QStringLiteral("https:/dns.example.org")
                               << int(DohSettings::ProviderNotHttps);
    QTest::newRow("upper case scheme")
        << QStringLiteral("HTTPS://dns.example.org") << int(DohSettings::ProviderNotHttps);
    QTest::newRow("empty") << QString() << int(DohSettings::ProviderNotHttps);
    QTest::newRow("no host") << QStringLiteral("https://") << int(DohSettings::ProviderInvalid);
    QTest::newRow("no host, a path")
        << QStringLiteral("https:///dns-query") << int(DohSettings::ProviderInvalid);
    QTest::newRow("space in host")
        << QStringLiteral("https://dns example.org/") << int(DohSettings::ProviderInvalid);
}

void tst_settings::dohProviderProblem()
{
    QFETCH(QString, url);
    QFETCH(int, problem);
    QCOMPARE(DohSettings::providerProblem(url), problem);
}

void tst_settings::dohDomainOf_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("domain");
    QTest::newRow("domain") << QStringLiteral("example.com") << QStringLiteral("example.com");
    QTest::newRow("upper case") << QStringLiteral("Example.COM") << QStringLiteral("example.com");
    QTest::newRow("scheme and path") << QStringLiteral("https://intranet.example.com/a?b")
                                     << QStringLiteral("intranet.example.com");
    QTest::newRow("other scheme") << QStringLiteral("http://router.local:8080")
                                  << QStringLiteral("router.local");
    QTest::newRow("spaces around")
        << QStringLiteral("  example.com ") << QStringLiteral("example.com");
    QTest::newRow("space inside") << QStringLiteral("exam ple.com") << QString();
    QTest::newRow("empty") << QString() << QString();
    QTest::newRow("scheme alone") << QStringLiteral("https://") << QString();
    QTest::newRow("path alone") << QStringLiteral("/path") << QString();
}

void tst_settings::dohDomainOf()
{
    QFETCH(QString, text);
    QFETCH(QString, domain);
    QCOMPARE(DohSettings::domainOf(text), domain);
}

void tst_settings::dohExceptions()
{
    QTemporaryDir dir;
    const QString path = dir.path() + QStringLiteral("/salama.conf");
    {
        Sections settings(path);
        QSignalSpy spy(settings.doh(), &DohSettings::exceptionsChanged);
        QVERIFY(settings.doh()->addException(QStringLiteral("https://Intranet.example.com/")));
        QVERIFY(settings.doh()->addException(QStringLiteral("router.local")));
        QVERIFY(!settings.doh()->addException(QStringLiteral("intranet.example.com")));
        QVERIFY(!settings.doh()->addException(QStringLiteral("not a domain")));
        QCOMPARE(spy.count(), 2);
        QCOMPARE(settings.doh()->exceptions(), (QStringList{QStringLiteral("intranet.example.com"),
                                                            QStringLiteral("router.local")}));
        settings.doh()->removeException(QStringLiteral("elsewhere.example"));
        QCOMPARE(spy.count(), 2);
    }
    {
        Sections reloaded(path);
        QCOMPARE(reloaded.doh()->exceptions().count(), 2);
        QSignalSpy spy(reloaded.doh(), &DohSettings::exceptionsChanged);
        reloaded.doh()->removeException(QStringLiteral("intranet.example.com"));
        QCOMPARE(reloaded.doh()->exceptions(), QStringList{QStringLiteral("router.local")});
        reloaded.doh()->addException(QStringLiteral("a.example"));
        reloaded.doh()->removeAllExceptions();
        reloaded.doh()->removeAllExceptions();
        QCOMPARE(spy.count(), 3);
        QVERIFY(reloaded.doh()->exceptions().isEmpty());
    }
    Sections again(path);
    QVERIFY(again.doh()->exceptions().isEmpty());
}

QTEST_GUILESS_MAIN(tst_settings)
#include "tst_settings.moc"
