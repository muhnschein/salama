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
class ShareReceiver : public QObject
{
    Q_OBJECT

public:
    static const char *const ServiceName;
    static const char *const OpenPath;
    static const char *const OpenInterface;

    explicit ShareReceiver(QObject *parent = nullptr);

    bool registerService();
    bool registerService(QDBusConnection bus);

    Q_INVOKABLE void setReady();

    void receive(const QVariantMap &arguments);
    void open(const QStringList &urls);

    QObject *openTarget();

    static QString sharedUrl(const QVariantMap &arguments);
    static QString linkUrl(const QString &text);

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

}
