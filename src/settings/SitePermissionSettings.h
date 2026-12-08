// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include "SettingsSection.h"

namespace Salama {
class SitePermissionSettings : public SettingsSection
{
    Q_OBJECT
    Q_PROPERTY(
        bool popupsAllowed READ popupsAllowed WRITE setPopupsAllowed NOTIFY popupsAllowedChanged)
    Q_PROPERTY(bool locationBlocked READ locationBlocked WRITE setLocationBlocked NOTIFY
                   locationBlockedChanged)
    Q_PROPERTY(
        bool cameraBlocked READ cameraBlocked WRITE setCameraBlocked NOTIFY cameraBlockedChanged)
    Q_PROPERTY(bool microphoneBlocked READ microphoneBlocked WRITE setMicrophoneBlocked NOTIFY
                   microphoneBlockedChanged)
    Q_PROPERTY(int cookies READ cookies WRITE setCookies NOTIFY cookiesChanged)

public:
    enum Cookies // NOSONAR(cpp:S3642)
    {
        CookiesAllowAll = 0,
        CookiesBlockCrossSite = 1,
        CookiesBlockAll = 2
    };
    Q_ENUM(Cookies)

    explicit SitePermissionSettings(QSettings &file, QObject *parent = nullptr);

    bool popupsAllowed() const;
    void setPopupsAllowed(bool on);

    bool locationBlocked() const;
    void setLocationBlocked(bool on);
    bool cameraBlocked() const;
    void setCameraBlocked(bool on);
    bool microphoneBlocked() const;
    void setMicrophoneBlocked(bool on);

    int cookies() const;
    void setCookies(int chosen);

signals:
    void popupsAllowedChanged();
    void locationBlockedChanged();
    void cameraBlockedChanged();
    void microphoneBlockedChanged();
    void cookiesChanged();
};

}
