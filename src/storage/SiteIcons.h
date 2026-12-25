// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QObject>
#include <QString>
#include <QVariant>

namespace Salama {

class Storage;

class SiteIcons : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString scriptUrl READ scriptUrl CONSTANT)
    Q_PROPERTY(QString askMessage READ askMessage CONSTANT)
    Q_PROPERTY(QString fetchMessage READ fetchMessage CONSTANT)
    Q_PROPERTY(QString answerMessage READ answerMessage CONSTANT)
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)

public:
    static constexpr int IconSize = 128;
    static constexpr int DownloadLimit = 1024 * 1024;
    static constexpr int DaysFresh = 7;

    SiteIcons(const Storage &storage, QString directory, QObject *parent = nullptr);

    QString script() const;
    QString scriptUrl() const;
    QString askMessage() const;
    QString fetchMessage() const;
    QString answerMessage() const;
    int revision() const;

    Q_INVOKABLE QString source(const QString &address, int revision) const;
    Q_INVOKABLE void receive(const QVariant &data);
    Q_INVOKABLE bool wants(const QVariant &data) const;
    Q_INVOKABLE void dropUnused() const;

signals:
    void revisionChanged();

private:
    QString pathOf(const QString &address) const;
    void keep(const QString &address, const QByteArray &bytes);

    const Storage &m_storage;
    QString m_directory;
    int m_revision = 0;
};

}
