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
    var mostPixels = 32 * 1024 * 1024;
    function channelOf(page, address, type, asNobody) {
        var security = interfaces.nsILoadInfo;
        var io = classes["@mozilla.org/network/io-service;1"].getService(interfaces.nsIIOService);
        var uri = io.newURI(address);
        var flags = security.SEC_ALLOW_CROSS_ORIGIN_INHERITS_SEC_CONTEXT
            | security.SEC_DISALLOW_SCRIPT;
        var channel;
        if (asNobody) {
            var nobody = classes["@mozilla.org/scriptsecuritymanager;1"]
                .getService(interfaces.nsIScriptSecurityManager).createNullPrincipal({});
            channel = io.newChannelFromURI(uri, null, nobody, nobody, flags, type);
            channel.loadInfo.cookieJarSettings = page.cookieJarSettings;
            channel.loadFlags |= interfaces.nsIRequest.LOAD_ANONYMOUS;
        } else {
            channel = io.newChannelFromURI(uri, page, page.nodePrincipal, page.nodePrincipal,
                                           flags, type);
        }
        channel.loadGroup = page.documentLoadGroup;
        return channel;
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
            load(channelOf(page, address, type, false), limit, done);
        } catch (e) {
            done(-1);
        }
    }
    function downloadAsNobody(page, address, type, limit, done) {
        try {
            load(channelOf(page, address, type, true), limit, done);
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
            image.addEventListener("error", function () {
                done(null);
            });
            image.addEventListener("load", function () {
                var width = image.naturalWidth;
                var height = image.naturalHeight;
                var scale = Math.min(fit(width, height), 1);
                if (!width || !height || width * height > mostPixels) {
                    done(null);
                    return;
                }
                image.decode().then(function () {
                    done(canvasOf(page, image, Math.max(1, Math.round(width * scale)),
                                  Math.max(1, Math.round(height * scale))));
                }).catch(function () {
                    done(null);
                });
            });
            Components.utils.evalInSandbox("image.src = source;", sandbox);
        } catch (e) {
            done(null);
        }
    })js";

const char *const ScriptTemplate = R"js((function () {
    "use strict";
%4
    var pictureLimit = %3;
    var textLimit = %5;
    var types = interfaces.nsIContentPolicy;
    function opaque(canvas) {
        var pixels = canvas.getContext("2d").getImageData(0, 0, canvas.width, canvas.height).data;
        for (var i = 3; i < pixels.length; i += 4) {
            if (pixels[i] < 255) {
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
            downloadAsNobody(page, request.address, types.TYPE_OTHER, textLimit,
                             function (code, type, bytes) {
                answer(code === 200 ? btoa(bytes) : "");
            });
            return;
        }
        function picture(code, type, bytes) {
            if (code !== 200) {
                answer("");
                return;
            }
            draw(page, bytes, type, fit, function (canvas) {
                if (!canvas) {
                    answer("");
                } else if (type === "image/jpeg" || opaque(canvas)) {
                    answer(canvas.toDataURL("image/jpeg", 0.9));
                } else {
                    answer(canvas.toDataURL("image/png"));
                }
            });
        }
        download(page, request.address, types.TYPE_INTERNAL_IMAGE, pictureLimit,
                 function (code, type, bytes) {
            if (code === -1 && request.seen) {
                downloadAsNobody(page, request.address, types.TYPE_INTERNAL_IMAGE, pictureLimit,
                                 picture);
            } else {
                picture(code, type, bytes);
            }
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
                     .arg(PictureLimit)
                     .arg(functions())
                     .arg(TextLimit));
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
