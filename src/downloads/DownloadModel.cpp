// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "DownloadModel.h"

#include "DateGroup.h"
#include "engine/EngineData.h"
#include "settings/SearchSettings.h"
#include "storage/Storage.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QMimeDatabase>
#include <QMimeType>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QUrl>
#include <QtDebug>
#include <algorithm>
#include <limits>
#include <utility>

namespace Salama {

namespace {

const QString Topic = QStringLiteral("embed:download");
const QString RequestTopic = QStringLiteral("embedui:download");

bool run(QSqlQuery &query)
{
    if (!query.exec()) {
        qWarning() << "DownloadModel:" << query.lastError().text() << query.lastQuery();
        return false;
    }
    return true;
}

int rowForEngineId(const QList<DownloadModel::Download> &downloads, int engineId)
{
    for (int row = 0; row < downloads.count(); ++row) {
        if (downloads.at(row).engineId == engineId) {
            return row;
        }
    }
    return -1;
}

bool isWebAddress(const QString &url)
{
    const QString scheme = QUrl(url, QUrl::TolerantMode).scheme().toLower();
    return scheme == QLatin1String("http") || scheme == QLatin1String("https");
}

bool isText(const QMimeType &type)
{
    return type.inherits(QStringLiteral("text/plain"));
}

bool isMediaOrArchive(const QMimeType &type)
{
    static const QStringList media{QStringLiteral("image/"), QStringLiteral("audio/"),
                                   QStringLiteral("video/")};
    static const QStringList documents{
        QStringLiteral("application/pdf"),   QStringLiteral("application/zip"),
        QStringLiteral("application/gzip"),  QStringLiteral("application/x-bzip"),
        QStringLiteral("application/x-xz"),  QStringLiteral("application/x-7z-compressed"),
        QStringLiteral("application/x-rpm"), QStringLiteral("application/x-ole-storage"),
    };
    const QString name = type.name();
    return !isText(type) &&
           (std::any_of(media.cbegin(), media.cend(),
                        [&name](const QString &group) { return name.startsWith(group); }) ||
            std::any_of(documents.cbegin(), documents.cend(),
                        [&type](const QString &document) { return type.inherits(document); }));
}

bool expectsMediaOrArchive(const DownloadModel::Download &download)
{
    const QMimeDatabase types;
    const QMimeType told = types.mimeTypeForName(download.mimeType);
    if (isText(told) || isMediaOrArchive(told)) {
        return !isText(told);
    }
    const QList<QMimeType> named = types.mimeTypesForFileName(download.name);
    return !named.isEmpty() && std::all_of(named.cbegin(), named.cend(), isMediaOrArchive);
}

QStringList partialFiles(const QFileInfo &target)
{
    const QString name = target.fileName();
    const int dot = name.indexOf(QLatin1Char('.'));
    const QString base = name.left(dot);
    const QString ending = dot < 0 ? QString() : name.mid(dot);
    const QRegularExpression partial(
        QStringLiteral("\\A%1\\.[A-Za-z0-9_-]{8}%2\\.part\\z")
            .arg(QRegularExpression::escape(base), QRegularExpression::escape(ending)));
    const QDir directory = target.dir();
    QStringList paths;
    for (const QString &entry : directory.entryList(QDir::Files).filter(partial)) {
        paths.append(directory.filePath(entry));
    }
    return paths;
}

bool holdsErrorPage(const DownloadModel::Download &download)
{
    return download.answerUnchecked && expectsMediaOrArchive(download) &&
           isText(QMimeDatabase().mimeTypeForFile(download.path, QMimeDatabase::MatchContent));
}

}

bool DownloadModel::Download::progressKnown() const
{
    return size > 0 || progress > 0;
}

bool DownloadModel::Download::resumable() const
{
    return engineId != 0 && (status == Failed || status == Canceled);
}

bool DownloadModel::Download::repeatable() const
{
    return resumable() || ((status == Failed || status == Canceled) && isWebAddress(url));
}

QString DownloadModel::Download::site() const
{
    const QLatin1String madeByPage("blob:");
    if (!url.startsWith(madeByPage, Qt::CaseInsensitive)) {
        return SearchSettings::displayAddress(url);
    }
    const QString page = url.mid(madeByPage.size());
    return isWebAddress(page) ? SearchSettings::displayAddress(page) : QString();
}

DownloadModel::DownloadModel(const Storage &storage, QString directory, QObject *parent)
    : QAbstractListModel(parent)
    , m_db(storage.database())
    , m_directory(std::move(directory))
{
    if (!QDir().mkpath(m_directory)) {
        qWarning() << "DownloadModel: cannot create download directory" << m_directory;
    }
    load();
    dropOldest();
}

int DownloadModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_downloads.count();
}

