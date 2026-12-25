// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "EngineFetch.h"

#include <QUrl>

namespace Salama {

namespace {

const QString FetchMessage = QStringLiteral("salama:fetch");
const QString AnswerMessage = QStringLiteral("salama:fetch-answer");

const char *const Functions = R"js(    var classes = Components.classes;
    var interfaces = Components.interfaces;
    function channelOf(page, address, type) {
        var security = interfaces.nsILoadInfo;
        var io = classes["@mozilla.org/network/io-service;1"].getService(interfaces.nsIIOService);
        var uri = io.newURI(address);
        var flags = security.SEC_ALLOW_CROSS_ORIGIN_INHERITS_SEC_CONTEXT
            | security.SEC_DISALLOW_SCRIPT;
        if (page) {
            var channel = io.newChannelFromURI(uri, page, page.nodePrincipal, page.nodePrincipal,
                                               flags, type);
            channel.loadGroup = page.documentLoadGroup;
            return channel;
        }
        var nobody = classes["@mozilla.org/scriptsecuritymanager;1"]
            .getService(interfaces.nsIScriptSecurityManager).createNullPrincipal({});
        return io.newChannelFromURI(uri, null, nobody, nobody, flags, type);
    }
    function load(channel, limit, done) {
        var http = channel instanceof interfaces.nsIHttpChannel;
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
                    done(413);
                } else if (Components.isSuccessCode(status)) {
                    done(http ? request.QueryInterface(interfaces.nsIHttpChannel).responseStatus
                              : 200,
                         request.QueryInterface(interfaces.nsIChannel).contentType, bytes);
                } else {
                    done(0);
                }
            }
        });
    }
    function download(page, address, type, limit, done) {
        try {
            load(channelOf(page, address, type), limit, done);
        } catch (e) {
            done(0);
        }
    }
    function sized(sandbox, bytes, fit) {
        var parser = Components.utils.evalInSandbox("new DOMParser()", sandbox);
        var writer = Components.utils.evalInSandbox("new XMLSerializer()", sandbox);
        var text = decodeURIComponent(escape(bytes));
        var root = parser.parseFromString(text, "image/svg+xml").documentElement;
        var box = (root.getAttribute("viewBox") || "").trim().split(/[\s,]+/).map(Number);
        if (box.length === 4) {
            var scale = fit(box[2], box[3]);
            root.setAttribute("width", box[2] * scale);
            root.setAttribute("height", box[3] * scale);
        }
        return "data:image/svg+xml," + encodeURIComponent(writer.serializeToString(root));
    }
    function canvasOf(page, image, width, height) {
        var canvas = page.createElementNS("http://www.w3.org/1999/xhtml", "canvas");
        canvas.width = width;
        canvas.height = height;
        canvas.getContext("2d").drawImage(image, 0, 0, width, height);
        return canvas;
    }
    function draw(page, bytes, type, fit, done) {
        try {
            var sandbox = Components.utils.Sandbox([page.nodePrincipal],
                                                   { sandboxPrototype: content });
            var image = Components.utils.evalInSandbox("var image = new Image(); image", sandbox);
            sandbox.source = type === "image/svg+xml" ? sized(sandbox, bytes, fit)
                                                      : "data:image/png;base64," + btoa(bytes);
            Components.utils.evalInSandbox("image.src = source;", sandbox);
            image.decode().then(function () {
                var width = image.naturalWidth;
                var height = image.naturalHeight;
                var scale = Math.min(fit(width, height), 1);
                done(width && height
                    ? canvasOf(page, image, Math.max(1, Math.round(width * scale)),
                               Math.max(1, Math.round(height * scale)))
                    : null, image);
            }).catch(function () {
                done(null);
            });
        } catch (e) {
            done(null);
        }
    })js";

const char *const ScriptTemplate = R"js((function () {
    "use strict";
%4
    var limit = %3;
    var types = interfaces.nsIContentPolicy;
    function opaque(page, image) {
        var sample = canvasOf(page, image, 64, 64).getContext("2d").getImageData(0, 0, 64, 64).data;
        for (var i = 3; i < sample.length; i += 4) {
            if (sample[i] < 255) {
                return false;
            }
        }
        return true;
    }
    addMessageListener("%1", function (message) {
        var request = message.data;
        var page = content.document;
        function answer(data) {
            sendAsyncMessage("%2", { id: request.id, data: data });
        }
        function fit(width, height) {
            return Math.sqrt(request.area / (width * height));
        }
        if (!request.area) {
            download(null, request.address, types.TYPE_OTHER, limit, function (code, type, bytes) {
                answer(code === 200 ? btoa(bytes) : "");
            });
            return;
        }
        download(page, request.address, types.TYPE_INTERNAL_IMAGE, limit,
                 function (code, type, bytes) {
            if (code !== 200) {
                answer("");
                return;
            }
            draw(page, bytes, type, fit, function (canvas, image) {
                if (!canvas) {
                    answer("");
                } else if (opaque(page, image)) {
                    answer(canvas.toDataURL("image/jpeg", 0.9));
                } else {
                    answer(canvas.toDataURL("image/png"));
                }
            });
        });
    });
})();
)js";

}

EngineFetch::EngineFetch(QObject *parent)
    : QObject(parent)
{
}

QString EngineFetch::functions()
{
    return QString::fromUtf8(Functions);
}

QString EngineFetch::asUrl(const QString &script)
{
    return QStringLiteral("data:application/javascript;charset=utf-8,") +
           QString::fromLatin1(QUrl::toPercentEncoding(script));
}

QString EngineFetch::scriptUrl() const
{
    return asUrl(QString::fromUtf8(ScriptTemplate)
                     .arg(FetchMessage, AnswerMessage)
                     .arg(DownloadLimit)
                     .arg(functions()));
}

QString EngineFetch::fetchMessage() const
{
    return FetchMessage;
}

QString EngineFetch::answerMessage() const
{
    return AnswerMessage;
}

}
