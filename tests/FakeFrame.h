// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#pragma once

#include <QJSEngine>
#include <QString>
#include <QUrl>
#include <QVariant>
#include <QtTest>

const char *const FakeFrameCode = R"js(
function HttpChannel() {}
var listeners = {}, sent = [], opened = [], drawn = [];
var Components = {
    interfaces: {
        nsIIOService: 1, nsIHttpChannel: HttpChannel, nsIHttpChannelInternal: 3,
        nsIScriptableInputStream: 4, nsIChannel: { LOAD_BYPASS_SERVICE_WORKER: 2 },
        nsILoadInfo: { SEC_ALLOW_CROSS_ORIGIN_INHERITS_SEC_CONTEXT: 16, SEC_DISALLOW_SCRIPT: 64 },
        nsIContentPolicy: {
            TYPE_OTHER: 1, TYPE_INTERNAL_IMAGE: 32, TYPE_INTERNAL_IMAGE_FAVICON: 41
        },
        nsIRequest: { LOAD_BACKGROUND: 1, LOAD_ANONYMOUS: 4 }
    },
    classes: {
        "@mozilla.org/network/io-service;1": { getService: function () {
            return {
                newURI: function (address) { return { spec: address }; },
                newChannelFromURI: function (uri, node, loading, triggering, security, policy) {
                    var channel = /^http/.test(uri.spec) ? new HttpChannel : {};
                    channel.address = uri.spec;
                    channel.node = node;
                    channel.loading = loading;
                    channel.triggering = triggering;
                    channel.security = security;
                    channel.policy = policy;
                    channel.loadFlags = 0;
                    channel.loadInfo = {};
                    channel.canceled = 0;
                    channel.QueryInterface = function (kind) {
                        if (kind === 3 && !(this instanceof HttpChannel)) {
                            throw new Error("not a web address");
                        }
                        return this;
                    };
                    channel.cancel = function (reason) { this.canceled = reason; };
                    channel.asyncOpen = function (listener) {
                        if (blocked && (blocked !== "page" || this.node)) {
                            throw new Error("blocked");
                        }
                        this.listener = listener;
                        this.promptsBlocked = this.blockAuthPrompt === true;
                        opened.push(this);
                    };
                    return channel;
                }
            };
        } },
        "@mozilla.org/scriptableinputstream;1": { createInstance: function () {
            return {
                init: function (stream) { this.stream = stream; },
                readBytes: function (count) { return this.stream.substr(0, count); }
            };
        } }
    },
    results: { NS_ERROR_FILE_TOO_BIG: 7 },
    utils: {
        Sandbox: function (principals, options) {
            return { principals: principals, page: options.sandboxPrototype.document };
        },
        evalInSandbox: function (code, sandbox) {
            if (code === "new DOMParser()") {
                return { parseFromString: function (text) {
                    parsed = { text: text, viewBox: viewBox };
                    return { documentElement: {
                        getAttribute: function (name) { return parsed[name]; },
                        setAttribute: function (name, value) { parsed[name] = value; }
                    } };
                } };
            }
            if (code === "new XMLSerializer()") {
                return { serializeToString: function () {
                    return [parsed.text, parsed.width, parsed.height].join(" ");
                } };
            }
            if (code.indexOf("new Image") >= 0) {
                sandbox.image = {
                    naturalWidth: natural.width, naturalHeight: natural.height, heard: {},
                    addEventListener: function (name, heard) { this.heard[name] = heard; },
                    decode: function () {
                        return { then: function (done) {
                            loads.push(function () { if (!undecodable) { done(); } });
                            return { catch: function (sorry) {
                                loads.push(function () { if (undecodable) { sorry(); } });
                            } };
                        } };
                    }
                };
            } else {
                sandbox.image.src = sandbox.source;
                sandbox.image.principals = sandbox.principals;
                loads.push(sandbox.image.heard[natural.width < 0 ? "error" : "load"]);
            }
            return sandbox.image;
        }
    },
    isSuccessCode: function (status) { return status === 0; }
};
var blocked = false, undecodable = false, alpha = 255;
var natural = { width: 64, height: 32 }, loads = [], parsed = null, viewBox = null;
function btoa(text) {
    if (text.length > 1000000) {
        return "large";
    }
    var digits = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=";
    var encoded = [];
    for (var i = 0; i < text.length; i += 3) {
        var second = i + 1 < text.length, third = i + 2 < text.length;
        var bits = text.charCodeAt(i) << 16 | (second ? text.charCodeAt(i + 1) << 8 : 0)
            | (third ? text.charCodeAt(i + 2) : 0);
        encoded.push(digits[bits >> 18] + digits[bits >> 12 & 63]
            + digits[second ? bits >> 6 & 63 : 64] + digits[third ? bits & 63 : 64]);
    }
    return encoded.join("");
}
function addMessageListener(name, listener) { listeners[name] = listener; }
function sendAsyncMessage(name, data) { sent.push({ name: name, data: data }); }
function pageAt(address, icon, uri) {
    var parts = /^(\w+:)([/][/][^/]*)?/.exec(address);
    return {
        documentURI: uri || address, nodePrincipal: "principal of " + address,
        documentLoadGroup: "loads of " + address,
        cookieJarSettings: "cookies of " + address,
        location: { protocol: parts[1], origin: parts[1] + (parts[2] || "") },
        querySelector: function (selector) {
            return selector === 'link[rel~="icon"][href]' && icon ? { href: icon } : null;
        },
        createElementNS: function () {
            var canvas = {
                getContext: function () {
                    return { drawImage: function (image, x, y, width, height) {
                        drawn.push({ source: image.src, principals: image.principals,
                                     width: width, height: height,
                                     canvas: [canvas.width, canvas.height] });
                    }, getImageData: function (x, y, width, height) {
                        var data = [];
                        for (var i = 0; i < width * height; ++i) {
                            data.push(0, 0, 0, i === width * height - 1 ? alpha : 255);
                        }
                        return { data: data };
                    } };
                },
                toDataURL: function (type) { return "data:" + type + ";base64,DRAWN"; }
            };
            return canvas;
        }
    };
}
var page = null, content = null;
function visit(address, icon, uri) {
    page = pageAt(address, icon, uri);
    content = { document: page };
}
function finish(status, code, type, chunks) {
    var channel = opened[0];
    var request = {
        contentType: type,
        cancel: function (reason) { channel.cancel(reason); },
        QueryInterface: function (kind) {
            if (kind === HttpChannel) {
                if (!(channel instanceof HttpChannel)) {
                    throw new Error("not a web address");
                }
                this.responseStatus = code;
            }
            return this;
        }
    };
    channel.listener.onStartRequest(request);
    chunks.forEach(function (bytes) {
        if (!channel.canceled) {
            channel.listener.onDataAvailable(request, bytes, 0, bytes.length);
        }
    });
    channel.listener.onStopRequest(request, channel.canceled || status);
}
function settle() {
    while (loads.length) {
        loads.shift()();
    }
}
)js";

class FakeFrame
{
public:
    FakeFrame()
    {
        run(QString::fromUtf8(FakeFrameCode));
    }

    bool load(const QString &url)
    {
        const QString start = QStringLiteral("data:application/javascript;charset=utf-8,");
        run(QUrl::fromPercentEncoding(url.mid(start.size()).toLatin1()));
        return url.startsWith(start);
    }

    QVariant run(const QString &code)
    {
        const QJSValue value = m_engine.evaluate(code);
        if (value.isError()) {
            QTest::qFail(qPrintable(value.toString()), __FILE__, __LINE__);
        }
        return value.toVariant();
    }

private:
    QJSEngine m_engine;
};