QVariant DownloadModel::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= m_downloads.count()) {
        return {};
    }
    const Download &download = m_downloads.at(index.row());
    switch (static_cast<Role>(role)) {
    case Role::DownloadId:
        return download.id;
    case Role::Name:
        return download.name;
    case Role::Url:
        return download.url;
    case Role::Path:
        return download.path;
    case Role::MimeType:
        return download.mimeType;
    case Role::Size:
        return download.size;
    case Role::Progress:
        return download.progress;
    case Role::ProgressKnown:
        return download.progressKnown();
    case Role::Status:
        return static_cast<int>(download.status);
    case Role::Started:
        return download.started;
    case Role::Resumable:
        return download.resumable();
    case Role::Repeatable:
        return download.repeatable();
    case Role::Site:
        return download.site();
    case Role::FileExists:
        return download.status == Done && !download.path.isEmpty() &&
               QFileInfo::exists(download.path);
    case Role::DateGroup:
        return static_cast<int>(download.status == Running || download.status == Canceled
                                    ? DateGroup::InProgress
                                    : DateGroup::of(download.started));
    default:
        return {};
    }
}

QHash<int, QByteArray> DownloadModel::roleNames() const
{
    return {
        {roleId(Role::DownloadId), QByteArrayLiteral("downloadId")},
        {roleId(Role::Name), QByteArrayLiteral("name")},
        {roleId(Role::Url), QByteArrayLiteral("url")},
        {roleId(Role::Path), QByteArrayLiteral("path")},
        {roleId(Role::MimeType), QByteArrayLiteral("mimeType")},
        {roleId(Role::Size), QByteArrayLiteral("size")},
        {roleId(Role::Progress), QByteArrayLiteral("progress")},
        {roleId(Role::ProgressKnown), QByteArrayLiteral("progressKnown")},
        {roleId(Role::Status), QByteArrayLiteral("status")},
        {roleId(Role::Started), QByteArrayLiteral("started")},
        {roleId(Role::Resumable), QByteArrayLiteral("resumable")},
        {roleId(Role::Repeatable), QByteArrayLiteral("repeatable")},
        {roleId(Role::Site), QByteArrayLiteral("site")},
        {roleId(Role::FileExists), QByteArrayLiteral("fileExists")},
        {roleId(Role::DateGroup), QByteArrayLiteral("dateGroup")},
    };
}

int DownloadModel::count() const
{
    return m_downloads.count();
}

QString DownloadModel::topic() const
{
    return Topic;
}

QString DownloadModel::directory() const
{
    return m_directory;
}

int DownloadModel::runningCount() const
{
    return m_runningCount;
}

int DownloadModel::runningProgress() const
{
    return m_runningProgress;
}

bool DownloadModel::runningProgressKnown() const
{
    return m_runningProgressKnown;
}

const QList<DownloadModel::Download> &DownloadModel::downloads() const
{
    return m_downloads;
}

