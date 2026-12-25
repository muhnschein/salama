// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
// Copyright (c) 2013 - 2021 Jolla Ltd.: sailfish-browser
// apps/history/declarativehistorymodel.{h,cpp}, apps/storage/dbworker.cpp
#pragma once

#include "ModelRoles.h"
#include "search/SearchWords.h"

#include <QAbstractListModel>
#include <QDateTime>
#include <QHash>
#include <QList>
#include <QSqlDatabase>
#include <QString>

namespace Salama {

class Storage;

class HistoryModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int pageCount READ pageCount NOTIFY pageCountChanged)
    Q_PROPERTY(QString searchTerm READ searchTerm WRITE setSearchTerm NOTIFY searchTermChanged)

public:
    enum class Role
    {
        Url = Qt::UserRole + 1,
        Title,
        Date,
        VisitCount,
        Favicon,
        DateGroup,
        MarkedTitle,
        MarkedUrl
    };

    enum ClearRange // NOSONAR(cpp:S3642)
    {
        ClearLastHour,
        ClearLastTwoHours,
        ClearLastFourHours,
        ClearToday,
        ClearEverything
    };
    Q_ENUM(ClearRange)

    static const int MaxEntries = 2000;
    static const int FetchSize = 500;
    static const int MaxInputs = 500;

    struct Entry
    {
        int id = 0;
        QString url;
        QString title;
        QDateTime date;
        int visitCount = 0;
        QString favicon;
    };

    explicit HistoryModel(const Storage &storage, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    bool canFetchMore(const QModelIndex &parent) const override;
    void fetchMore(const QModelIndex &parent) override;

    int count() const;
    int pageCount() const;
    QString searchTerm() const;
    void setSearchTerm(const QString &term);

    QList<Entry> allEntries() const;

    Q_INVOKABLE void visit(const QString &url, const QString &title = QString());
    Q_INVOKABLE void updateTitle(const QString &url, const QString &title);
    Q_INVOKABLE void updateFavicon(const QString &url, const QString &favicon);
    Q_INVOKABLE void remove(int index);
    Q_INVOKABLE void removeUrl(const QString &url);
    Q_INVOKABLE void clear();
    Q_INVOKABLE void clearSince(double since);
    Q_INVOKABLE int countSince(double since) const;
    Q_INVOKABLE static double rangeStart(int range);
    static qint64 rangeStart(int range, const QDateTime &now);

    void recordInput(const QString &input, const QString &url) const;
    QHash<QString, double> inputRanks(const QString &typed, qint64 now) const;

signals:
    void countChanged();
    void pageCountChanged();
    void searchTermChanged();
    void entriesChanged();

private:
    static bool isRecordable(const QString &url);
    static QString inputKey(const QString &input);
    bool readAfter(const QList<Entry> &shown, QList<Entry> &found) const;
    void reload();
    void showOnTop(const Entry &entry);

    QSqlDatabase m_db;
    QList<Entry> m_entries;
    QString m_searchTerm;
    SearchWords m_words;
    qint64 m_lastVisit = 0;
    int m_pageCount = 0;
    bool m_moreToFetch = false;
};

}
