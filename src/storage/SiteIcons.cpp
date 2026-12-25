// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "SiteIcons.h"

#include "Storage.h"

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
    var side = %4;
    var limit = %5;
    var classes = Components.classes;
    var interfaces = Components.interfaces;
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
    function sized(sandbox, bytes) {
        var parser = Components.utils.evalInSandbox("new DOMParser()", sandbox);
        var writer = Components.utils.evalInSandbox("new XMLSerializer()", sandbox);
        var text = decodeURIComponent(escape(bytes));
        var root = parser.parseFromString(text, "image/svg+xml").documentElement;
        var box = (root.getAttribute("viewBox") || "").trim().split(/[\s,]+/).map(Number);
        if (box.length === 4) {
            var scale = side / Math.max(box[2], box[3]);
            root.setAttribute("width", box[2] * scale);
            root.setAttribute("height", box[3] * scale);
        }
        return "data:image/svg+xml," + encodeURIComponent(writer.serializeToString(root));
    }
    function draw(page, bytes, type, done) {
        var sandbox = Components.utils.Sandbox([page.nodePrincipal], { sandboxPrototype: content });
        var image = Components.utils.evalInSandbox("var image = new Image(); image", sandbox);
        sandbox.source = type === "image/svg+xml" ? sized(sandbox, bytes)
                                                  : "data:image/png;base64," + btoa(bytes);
        Components.utils.evalInSandbox("image.src = source;", sandbox);
        image.decode().then(function () {
            var width = image.naturalWidth;
            var height = image.naturalHeight;
            if (!width || !height) {
                done("");
                return;
            }
            var scale = Math.min(side / Math.max(width, height), 1);
            var canvas = page.createElementNS("http://www.w3.org/1999/xhtml", "canvas");
            canvas.width = Math.max(1, Math.round(width * scale));
            canvas.height = Math.max(1, Math.round(height * scale));
            canvas.getContext("2d").drawImage(image, 0, 0, canvas.width, canvas.height);
            done(canvas.toDataURL("image/png").split(",")[1]);
        }).catch(function () {
            done("");
        });
    }
    function download(page, address, done) {
        var security = interfaces.nsILoadInfo;
        var io = classes["@mozilla.org/network/io-service;1"].getService(interfaces.nsIIOService);
        var channel = io.newChannelFromURI(
            io.newURI(address), page, page.nodePrincipal, page.nodePrincipal,
            security.SEC_ALLOW_CROSS_ORIGIN_INHERITS_SEC_CONTEXT | security.SEC_DISALLOW_SCRIPT,
            interfaces.nsIContentPolicy.TYPE_INTERNAL_IMAGE_FAVICON);
        var http = channel instanceof interfaces.nsIHttpChannel;
        channel.loadGroup = page.documentLoadGroup;
        channel.loadFlags |= interfaces.nsIRequest.LOAD_BACKGROUND
            | interfaces.nsIChannel.LOAD_BYPASS_SERVICE_WORKER;
        if (http) {
            channel.QueryInterface(interfaces.nsIHttpChannelInternal).blockAuthPrompt = true;
        }
        var bytes = "";
        channel.asyncOpen({
            onStartRequest: function () {},
            onDataAvailable: function (request, stream, offset, count) {
                var reader = classes["@mozilla.org/scriptableinputstream;1"]
                    .createInstance(interfaces.nsIScriptableInputStream);
                reader.init(stream);
                bytes += reader.readBytes(count);
                if (bytes.length > limit) {
                    request.cancel(Components.results.NS_ERROR_FILE_TOO_BIG);
                }
            },
            onStopRequest: function (request, status) {
                if (bytes.length > limit) {
                    done("");
                } else if (Components.isSuccessCode(status)) {
                    var type = request.QueryInterface(interfaces.nsIChannel).contentType;
                    var code = http
                        ? request.QueryInterface(interfaces.nsIHttpChannel).responseStatus : 200;
                    if (code === 200) {
                        draw(page, bytes, type, done);
                    } else if (code === 404 || code === 410) {
                        done("");
                    }
                }
            }
        });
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
        download(page, address, function (image) {
            if (content && content.document === page) {
                sendAsyncMessage("%3", { address: address, image: image });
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
        .arg(DownloadLimit);
}

QString SiteIcons::scriptUrl() const
{
    return QStringLiteral("data:application/javascript;charset=utf-8,") +
           QString::fromLatin1(QUrl::toPercentEncoding(script()));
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
