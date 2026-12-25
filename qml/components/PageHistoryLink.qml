// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

QtObject {
    id: link

    property Item view
    property var entries: []

    signal answered()

    function ask() {
        entries = []
        view.sendAsyncMessage(TabHistory.askMessage, {})
    }

    function go(entry) {
        view.sendAsyncMessage(TabHistory.goMessage,
                              { "index": entry.index, "address": entry.address })
    }

    property Connections page: Connections {
        target: link.view
        onRecvAsyncMessage: {
            if (message === TabHistory.resultMessage) {
                link.entries = TabHistory.entries(data)
                link.answered()
            }
        }
    }

    Component.onCompleted: {
        view.addMessageListener(TabHistory.resultMessage)
        view.loadFrameScript(TabHistory.scriptUrl)
    }
}
