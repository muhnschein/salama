// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

namespace Salama {

// Links from other apps, two ways in on one D-Bus name:
// - share sheet: Sailfish.Share ShareProvider can't parse link shares (url in status), so
//   answered here, as harbour-nextmarks src/sharereceiver.cpp does.
// - link chooser: lipstick's "Choose an app" for http(s) calls X-Maemo-Method with urls (as),
//   libcontentaction src/dbus.cpp. Icon launch takes same call, no urls.
// Names must match harbour-salama.desktop (tst_sharereceiver checks).
class ShareReceiver : public QObject
{
    Q_OBJECT

public:
    static const char *const ServiceName;
    static const char *const OpenPath;
    static const char *const OpenInterface;

    explicit ShareReceiver(QObject *parent = nullptr);

    // False if no session bus (host tests) or name taken.
    bool registerService();
    bool registerService(QDBusConnection bus);

    Q_INVOKABLE void setReady();

    void receive(const QVariantMap &arguments);
    // Chooser or icon launch. No urls: app wanted in front.
    void open(const QStringList &urls);

    // Object carrying open adaptor, made on first call.
    QObject *openTarget();

    // Empty unless http(s) with host.
    static QString sharedUrl(const QVariantMap &arguments);
    static QString linkUrl(const QString &text);

    // Qt D-Bus leaves nested a{sv} as QDBusArgument; unwraps one level.
    static QVariant unwrap(const QVariant &value);

signals:
    void linkShared(const QString &url);
    void raiseRequested();

private:
    void deliver(const QString &url);

    bool m_ready = false;
    QStringList m_pending;
    QObject *m_openTarget = nullptr;
};

} // namespace Salama