void DownloadModel::observe(const QString &topic, const QVariant &data)
{
    if (topic != Topic) {
        return;
    }
    const QVariantMap message = data.toMap();
    const int engineId = EngineData::id(message.value(QStringLiteral("id")));
    if (engineId == 0) {
        return;
    }
    const QString msg = message.value(QStringLiteral("msg")).toString();
    const int row = rowForEngineId(m_downloads, engineId);
    if (row < 0 &&
        refuseNew(engineId, msg, message.value(QStringLiteral("targetPath")).toString())) {
        return;
    }
    if (msg == QLatin1String("dl-start")) {
        if (row < 0) {
            start(engineId, message);
        } else {
            m_downloads[row].answerUnchecked = true;
            setStatus(row, Running);
        }
        return;
    }
    if (row < 0) {
        if (msg == QLatin1String("dl-done")) {
            m_stopping.remove(engineId);
        } else if (msg == QLatin1String("dl-cancel") || msg == QLatin1String("dl-fail")) {
            removeLeftovers(m_stopping.take(engineId));
        }
        return;
    }
    if (msg == QLatin1String("dl-progress")) {
        setProgress(row, message.value(QStringLiteral("percent")));
    } else if (msg == QLatin1String("dl-done")) {
        finish(row, message.value(QStringLiteral("targetPath")).toString());
    } else if (msg == QLatin1String("dl-fail")) {
        setStatus(row, Failed);
    } else if (msg == QLatin1String("dl-cancel")) {
        setStatus(row, Canceled);
    }
}

bool DownloadModel::refusing() const
{
    return m_refusing;
}

void DownloadModel::setRefusing(bool refusing)
{
    if (m_refusing != refusing) {
        m_refusing = refusing;
        emit refusingChanged();
    }
}

bool DownloadModel::refuseNew(int engineId, const QString &msg, const QString &path)
{
    if (msg == QLatin1String("dl-start") && m_refusing && !m_requested.contains(path)) {
        m_refused.insert(engineId, path);
        request({{QStringLiteral("msg"), QStringLiteral("cancelDownload")},
                 {QStringLiteral("id"), engineId}});
        emit refused();
        return true;
    }
    if (!m_refused.contains(engineId)) {
        return false;
    }
    if (msg != QLatin1String("dl-progress")) {
        const QString started = m_refused.take(engineId);
        removeFile(path.isEmpty() ? started : path);
        Download leftover;
        leftover.id = std::numeric_limits<int>::max();
        leftover.path = started;
        removeLeftovers(leftover);
    }
    return true;
}

void DownloadModel::remove(int row)
{
    if (row < 0 || row >= m_downloads.count()) {
        return;
    }
    pause(row);
    removeRow(row);
}

void DownloadModel::clearFinished()
{
    const int before = m_downloads.count();
    for (int row = m_downloads.count() - 1; row >= 0; --row) {
        if (m_downloads.at(row).status != Done) {
            continue;
        }
        const int id = m_downloads.at(row).id;
        beginRemoveRows(QModelIndex(), row, row);
        m_downloads.removeAt(row);
        endRemoveRows();
        erase(id);
    }
    if (m_downloads.count() != before) {
        emit countChanged();
    }
}

void DownloadModel::pause(int row)
{
    if (row < 0 || row >= m_downloads.count()) {
        return;
    }
    const Download &download = m_downloads.at(row);
    if (download.status != Running || download.engineId == 0) {
        return;
    }
    request({{QStringLiteral("msg"), QStringLiteral("cancelDownload")},
             {QStringLiteral("id"), download.engineId}});
}

void DownloadModel::resume(int row)
{
    if (row < 0 || row >= m_downloads.count()) {
        return;
    }
    const Download download = m_downloads.at(row);
    if (!download.repeatable()) {
        return;
    }
    const bool taken = pathTaken(row);
    if (download.resumable() && !taken) {
        request({{QStringLiteral("msg"), QStringLiteral("retryDownload")},
                 {QStringLiteral("id"), download.engineId}});
        return;
    }
    if (!isWebAddress(download.url)) {
        return;
    }
    removeRow(row);
    fetch(download.url, taken || download.path.isEmpty() ? freePath(download.name) : download.path,
          download.mimeType);
}

