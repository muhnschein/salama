// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "IconCache.h"

#include <QDateTime>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QNetworkAccessManager>
#include <QNetworkCacheMetaData>
#include <QNetworkDiskCache>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QThread>
#include <QUrl>
#include <utility>

namespace Salama {

namespace {

class LongLivedDiskCache : public QNetworkDiskCache
{
public:
    using QNetworkDiskCache::QNetworkDiskCache;

    QIODevice *prepare(const QNetworkCacheMetaData &metaData) override
    {
        QNetworkCacheMetaData kept = metaData;
        QNetworkCacheMetaData::RawHeaderList headers;
        for (const QNetworkCacheMetaData::RawHeader &header : metaData.rawHeaders()) {
            if (header.first.toLower() != "cache-control") {
                headers.append(header);
            }
        }
        kept.setRawHeaders(headers);
        kept.setExpirationDate(QDateTime::currentDateTimeUtc().addDays(IconCache::DaysKept));
        return QNetworkDiskCache::prepare(kept);
    }

    void keepMissing(const QUrl &url)
    {
        QNetworkCacheMetaData nothing;
        nothing.setUrl(url);
        nothing.setSaveToDisk(true);
        QIODevice *entry = prepare(nothing);
        if (entry != nullptr) {
            entry->write("none");
            insert(entry);
        }
    }
};

}

IconCache::IconCache(QString directory, QObject *parent)
    : QObject(parent)
    , m_directory(std::move(directory))
{
}

QNetworkAccessManager *IconCache::create(QObject *parent)
{
    auto *manager = new QNetworkAccessManager(parent);
    const bool loadsImages = QThread::currentThread() != thread();
    if (loadsImages) {
        auto *cache = new LongLivedDiskCache(manager);
        cache->setCacheDirectory(m_directory);
        manager->setCache(cache);
        connect(manager, &QNetworkAccessManager::finished, cache,
                [cache](const QNetworkReply *reply) {
                    const int status =
                        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                    if (status == 404 || status == 410) {
                        cache->keepMissing(reply->url());
                    }
                });
    }
    return manager;
}

void IconCache::clear() const
{
    clearSince(0);
}

void IconCache::clearSince(double since) const
{
    QDirIterator files(m_directory, QDir::Files, QDirIterator::Subdirectories);
    while (files.hasNext()) {
        const QString path = files.next();
        if (files.fileInfo().lastModified().toMSecsSinceEpoch() >= qint64(since)) {
            QFile::remove(path);
        }
    }
}

}
