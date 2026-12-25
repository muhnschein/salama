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
        view.sendAsyncMessage(SiteIcons.askMessage, {})
    }

    function rememberFavicon(favicon) {
        if (!failed && !TabModel.awaitsVisit(pageTabId)) {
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
            } else if (message === SiteIcons.answerMessage) {
                SiteIcons.receive(data)
                identity.rememberFavicon(data.address)
                if (SiteIcons.wants(data)) {
                    identity.view.sendAsyncMessage(SiteIcons.fetchMessage,
                                                   { "address": data.address })
                }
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
        view.addMessageListener(SiteIcons.answerMessage)
        view.loadFrameScript(SiteIcons.scriptUrl)
    }
}