namespace {
const int FileNameBytes = 240;

QString savedFileName(const QUrl &url, const QString &contentType)
{
    static const QRegularExpression unsafe(QStringLiteral(R"([/\\\x00-\x1f\x7f])"));
    QString name = url.fileName(QUrl::FullyDecoded);
    name.replace(unsafe, QStringLiteral("_"));
    while (name.startsWith(QLatin1Char('.'))) {
        name.remove(0, 1);
    }
    name = name.trimmed();
    if (name.isEmpty()) {
        name = url.host();
    }
    if (name.isEmpty()) {
        name = QStringLiteral("download");
    }
    if (QFileInfo(name).suffix().isEmpty() && !contentType.isEmpty()) {
        const QString suffix = QMimeDatabase().mimeTypeForName(contentType).preferredSuffix();
        if (!suffix.isEmpty()) {
            name += QLatin1Char('.') + suffix;
        }
    }
    if (name.toUtf8().size() > FileNameBytes) {
        const QString suffix = QFileInfo(name).suffix();
        const QString ending = suffix.isEmpty() ? QString() : QLatin1Char('.') + suffix;
        QString base = name.left(name.size() - ending.size());
        while (!base.isEmpty() && (base + ending).toUtf8().size() > FileNameBytes) {
            base.chop(1);
        }
        name = base + ending;
    }
    return name;
}

}

QString DownloadModel::save(const QString &url, const QString &contentType)
{
    if (!isWebAddress(url)) {
        return {};
    }
    const QString path = freePath(savedFileName(QUrl(url, QUrl::TolerantMode), contentType));
    fetch(url, path, contentType);
    return path;
}

void DownloadModel::fetch(const QString &url, const QString &path, const QString &mimeType)
{
    m_requested.insert(path, mimeType);
    request({{QStringLiteral("msg"), QStringLiteral("addDownload")},
             {QStringLiteral("from"), url},
             {QStringLiteral("to"), path}});
}

bool DownloadModel::pathTaken(int row) const
{
    const QString path = m_downloads.at(row).path;
    if (path.isEmpty()) {
        return false;
    }
    return QFileInfo(path).size() > 0 ||
           std::any_of(m_downloads.cbegin(), m_downloads.cend(), [&path](const Download &other) {
               return other.status == Running && other.path == path;
           });
}

QString DownloadModel::freePath(const QString &name) const
{
    const QDir directory(m_directory);
    const QFileInfo file(name);
    const QString base = file.completeBaseName();
    const QString ending = file.suffix().isEmpty() ? QString() : QLatin1Char('.') + file.suffix();
    const auto taken = [this](const QString &path) {
        return QFileInfo::exists(path) || m_requested.contains(path) ||
               std::any_of(m_downloads.cbegin(), m_downloads.cend(),
                           [&path](const Download &download) { return download.path == path; });
    };
    QString path = directory.filePath(name);
    for (int number = 1; taken(path); ++number) {
        path = directory.filePath(QStringLiteral("%1(%2)%3").arg(base).arg(number).arg(ending));
    }
    return path;
}

bool DownloadModel::deleteFile(int row)
{
    if (row < 0 || row >= m_downloads.count()) {
        return false;
    }
    const Download &download = m_downloads.at(row);
    if (download.status != Done || download.path.isEmpty()) {
        return false;
    }
    if (!removeFile(download.path)) {
        return false;
    }
    removeRow(row);
    return true;
}

bool DownloadModel::removeFile(const QString &path) const
{
    const QFileInfo file(path);
    if (!file.exists()) {
        return true;
    }
    const QString root = QFileInfo(QFileInfo(m_directory).absolutePath()).canonicalFilePath();
    const QString real = file.canonicalFilePath();
    if (root.isEmpty() || !real.startsWith(root + QLatin1Char('/'))) {
        qWarning() << "DownloadModel: not deleting" << path;
        return false;
    }
    if (!QFile::remove(real)) {
        qWarning() << "DownloadModel: cannot delete" << real;
        return false;
    }
    return true;
}

