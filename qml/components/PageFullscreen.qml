// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

QtObject {
    id: fullscreen

    property Item view
    property bool active: false

    function leave() {
        view.sendAsyncMessage(EngineMessages.exitFullscreenMessage, {})
    }

    property Connections page: Connections {
        target: fullscreen.view
        onRecvAsyncMessage: {
            if (message === EngineMessages.fullscreenMessage) {
                fullscreen.active = data.fullscreen === true
            }
        }
        onLoadingChanged: {
            if (fullscreen.view.loading) {
                fullscreen.active = false
            }
        }
    }

    Component.onCompleted: view.addMessageListener(EngineMessages.fullscreenMessage)
}
