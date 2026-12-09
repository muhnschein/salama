// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QVariant>
#include <QVariantList>

namespace Salama {

class Storage;

class TabHistory : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString scriptUrl READ scriptUrl CONSTANT)
    Q_PROPERTY(QString askMessage READ askMessage CONSTANT)
    Q_PROPERTY(QString resultMessage READ resultMessage CONSTANT)
    Q_PROPERTY(QString goMessage READ goMessage CONSTANT)

public:
    static constexpr int Limit = 10;

    explicit TabHistory(const Storage &storage, QObject *parent = nullptr);

    QString scriptUrl() const;
    QString script() const;
    QString askMessage() const;
    QString resultMessage() const;
    QString goMessage() const;

    Q_INVOKABLE QVariantList entries(const QVariant &data) const;

private:
    QString faviconOf(const QString &url) const;

    QSqlDatabase m_db;
};

}
