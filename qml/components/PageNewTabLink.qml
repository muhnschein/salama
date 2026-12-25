// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

QtObject {
    id: link

    property Item view

    signal requested(string address)

    property Connections page: Connections {
        target: link.view
        onRecvAsyncMessage: {
            if (message === PageScripts.newTabMessage) {
                link.requested(data.address)
            }
        }
    }

    Component.onCompleted: {
        view.addMessageListener(PageScripts.newTabMessage)
        view.loadFrameScript(PageScripts.newTabScriptUrl)
    }
}
