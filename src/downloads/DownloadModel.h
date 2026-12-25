// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include "ModelRoles.h"

#include <QAbstractListModel>
#include <QHash>
#include <QList>
#include <QSqlDatabase>
#include <QString>
#include <QVariant>
#include <QVector>

namespace Salama {

class Storage;

class DownloadModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QString topic READ topic CONSTANT)
    Q_PROPERTY(QString directory READ directory CONSTANT)
    Q_PROPERTY(int runningCount READ runningCount NOTIFY runningChanged)
    Q_PROPERTY(bool refusing READ refusing WRITE setRefusing NOTIFY refusingChanged)
    Q_PROPERTY(int runningProgress READ runningProgress NOTIFY runningChanged)
    Q_PROPERTY(bool runningProgressKnown READ runningProgressKnown NOTIFY runningChanged)

public:
    enum Status // NOSONAR(cpp:S3642)
    {
        Running,
        Done,
        Failed,
        Canceled
    };
    Q_ENUM(Status)

    enum class Role
    {
        DownloadId = Qt::UserRole + 1,
        Name,
        Url,
        Path,
        MimeType,
        Size,
        Progress,
        ProgressKnown,
        Status,
        Started,
        Resumable,
        Repeatable,
        Site,
        FileExists,
        DateGroup
    };

    static const int Limit = 50;

    struct Download
    {
        int id = 0;
        int engineId = 0;
        QString name;
        QString url;
        QString path;
        QString mimeType;
        qint64 size = 0;
        int progress = 0;
        Status status = Running;
        qint64 started = 0;
        bool answerUnchecked = false;

        bool progressKnown() const;
        bool resumable() const;
        bool repeatable() const;
        QString site() const;
    };

    DownloadModel(const Storage &storage, QString directory, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const;
    QString topic() const;
    QString directory() const;
    int runningCount() const;
    int runningProgress() const;
    bool runningProgressKnown() const;
    const QList<Download> &downloads() const;
    bool refusing() const;
    void setRefusing(bool refusing);

    Q_INVOKABLE void observe(const QString &topic, const QVariant &data);

    Q_INVOKABLE void remove(int row);
    Q_INVOKABLE void clear();
    Q_INVOKABLE void clearFinished();

    Q_INVOKABLE void pause(int row);
    Q_INVOKABLE void resume(int row);

    Q_INVOKABLE QString save(const QString &url, const QString &contentType);

    Q_INVOKABLE bool deleteFile(int row);

    Q_INVOKABLE void refreshFiles();

    Q_INVOKABLE void clearSince(double since);
    Q_INVOKABLE int countSince(double since) const;

    Q_INVOKABLE QString fileUrl(int row) const;
    Q_INVOKABLE int rowOf(int downloadId) const;
    Q_INVOKABLE static QString formatSize(double bytes);

signals:
    void countChanged();
    void runningChanged();
    void engineRequest(const QString &topic, const QVariantMap &data);
    void refusingChanged();
    void refused();
    void started(int downloadId, const QString &name);
    void finished(int downloadId, const QString &name);
    void failed(int downloadId, const QString &name);

private:
    void start(int engineId, const QVariantMap &message);
    bool refuseNew(int engineId, const QString &msg, const QString &path);
    bool removeFile(const QString &path) const;
    void setProgress(int row, const QVariant &percent);
    void finish(int row, const QString &path);
    void setStatus(int row, Status status);
    void changed(int row, QVector<int> roles);
    void recount();
    void request(const QVariantMap &data);
    void fetch(const QString &url, const QString &path, const QString &mimeType);
    QString freePath(const QString &name) const;
    bool pathTaken(int row) const;
    void refuse(int row);
    void discardUnfinished(const Download &download);
    void removeLeftovers(const Download &download) const;
    void removeRow(int row);
    void dropOldest();

    void load();
    void insert(const Download &download) const;
    void store(const Download &download) const;
    void erase(int id) const;

    QSqlDatabase m_db;
    QString m_directory;
    QList<Download> m_downloads;
    int m_nextId = 1;
    int m_runningCount = 0;
    int m_runningProgress = 0;
    bool m_runningProgressKnown = false;
    QHash<QString, QString> m_requested;
    QHash<int, Download> m_stopping;
    QHash<int, QString> m_refused;
    bool m_refusing = false;
};

}
