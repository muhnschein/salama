// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

QtObject {
    id: identity

    property Item view
    property int pageTabId: 0
    property bool failed: false
    property bool arrived: false
    property bool titled: true

    function forgetOldTitle() {
        if (!titled) {
            TabModel.showTitle(pageTabId, "")
        }
    }

    function fetchFavicon() {
        var pageUrl = view.reader.active ? view.reader.source : view.url
        view.pageScript.run(EngineMessages.faviconScript, function (href) {
            identity.rememberFavicon(EngineMessages.resolveFavicon(pageUrl, href))
        }, function () {
            identity.rememberFavicon(EngineMessages.defaultFavicon(pageUrl))
        })
    }

    function rememberFavicon(favicon) {
        if (!failed) {
            TabModel.updateFavicon(pageTabId, favicon)
        }
    }

    property Connections page: Connections {
        target: identity.view
        onTitleChanged: {
            identity.titled = true
            if (identity.failed) {
                TabModel.showTitle(identity.pageTabId, identity.view.title)
            } else {
                TabModel.updateTitle(identity.pageTabId, identity.view.title)
            }
        }
        onRecvAsyncMessage: {
            if (message === PageDocument.message) {
                identity.failed = PageDocument.isError(data)
                identity.arrived = true
                identity.titled = false
            }
        }
        onLoadingChanged: {
            if (identity.view.loading) {
                identity.arrived = false
            } else if (identity.arrived) {
                identity.fetchFavicon()
            }
        }
    }

    Component.onCompleted: {
        view.addMessageListener(PageDocument.message)
        view.loadFrameScript(PageDocument.scriptUrl)
    }
}