void DownloadModel::refreshFiles()
{
    if (m_downloads.isEmpty()) {
        return;
    }
    emit dataChanged(index(0, 0), index(m_downloads.count() - 1, 0), {roleId(Role::FileExists)});
}

void DownloadModel::clearSince(double since)
{
    const int before = m_downloads.count();
    for (int row = m_downloads.count() - 1; row >= 0; --row) {
        const Download download = m_downloads.at(row);
        if (download.status == Running || double(download.started) < since) {
            continue;
        }
        beginRemoveRows(QModelIndex(), row, row);
        m_downloads.removeAt(row);
        endRemoveRows();
        erase(download.id);
        discardUnfinished(download);
    }
    if (m_downloads.count() != before) {
        emit countChanged();
    }
}

int DownloadModel::countSince(double since) const
{
    return int(
        std::count_if(m_downloads.cbegin(), m_downloads.cend(), [since](const Download &download) {
            return download.status != Running && double(download.started) >= since;
        }));
}

void DownloadModel::clear()
{
    if (m_downloads.isEmpty()) {
        return;
    }
    for (int row = 0; row < m_downloads.count(); ++row) {
        pause(row);
    }
    const QList<Download> removed = m_downloads;
    beginRemoveRows(QModelIndex(), 0, m_downloads.count() - 1);
    m_downloads.clear();
    endRemoveRows();
    for (const Download &download : removed) {
        discardUnfinished(download);
    }
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("DELETE FROM download"));
    run(query);
    emit countChanged();
    recount();
}

QString DownloadModel::fileUrl(int row) const
{
    if (row < 0 || row >= m_downloads.count() || m_downloads.at(row).path.isEmpty()) {
        return {};
    }
    return QUrl::fromLocalFile(m_downloads.at(row).path).toString();
}

int DownloadModel::rowOf(int downloadId) const
{
    for (int row = 0; row < m_downloads.count(); ++row) {
        if (m_downloads.at(row).id == downloadId) {
            return row;
        }
    }
    return -1;
}

QString DownloadModel::formatSize(double bytes)
{
    static const char *const units[] = {"B", "kB", "MB", "GB", "TB"};
    const int last = int(sizeof(units) / sizeof(units[0])) - 1;
    double value = qIsFinite(bytes) ? std::max(0.0, bytes) : 0.0;
    int unit = 0;
    while (value >= 1024 && unit < last) {
        value /= 1024;
        ++unit;
    }
    QLocale locale;
    locale.setNumberOptions(QLocale::OmitGroupSeparator);
    const QString number = unit == 0 ? locale.toString(qRound64(value))
                                     : locale.toString(value, 'f', value < 10 ? 1 : 0);
    return number + QLatin1Char(' ') + QLatin1String(units[unit]);
}

void DownloadModel::start(int engineId, const QVariantMap &message)
{
    Download download;
    download.id = m_nextId++;
    download.engineId = engineId;
    download.path = message.value(QStringLiteral("targetPath")).toString();
    download.name = message.value(QStringLiteral("displayName")).toString();
    if (download.name.isEmpty()) {
        download.name = QFileInfo(download.path).fileName();
    }
    const QString url = message.value(QStringLiteral("sourceUrl")).toString();
    if (!url.startsWith(QLatin1String("data:"), Qt::CaseInsensitive)) {
        download.url = url;
    }
    download.mimeType = message.value(QStringLiteral("mimeType")).toString();
    download.answerUnchecked = m_requested.contains(download.path);
    const QString requestedType = m_requested.take(download.path);
    if (download.mimeType.isEmpty()) {
        download.mimeType = requestedType;
    }
    const QVariant size = message.value(QStringLiteral("size"));
    download.size = EngineData::isNumber(size) ? std::max<qint64>(0, size.toLongLong()) : 0;
    download.status = Running;
    download.started = QDateTime::currentMSecsSinceEpoch();

    const int before = m_downloads.count();
    beginInsertRows(QModelIndex(), 0, 0);
    m_downloads.prepend(download);
    endInsertRows();
    insert(download);
    dropOldest();
    if (m_downloads.count() != before) {
        emit countChanged();
    }
    recount();
    emit started(download.id, download.name);
}

