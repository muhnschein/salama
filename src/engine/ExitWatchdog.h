// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QObject>
#include <QTimer>

class QGuiApplication;

namespace Salama {
class ExitWatchdog : public QObject
{
    Q_OBJECT

public:
    static constexpr int PluginShutdownLimit = 2000 + 5000;
    static constexpr int DefaultTimeout = PluginShutdownLimit + 1000;

    explicit ExitWatchdog(const QGuiApplication *app, int timeout = DefaultTimeout,
                          QObject *parent = nullptr);

signals:
    void expired();

private:
    QTimer m_timer;
};

}
