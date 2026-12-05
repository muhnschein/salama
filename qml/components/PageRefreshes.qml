// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
//
// Page's own reloads (meta refresh, Refresh header) held while page sleeps. suspendView() stops
// page timers, not docShell refresh timers: reload in sleeping view leaves frozen old document
// alive for good, one per reload (#75).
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

    // qtmozembed holds frame script until view made.
    Component.onCompleted: view.loadFrameScript(EngineMessages.refreshScriptUrl)
}
