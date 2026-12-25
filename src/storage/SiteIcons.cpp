// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "SiteIcons.h"

#include "Storage.h"
#include "engine/EngineFetch.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QSaveFile>
#include <QSet>
#include <QSqlQuery>
#include <QUrl>
#include <QVariantMap>
#include <QtDebug>
#include <utility>

namespace Salama {

namespace {

const QString AskMessage = QStringLiteral("salama:site-icon");
const QString FetchMessage = QStringLiteral("salama:site-icon-fetch");
const QString AnswerMessage = QStringLiteral("salama:site-icon-answer");
const QString ImageKey = QStringLiteral("image");

const char *const ScriptTemplate = R"js((function () {
    "use strict";
%6
    var side = %4;
    var limit = %5;
    function addressOf(page) {
        if (/^about:/.test(page.documentURI)) {
            return "";
        }
        var link = page.querySelector('link[rel~="icon"][href]');
        var place = page.location;
        if (link && /^(https?|data):/i.test(link.href)) {
            return place.protocol === "https:" ? link.href.replace(/^http:/i, "https:") : link.href;
        }
        return /^https?:$/.test(place.protocol) ? place.origin + "/favicon.ico" : "";
    }
    addMessageListener("%1", function () {
        sendAsyncMessage("%3", { address: addressOf(content.document) });
    });
    addMessageListener("%2", function (message) {
        var page = content.document;
        var address = message.data.address;
        if (addressOf(page) !== address) {
            return;
        }
        function answer(canvas) {
            if (content && content.document === page) {
                var image = canvas ? canvas.toDataURL("image/png").split(",")[1] : "";
                sendAsyncMessage("%3", { address: address, image: image });
            }
        }
        function fit(width, height) {
            return side / Math.max(width, height);
        }
        var type = Components.interfaces.nsIContentPolicy.TYPE_INTERNAL_IMAGE_FAVICON;
        download(page, address, type, limit, function (code, format, bytes) {
            if (code === 200) {
                draw(page, bytes, format, fit, answer);
            } else if (code === 404 || code === 410 || code === 413) {
                answer(null);
            }
        });
    });
})();
)js";

}

SiteIcons::SiteIcons(const Storage &storage, QString directory, QObject *parent)
    : QObject(parent)
    , m_storage(storage)
    , m_directory(std::move(directory))
{
}

QString SiteIcons::script() const
{
    return QString::fromUtf8(ScriptTemplate)
        .arg(AskMessage, FetchMessage, AnswerMessage)
        .arg(IconSize)
        .arg(DownloadLimit)
        .arg(EngineFetch::functions());
}

QString SiteIcons::scriptUrl() const
{
    return EngineFetch::asUrl(script());
}

QString SiteIcons::askMessage() const
{
    return AskMessage;
}

QString SiteIcons::fetchMessage() const
{
    return FetchMessage;
}

QString SiteIcons::answerMessage() const
{
    return AnswerMessage;
}

int SiteIcons::revision() const
{
    return m_revision;
}

QString SiteIcons::source(const QString &address, int revision) const
{
    Q_UNUSED(revision)
    const QFileInfo file(pathOf(address));
    return file.size() > 0 ? QUrl::fromLocalFile(file.filePath()).toString() : QString();
}

void SiteIcons::receive(const QVariant &data)
{
    const QVariantMap answer = data.toMap();
    const QString address = answer.value(QStringLiteral("address")).toString();
    if (answer.contains(ImageKey)) {
        keep(address, QByteArray::fromBase64(answer.value(ImageKey).toString().toLatin1()));
    }
}

bool SiteIcons::wants(const QVariant &data) const
{
    const QVariantMap answer = data.toMap();
    const QString address = answer.value(QStringLiteral("address")).toString();
    if (address.isEmpty() || answer.contains(ImageKey)) {
        return false;
    }
    const QFileInfo file(pathOf(address));
    return !file.exists() || file.lastModified().daysTo(QDateTime::currentDateTime()) >= DaysFresh;
}

void SiteIcons::dropUnused() const
{
    QSqlQuery query(m_storage.database());
    if (!query.exec(QStringLiteral("SELECT favicon FROM browser_history "
                                   "UNION SELECT favicon FROM bookmark "
                                   "UNION SELECT favicon FROM tab "
                                   "UNION SELECT favicon FROM closed_tab"))) {
        return;
    }
    QSet<QString> used;
    while (query.next()) {
        used.insert(pathOf(query.value(0).toString()));
    }
    const QDir directory(m_directory);
    const QStringList names = directory.entryList(QDir::Files);
    for (const QString &name : names) {
        const QString path = directory.filePath(name);
        if (!used.contains(path)) {
            QFile::remove(path);
        }
    }
}

QString SiteIcons::pathOf(const QString &address) const
{
    const QByteArray name =
        QCryptographicHash::hash(address.toUtf8(), QCryptographicHash::Sha1).toHex();
    return QDir(m_directory).filePath(QString::fromLatin1(name) + QStringLiteral(".png"));
}

void SiteIcons::keep(const QString &address, const QByteArray &bytes)
{
    const QImage image = QImage::fromData(bytes, "PNG");
    const bool good = !image.isNull() && image.width() <= IconSize && image.height() <= IconSize;
    const bool hadPicture = !source(address, m_revision).isEmpty();
    if (!QDir().mkpath(m_directory)) {
        qWarning() << "SiteIcons: cannot create icon directory" << m_directory;
        return;
    }
    QFile kept(pathOf(address));
    const QByteArray picture = !good && kept.open(QIODevice::ReadOnly) ? kept.readAll() : bytes;
    QSaveFile file(kept.fileName());
    if (!file.open(QIODevice::WriteOnly)) {
        return;
    }
    if (good || hadPicture) {
        file.write(picture);
    }
    if (file.commit() && good && !hadPicture) {
        ++m_revision;
        emit revisionChanged();
    }
}

}
