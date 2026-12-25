// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0

IconButton {
    id: button

    property Item view: null
    property bool fullscreen: false

    objectName: "fullscreenCloseButton"
    opacity: fullscreen && (shownTimer.running || pressed) ? 1 : 0
    visible: opacity > 0
    icon.source: "image://theme/icon-m-close"
    onFullscreenChanged: {
        if (fullscreen) {
            shownTimer.restart()
        }
    }
    onClicked: view.fullscreen.leave()

    Behavior on opacity {
        FadeAnimation {}
    }

    Timer {
        id: shownTimer

        objectName: "fullscreenCloseTimer"
        interval: 3000
    }

    Connections {
        target: button.fullscreen ? button.view : null
        onHandleSingleTap: shownTimer.restart()
    }
}
