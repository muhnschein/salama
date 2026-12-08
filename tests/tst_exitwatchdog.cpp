// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "engine/ExitWatchdog.h"

#include <QGuiApplication>
#include <QSignalSpy>
#include <QtTest>

using Salama::ExitWatchdog;

namespace {
const int Timeout = 20;

void closeLastWindow()
{
    emit qGuiApp->lastWindowClosed();
}

}

class tst_exitwatchdog : public QObject
{
    Q_OBJECT

private slots:
    void waitsPastPluginShutdown();
    void idleWhileWindowOpen();
    void expiresAfterLastWindowClosed();
    void expiresOnce();
};

void tst_exitwatchdog::waitsPastPluginShutdown()
{
    QVERIFY(ExitWatchdog::DefaultTimeout > ExitWatchdog::PluginShutdownLimit);
}

void tst_exitwatchdog::idleWhileWindowOpen()
{
    ExitWatchdog watchdog(qGuiApp, Timeout);
    QSignalSpy expired(&watchdog, &ExitWatchdog::expired);
    QVERIFY(!expired.wait(Timeout * 5));
}

void tst_exitwatchdog::expiresAfterLastWindowClosed()
{
    ExitWatchdog watchdog(qGuiApp, Timeout);
    QSignalSpy expired(&watchdog, &ExitWatchdog::expired);
    closeLastWindow();
    QCOMPARE(expired.count(), 0);
    QVERIFY(expired.wait());
    QCOMPARE(expired.count(), 1);
}

void tst_exitwatchdog::expiresOnce()
{
    ExitWatchdog watchdog(qGuiApp, Timeout);
    QSignalSpy expired(&watchdog, &ExitWatchdog::expired);
    closeLastWindow();
    QVERIFY(expired.wait());
    QVERIFY(!expired.wait(Timeout * 5));
    QCOMPARE(expired.count(), 1);
}

QTEST_MAIN(tst_exitwatchdog)
#include "tst_exitwatchdog.moc"
