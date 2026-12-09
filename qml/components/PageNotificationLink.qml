// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

QtObject {
    id: link

    property Item view
    property int pageTabId: 0
    property bool ready: false

    function install() {
        if (ready) {
            view.runJavaScript(WebNotifications.pageScript)
        }
    }

    property Connections page: Connections {
        target: link.view
        onViewInitialized: link.ready = true
        onUrlChanged: {
            if (link.view.loading) {
                link.install()
            }
        }
        onLoadingChanged: {
            if (!link.view.loading) {
                link.install()
            }
        }
        onRecvAsyncMessage: {
            if (message === WebNotifications.messageName) {
                WebNotifications.receive(link.pageTabId, data)
            }
        }
        onAboutToOpenPopup: WebNotifications.popupOpening(String(link.view.url), topic, data)
    }

    property Connections replies: Connections {
        target: WebNotifications
        onPageRequested: {
            if (tabId === link.pageTabId && link.ready) {
                link.view.runJavaScript(script)
            }
        }
    }

    Component.onCompleted: {
        view.addMessageListener(WebNotifications.messageName)
        view.loadFrameScript(WebNotifications.relayScriptUrl)
    }
    Component.onDestruction: WebNotifications.forgetTab(pageTabId)
}
