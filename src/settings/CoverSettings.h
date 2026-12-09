// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include "SettingsSection.h"

#include <QString>
#include <QStringList>

namespace Salama {
class CoverSettings : public SettingsSection
{
    Q_OBJECT
    Q_PROPERTY(int quickAction READ quickAction WRITE setQuickAction NOTIFY quickActionChanged)
    Q_PROPERTY(int quickActionBookmark READ quickActionBookmark NOTIFY quickActionBookmarkChanged)
    Q_PROPERTY(QString quickActionBookmarkUrl READ quickActionBookmarkUrl NOTIFY
                   quickActionBookmarkChanged)
    Q_PROPERTY(QString quickActionBookmarkTitle READ quickActionBookmarkTitle NOTIFY
                   quickActionBookmarkChanged)
    Q_PROPERTY(QString quickActionIcon READ quickActionIcon WRITE setQuickActionIcon NOTIFY
                   quickActionIconChanged)
    Q_PROPERTY(QStringList quickActionIcons READ quickActionIcons CONSTANT)

public:
    enum QuickAction // NOSONAR(cpp:S3642)
    {
        QuickActionNone = 0,
        QuickActionSearch = 1,
        QuickActionBookmarks = 2,
        QuickActionBookmark = 3,
        QuickActionDownloads = 4,
        QuickActionHistory = 5
    };
    Q_ENUM(QuickAction)

    explicit CoverSettings(QSettings &file, QObject *parent = nullptr);

    int quickAction() const;
    void setQuickAction(int action);
    int quickActionBookmark() const;
    QString quickActionBookmarkUrl() const;
    QString quickActionBookmarkTitle() const;
    Q_INVOKABLE void setQuickActionBookmark(int id, const QString &url, const QString &title);
    QString quickActionIcon() const;
    void setQuickActionIcon(const QString &name);
    QStringList quickActionIcons() const;
    static QString iconPath(const QString &name, qreal iconSize, bool onDark);
    Q_INVOKABLE static QString iconSource(const QString &name, qreal iconSize, bool onDark,
                                          const QString &base);

signals:
    void quickActionChanged();
    void quickActionBookmarkChanged();
    void quickActionIconChanged();
};

}