void DownloadModel::setProgress(int row, const QVariant &percent)
{
    if (!EngineData::isNumber(percent)) {
        return;
    }
    const int progress = qRound(qBound(0.0, percent.toDouble(), 100.0));
    Download &download = m_downloads[row];
    if (download.progress == progress) {
        return;
    }
    download.progress = progress;
    changed(row, {roleId(Role::Progress), roleId(Role::ProgressKnown)});
}

void DownloadModel::finish(int row, const QString &path)
{
    Download &download = m_downloads[row];
    QVector<int> roles;
    const bool arrived = download.status != Done;
    if (arrived && holdsErrorPage(download)) {
        refuse(row);
        return;
    }
    if (arrived) {
        download.status = Done;
        roles.append({roleId(Role::Status), roleId(Role::Resumable), roleId(Role::Repeatable),
                      roleId(Role::FileExists)});
    }
    if (download.progress != 100) {
        download.progress = 100;
        roles.append({roleId(Role::Progress), roleId(Role::ProgressKnown)});
    }
    if (!path.isEmpty() && download.path != path) {
        download.path = path;
        roles.append(roleId(Role::Path));
    }
    const QFileInfo file(download.path);
    if (arrived && download.size == 0 && file.size() > 0) {
        download.size = file.size();
        roles.append(roleId(Role::Size));
    }
    if (arrived && download.mimeType.isEmpty() && file.exists()) {
        download.mimeType = QMimeDatabase().mimeTypeForFile(file).name();
        roles.append(roleId(Role::MimeType));
    }
    if (roles.isEmpty()) {
        return;
    }
    store(download);
    changed(row, roles);
    if (arrived) {
        emit finished(download.id, download.name);
    }
}

void DownloadModel::refuse(int row)
{
    Download &download = m_downloads[row];
    if (!QFile::remove(download.path)) {
        qWarning() << "DownloadModel: cannot delete" << download.path;
    }
    download.engineId = 0;
    download.progress = 0;
    changed(row, {roleId(Role::Progress), roleId(Role::ProgressKnown)});
    setStatus(row, Failed);
}

void DownloadModel::discardUnfinished(const Download &download)
{
    if (download.status == Running) {
        m_stopping.insert(download.engineId, download);
    } else if (download.status != Done) {
        removeLeftovers(download);
    }
}

void DownloadModel::removeLeftovers(const Download &download) const
{
    const QString &path = download.path;
    if (path.isEmpty() || m_requested.contains(path) ||
        std::any_of(m_downloads.cbegin(), m_downloads.cend(), [&download](const Download &other) {
            return other.path == download.path &&
                   (other.status == Running || other.id > download.id);
        })) {
        return;
    }
    const QFileInfo target(path);
    const bool placeholder = target.isFile() && target.size() == 0;
    const QStringList leftovers =
        partialFiles(target) + (placeholder ? QStringList(path) : QStringList());
    for (const QString &leftover : leftovers) {
        if (!QFile::remove(leftover)) {
            qWarning() << "DownloadModel: cannot delete" << leftover;
        }
    }
}

void DownloadModel::setStatus(int row, Status status)
{
    Download &download = m_downloads[row];
    if (download.status == status) {
        return;
    }
    download.status = status;
    store(download);
    changed(row, {roleId(Role::Status), roleId(Role::Resumable), roleId(Role::Repeatable)});
    if (status == Failed) {
        emit failed(download.id, download.name);
    }
}

