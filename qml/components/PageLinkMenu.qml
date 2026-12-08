// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

QtObject {
    id: link

    property Item view

    signal requested(var target)

    property Connections page: Connections {
        target: link.view
        onRecvAsyncMessage: {
            if (message === EngineMessages.contextMenuMessage) {
                var pressed = EngineMessages.linkTarget(data)
                if (pressed.link.length > 0 || pressed.image.length > 0) {
                    link.requested(pressed)
                }
            }
        }
    }

    Component.onCompleted: {
        if (view.popupProvider) {
            view.popupProvider.contextMenu = {
                "type": "item",
                "component": String(Qt.resolvedUrl("PlatformMenuStandIn.qml"))
            }
        }
    }
}
