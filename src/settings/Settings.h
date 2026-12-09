// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include "SettingsSection.h"

namespace Salama {

class Settings : public SettingsSection
{
    Q_OBJECT
    Q_PROPERTY(int notchGuard READ notchGuard WRITE setNotchGuard NOTIFY notchGuardChanged)
    Q_PROPERTY(bool cutoutGuard READ cutoutGuard NOTIFY notchGuardChanged)
    Q_PROPERTY(bool fixedToolbar READ fixedToolbar WRITE setFixedToolbar NOTIFY fixedToolbarChanged)
    Q_PROPERTY(
        int websiteColors READ websiteColors WRITE setWebsiteColors NOTIFY websiteColorsChanged)
    Q_PROPERTY(
        bool tutorialShown READ tutorialShown WRITE setTutorialShown NOTIFY tutorialShownChanged)
    Q_PROPERTY(bool linkPreview READ linkPreview WRITE setLinkPreview NOTIFY linkPreviewChanged)

public:
    enum WebsiteColors // NOSONAR(cpp:S3642)
    {
        WebsiteColorsAutomatic = 0,
        WebsiteColorsLight = 1,
        WebsiteColorsDark = 2
    };
    Q_ENUM(WebsiteColors)

    enum NotchGuard // NOSONAR(cpp:S3642)
    {
        NotchGuardAutomatic = 0,
        NotchGuardForced = 1,
        NotchGuardDisabled = 2
    };
    Q_ENUM(NotchGuard)

    explicit Settings(QSettings &file, QObject *parent = nullptr);

    int notchGuard() const;
    void setNotchGuard(int guard);
    bool cutoutGuard() const;

    bool fixedToolbar() const;
    void setFixedToolbar(bool fixed);

    int websiteColors() const;
    void setWebsiteColors(int colors);

    bool tutorialShown() const;
    void setTutorialShown(bool shown);

    bool linkPreview() const;
    void setLinkPreview(bool shown);

    Q_INVOKABLE static qreal pageZoom(qreal pixelRatio);

signals:
    void notchGuardChanged();
    void fixedToolbarChanged();
    void websiteColorsChanged();
    void tutorialShownChanged();
    void linkPreviewChanged();
};

}
