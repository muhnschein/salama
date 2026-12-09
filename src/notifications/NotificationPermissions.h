// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include "ModelRoles.h"

#include <QAbstractListModel>
#include <QString>
#include <QVariant>
#include <QVariantMap>
#include <QVector>

namespace Salama {
class NotificationPermissions : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(int allowedCount READ allowedCount NOTIFY sitesChanged)
    Q_PROPERTY(int blockedCount READ blockedCount NOTIFY sitesChanged)
    Q_PROPERTY(QString topic READ topic CONSTANT)

public:
    enum class Role
    {
        Origin = Qt::UserRole + 1,
        Host,
        Allowed
    };

    explicit NotificationPermissions(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString topic() const;
    int allowedCount() const;
    int blockedCount() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void observe(const QString &topic, const QVariant &data);

    Q_INVOKABLE void setAllowed(const QString &origin, bool allowed);
    Q_INVOKABLE void remove(const QString &origin);

    Q_INVOKABLE bool isAllowed(const QString &url) const;
    bool isBlocked(const QString &origin) const;

    Q_INVOKABLE static QVariantMap defaultPreference(bool blockRequests);

    void adopt(const QString &origin, int capability);

    void undoAutomaticDenial(const QString &origin);

    static QString originOf(const QString &url);
    static QString hostOf(const QString &origin);

signals:
    void countChanged();
    void sitesChanged();
    void decided(const QString &origin, int capability);
    void engineRequest(const QString &topic, const QVariant &payload);

private:
    struct Site
    {
        QString origin;
        bool allowed = false;
    };

    int rowOf(const QString &origin) const;
    int positionOf(const QString &origin, bool allowed) const;
    void put(const QString &origin, bool allowed);
    void take(int row);
    void send(const QString &message, const QString &origin, int capability);

    QVector<Site> m_sites;
};

}
