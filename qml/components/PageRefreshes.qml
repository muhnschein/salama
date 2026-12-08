// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

QtObject {
    property Item view

    function hold() {
        view.sendAsyncMessage(EngineMessages.refreshMessage, { "hold": true })
    }

    function release() {
        view.sendAsyncMessage(EngineMessages.refreshMessage, { "hold": false })
    }

    Component.onCompleted: view.loadFrameScript(EngineMessages.refreshScriptUrl)
}
