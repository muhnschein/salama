// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QObject>
#include <QQmlNetworkAccessManagerFactory>
#include <QString>

namespace Salama {
class IconCache : public QObject, public QQmlNetworkAccessManagerFactory
{
    Q_OBJECT

public:
    static const int DaysKept = 30;

    explicit IconCache(QString directory, QObject *parent = nullptr);

    QNetworkAccessManager *create(QObject *parent) override;

    void clear() const;
    Q_INVOKABLE void clearSince(double since) const;

private:
    QString m_directory;
};

}