void DownloadModel::changed(int row, QVector<int> roles)
{
    if (roles.contains(roleId(Role::Status))) {
        roles.append(roleId(Role::DateGroup));
    }
    const QModelIndex modelIndex = index(row, 0);
    emit dataChanged(modelIndex, modelIndex, roles);
    recount();
}

void DownloadModel::recount()
{
    int running = 0;
    int known = 0;
    int percent = 0;
    for (const Download &download : m_downloads) {
        if (download.status != Running) {
            continue;
        }
        ++running;
        if (download.progressKnown()) {
            ++known;
            percent += download.progress;
        }
    }
    const int together = known > 0 ? qRound(double(percent) / known) : 0;
    if (running == m_runningCount && together == m_runningProgress &&
        (known > 0) == m_runningProgressKnown) {
        return;
    }
    m_runningCount = running;
    m_runningProgress = together;
    m_runningProgressKnown = known > 0;
    emit runningChanged();
}

void DownloadModel::request(const QVariantMap &data)
{
    emit engineRequest(RequestTopic, data);
}

void DownloadModel::removeRow(int row)
{
    const Download download = m_downloads.at(row);
    beginRemoveRows(QModelIndex(), row, row);
    m_downloads.removeAt(row);
    endRemoveRows();
    erase(download.id);
    discardUnfinished(download);
    emit countChanged();
    recount();
}

void DownloadModel::dropOldest()
{
    if (m_downloads.count() <= Limit) {
        return;
    }
    const QList<Download> removed = m_downloads.mid(Limit);
    beginRemoveRows(QModelIndex(), Limit, m_downloads.count() - 1);
    while (m_downloads.count() > Limit) {
        erase(m_downloads.takeLast().id);
    }
    endRemoveRows();
    for (const Download &download : removed) {
        discardUnfinished(download);
    }
}

void DownloadModel::load()
{
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("UPDATE download SET url = '' WHERE url LIKE 'data:%'"));
    run(query);
    query.prepare(QStringLiteral("SELECT id, name, url, path, mime, size, status, started "
                                 "FROM download ORDER BY started DESC, id DESC"));
    if (!run(query)) {
        return;
    }
    QList<Download> stale;
    while (query.next()) {
        Download download;
        download.id = query.value(0).toInt();
        download.name = query.value(1).toString();
        download.url = query.value(2).toString();
        download.path = query.value(3).toString();
        download.mimeType = query.value(4).toString();
        download.size = query.value(5).toLongLong();
        download.started = query.value(7).toLongLong();
        const int status = query.value(6).toInt();
        if (status == Done || status == Failed || status == Canceled) {
            download.status = static_cast<Status>(status);
        } else {
            download.status = Failed;
            stale.append(download);
        }
        download.progress = download.status == Done ? 100 : 0;
        m_downloads.append(download);
        m_nextId = std::max(m_nextId, download.id + 1);
    }
    for (const Download &download : stale) {
        store(download);
    }
}

void DownloadModel::insert(const Download &download) const
{
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("INSERT INTO download "
                                 "(id, name, url, path, mime, size, status, started) "
                                 "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"));
    query.addBindValue(download.id);
    query.addBindValue(Storage::text(download.name));
    query.addBindValue(Storage::text(download.url));
    query.addBindValue(Storage::text(download.path));
    query.addBindValue(Storage::text(download.mimeType));
    query.addBindValue(download.size);
    query.addBindValue(static_cast<int>(download.status));
    query.addBindValue(download.started);
    run(query);
}

void DownloadModel::store(const Download &download) const
{
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "UPDATE download SET status = ?, path = ?, mime = ?, size = ? WHERE id = ?"));
    query.addBindValue(static_cast<int>(download.status));
    query.addBindValue(Storage::text(download.path));
    query.addBindValue(Storage::text(download.mimeType));
    query.addBindValue(download.size);
    query.addBindValue(download.id);
    run(query);
}

void DownloadModel::erase(int id) const
{
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("DELETE FROM download WHERE id = ?"));
    query.addBindValue(id);
    run(query);
}

}
