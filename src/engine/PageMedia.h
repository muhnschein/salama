// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QObject>
#include <QSet>
#include <QString>
#include <QTimer>
#include <QVariant>

namespace Salama {

class TabModel;

class PageMedia : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int queryDelay READ queryDelay CONSTANT)

public:
    enum class Command
    {
        Query,
        Pause,
        Play
    };

    static constexpr int DefaultQueryDelay = 200;

    explicit PageMedia(TabModel *tabs, QObject *parent = nullptr);
    PageMedia(TabModel *tabs, int queryDelay, QObject *parent = nullptr);

    int queryDelay() const;

    QString script(int tabId, Command command) const;
    Q_INVOKABLE QString script(int tabId, int command) const;

    void answer(int tabId, Command command, const QVariant &answer);
    Q_INVOKABLE void answer(int tabId, int command, const QVariant &answer);
    Q_INVOKABLE void showArtwork(int tabId, const QString &artwork, const QString &picture);
    Q_INVOKABLE void forget(int tabId);
    Q_INVOKABLE void songChanged(int tabId);

    Q_INVOKABLE void toggleMuted(int tabId);
    Q_INVOKABLE bool isHeard(int tabId) const;

    void setBackground(bool background);

    void refresh();

signals:
    void requested(int tab, int command);
    void artworkWanted(int tab, const QString &artwork);

private:
    void request(int tabId, Command command);

    TabModel *m_tabs;
    QTimer m_queryTimer;
    int m_frontTabId = 0;
    QSet<int> m_held;
    bool m_background = false;
};

}
