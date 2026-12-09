// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include "ModelRoles.h"

#include <QAbstractListModel>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVector>

namespace Salama {
QStringList permissionTypesOf(int kind);
int permissionKindOf(const QString &type);

class SitePermissions : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int exceptionSiteCount READ exceptionSiteCount NOTIFY changed)
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(QString topic READ topic CONSTANT)

public:
    enum Kind // NOSONAR(cpp:S3642)
    {
        Notifications = 0,
        Popups,
        Cookies,
        Location,
        Camera,
        Microphone,
        TrackingProtection
    };
    Q_ENUM(Kind)

    enum Decision // NOSONAR(cpp:S3642)
    {
        Default = 0,
        Allow = 1,
        Block = 2,
        Ask = 3
    };
    Q_ENUM(Decision)

    enum class Role
    {
        Kind = Qt::UserRole + 1,
        Origin,
        Host,
        Allowed,
        Decision
    };

    explicit SitePermissions(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int exceptionSiteCount() const;
    int revision() const;
    QString topic() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void observe(const QString &topic, const QVariant &data);

    Q_INVOKABLE int decision(int kind, const QString &origin) const;
    Q_INVOKABLE int count(int kind) const;
    Q_INVOKABLE int originCount(const QString &origin) const;

    Q_INVOKABLE void set(int kind, const QString &origin, int decision);
    Q_INVOKABLE void remove(int kind, const QString &origin);
    Q_INVOKABLE void removeAll(int kind);
    Q_INVOKABLE void removeAllForOrigin(const QString &origin);

    Q_INVOKABLE static bool canAsk(int kind);
    Q_INVOKABLE static QString originOf(const QString &url);

    void adopt(int kind, const QString &origin, int decision);

signals:
    void changed();
    void decided(int kind, const QString &origin, int decision);
    void engineRequest(const QString &topic, const QVariant &payload);

private:
    struct Exception
    {
        int kind = 0;
        QString origin;
        int decision = Block;
    };

    int rowOf(int kind, const QString &origin) const;
    bool put(int kind, const QString &origin, int decision);
    bool take(int kind, const QString &origin);
    void send(const QString &message, int kind, const QString &origin, int capability);
    void touch();

    QVector<Exception> m_exceptions;
    int m_revision = 0;
};

}
