// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
#include "PageScripts.h"

#include <QUrl>

namespace Salama {

namespace {

const QString PageScriptMessage = QStringLiteral("salama:page-script");
const QString PageScriptResultMessage = QStringLiteral("salama:page-script-result");

const char *const PageScriptTemplate = R"((function () {
    "use strict";
    addMessageListener("%1", function (message) {
        var answer = { id: message.data.id };
        try {
            var sandbox = Components.utils.Sandbox(content, {
                sandboxPrototype: content,
                wantXrays: false
            });
            answer.result = Components.utils.evalInSandbox(
                'JSON.stringify([(function () {' + message.data.script + '\n})()])', sandbox);
        } catch (e) {
            answer.error = String(e);
        }
        sendAsyncMessage("%2", answer);
    });
})();
)";

const QString NewTabMessage = QStringLiteral("salama:new-tab");

const char *const NewTabScriptTemplate = R"js((function () {
    "use strict";
    var utils = Components.utils;
    function openTab(address) {
        sendAsyncMessage("%1", { address: address });
    }
    function linkOf(event) {
        for (var node = event.composedTarget; node; node = node.flattenedTreeParentNode) {
            if ((node.localName === "a" || node.localName === "area") && node.href) {
                return node;
            }
        }
        return null;
    }
    function opensNewTab(link) {
        var base = link.ownerDocument.querySelector("base[target]");
        var target = link.getAttribute("target") || (base ? base.getAttribute("target") : "");
        return target.toLowerCase() === "_blank";
    }
    function isWeb(address) {
        return /^https?:/i.test(address);
    }
    addEventListener("click", function (event) {
        if (event.defaultPrevented || !event.isTrusted || event.button !== 0) {
            return;
        }
        var link = linkOf(event);
        if (link && !link.hasAttribute("download") && isWeb(link.href) && opensNewTab(link)) {
            event.preventDefault();
            openTab(String(link.href));
        }
    }, { capture: true, mozSystemGroup: true });
    function takesOver(page, url, name) {
        if (!url || (name && String(name).toLowerCase() !== "_blank")
                || !page.hasValidTransientUserGestureActivation) {
            return false;
        }
        var address = "";
        try {
            address = new content.URL(String(url), page.baseURI).href;
        } catch (e) {}
        if (!isWeb(address)) {
            return false;
        }
        page.consumeTransientUserGestureActivation();
        openTab(address);
        return true;
    }
    addEventListener("DOMWindowCreated", function (event) {
        var page = event.target;
        if (page.defaultView !== content) {
            return;
        }
        var sandbox = utils.Sandbox(content, { sandboxPrototype: content, wantXrays: false });
        utils.exportFunction(function (url, name) {
            return takesOver(page, url, name);
        }, sandbox, { defineAs: "takesOver" });
        utils.evalInSandbox(
            "(function () {" +
            "  var native = window.open, takes = takesOver;" +
            "  window.open = function open(url, name, features) {" +
            "    return takes(url, name) ? null : native.apply(window, arguments);" +
            "  };" +
            "})()", sandbox);
    }, true);
})();
)js";

const QString SongMessage = QStringLiteral("salama:song");

const char *const SongScriptTemplate = R"js((function () {
    "use strict";
    var utils = Components.utils;
    addEventListener("DOMWindowCreated", function (event) {
        if (event.target.defaultView !== content) {
            return;
        }
        var sandbox = utils.Sandbox(content, { sandboxPrototype: content, wantXrays: false });
        utils.exportFunction(function () {
            sendAsyncMessage("%1", {});
        }, sandbox, { defineAs: "songChanged" });
        utils.evalInSandbox(
            "(function () {" +
            "  var tell = songChanged;" +
            "  function watch(type, name) {" +
            "    var own = type && Object.getOwnPropertyDescriptor(type.prototype, name);" +
            "    if (!own || !own.set) { return; }" +
            "    var set = own.set;" +
            "    own.set = function (value) { set.call(this, value); tell(); };" +
            "    Object.defineProperty(type.prototype, name, own);" +
            "  }" +
            "  watch(window.MediaSession, 'metadata');" +
            "  ['title', 'artist', 'artwork'].forEach(function (name) {" +
            "    watch(window.MediaMetadata, name);" +
            "  });" +
            "})()", sandbox);
    }, true);
})();
)js";

QString scriptUrl(const QString &script)
{
    return QStringLiteral("data:application/javascript;charset=utf-8,") +
           QString::fromLatin1(QUrl::toPercentEncoding(script));
}

}

PageScripts::PageScripts(QObject *parent)
    : QObject(parent)
{
}

QString PageScripts::runScriptUrl() const
{
    return scriptUrl(
        QString::fromUtf8(PageScriptTemplate).arg(PageScriptMessage, PageScriptResultMessage));
}

QString PageScripts::runMessage() const
{
    return PageScriptMessage;
}

QString PageScripts::resultMessage() const
{
    return PageScriptResultMessage;
}

QString PageScripts::newTabScriptUrl() const
{
    return scriptUrl(QString::fromUtf8(NewTabScriptTemplate).arg(NewTabMessage));
}

QString PageScripts::newTabMessage() const
{
    return NewTabMessage;
}

QString PageScripts::songScriptUrl() const
{
    return scriptUrl(QString::fromUtf8(SongScriptTemplate).arg(SongMessage));
}

QString PageScripts::songMessage() const
{
    return SongMessage;
}

}
