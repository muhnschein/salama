// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

QtObject {
    id: identity

    property Item view
    property int pageTabId: 0
    property bool failed: false
    property bool documentKnown: true
    property bool titleWaits: false

    function rememberTitle() {
        if (!documentKnown) {
            return
        }
        if (titleWaits && !failed) {
            TabModel.updateTitle(pageTabId, view.title)
        }
        titleWaits = false
    }

    function fetchFavicon() {
        var pageUrl = view.reader.active ? view.reader.source : view.url
        view.runJavaScript(EngineMessages.faviconScript, function (href) {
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
            TabModel.showTitle(identity.pageTabId, identity.view.title)
            identity.titleWaits = true
            identity.rememberTitle()
        }
        onRecvAsyncMessage: {
            if (message === EngineMessages.contentLoadedMessage) {
                identity.failed = EngineMessages.isErrorPage(data)
                identity.documentKnown = true
                identity.rememberTitle()
            }
        }
        onLoadingChanged: {
            if (identity.view.loading) {
                identity.failed = false
                identity.documentKnown = false
                identity.titleWaits = false
            } else {
                identity.documentKnown = true
                identity.rememberTitle()
                identity.fetchFavicon()
            }
        }
    }

    Component.onCompleted: view.addMessageListener(EngineMessages.contentLoadedMessage)
}
