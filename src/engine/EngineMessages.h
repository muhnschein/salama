// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

namespace Salama {
class EngineMessages : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString clearPrivateDataTopic READ clearPrivateDataTopic CONSTANT)
    Q_PROPERTY(QString cookiesAndSiteDataPayload READ cookiesAndSiteDataPayload CONSTANT)
    Q_PROPERTY(QString cachePayload READ cachePayload CONSTANT)
    Q_PROPERTY(QString memoryPressureTopic READ memoryPressureTopic CONSTANT)
    Q_PROPERTY(QString heapMinimizePayload READ heapMinimizePayload CONSTANT)
    Q_PROPERTY(QString faviconScript READ faviconScript CONSTANT)
    Q_PROPERTY(QString themeColorScript READ themeColorScript CONSTANT)
    Q_PROPERTY(QString viewportScript READ viewportScript CONSTANT)
    Q_PROPERTY(QString pageScriptUrl READ pageScriptUrl CONSTANT)
    Q_PROPERTY(QString pageScriptMessage READ pageScriptMessage CONSTANT)
    Q_PROPERTY(QString pageScriptResultMessage READ pageScriptResultMessage CONSTANT)
    Q_PROPERTY(QString newTabScriptUrl READ newTabScriptUrl CONSTANT)
    Q_PROPERTY(QString newTabMessage READ newTabMessage CONSTANT)
    Q_PROPERTY(QString fullscreenMessage READ fullscreenMessage CONSTANT)
    Q_PROPERTY(QString exitFullscreenMessage READ exitFullscreenMessage CONSTANT)
    Q_PROPERTY(QString findMessage READ findMessage CONSTANT)
    Q_PROPERTY(QString findResultMessage READ findResultMessage CONSTANT)
    Q_PROPERTY(QString searchOfferedMessage READ searchOfferedMessage CONSTANT)
    Q_PROPERTY(QString contextMenuMessage READ contextMenuMessage CONSTANT)
    Q_PROPERTY(QString refreshScriptUrl READ refreshScriptUrl CONSTANT)
    Q_PROPERTY(QString refreshMessage READ refreshMessage CONSTANT)

public:
    explicit EngineMessages(QObject *parent = nullptr);

    QString clearPrivateDataTopic() const;
    QString cookiesAndSiteDataPayload() const;
    QString cachePayload() const;

    QString memoryPressureTopic() const;
    QString heapMinimizePayload() const;

    QString faviconScript() const;

    Q_INVOKABLE QString resolveFavicon(const QString &pageUrl, const QString &href) const;
    Q_INVOKABLE QString defaultFavicon(const QString &pageUrl) const;

    QString themeColorScript() const;

    Q_INVOKABLE static QString themeColor(const QString &value);

    QString viewportScript() const;

    Q_INVOKABLE static bool coversCutout(const QString &viewport);

    QString pageScript() const;
    QString pageScriptUrl() const;
    QString pageScriptMessage() const;
    QString pageScriptResultMessage() const;

    QString newTabScript() const;
    QString newTabScriptUrl() const;
    QString newTabMessage() const;

    QString fullscreenMessage() const;
    QString exitFullscreenMessage() const;

    QString findMessage() const;
    QString findResultMessage() const;

    QString searchOfferedMessage() const;

    Q_INVOKABLE static QVariantMap searchOffered(const QVariant &data);

    QString contextMenuMessage() const;

    QString refreshScriptUrl() const;
    QString refreshMessage() const;

    Q_INVOKABLE static QVariantMap linkTarget(const QVariant &data);

    Q_INVOKABLE QVariantMap findRequest(const QString &text, bool again, bool backwards) const;

    Q_INVOKABLE static bool findFound(const QVariant &data);

    Q_INVOKABLE static QVariantList trackingProtectionPreferences(int level, int cookies);

    Q_INVOKABLE static QVariantList sitePermissionPreferences(bool popupsAllowed,
                                                              bool locationBlocked,
                                                              bool cameraBlocked,
                                                              bool microphoneBlocked);

    Q_INVOKABLE static QVariantList websiteColorPreferences(int colors, bool darkAmbience);

    Q_INVOKABLE static QVariantList contentPreferences(bool globalPrivacyControl, bool javascript);

    Q_INVOKABLE static QVariantList httpsOnlyPreferences(bool httpsOnly);

    Q_INVOKABLE static QVariantList dohPreferences(int protection, const QString &provider,
                                                   const QStringList &exceptions);
};

}
