// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0

Dialog {
    id: dialog

    property string host
    property int delay: 0

    objectName: "clipboardPermissionDialog"
    allowedOrientations: Orientation.Portrait
    canAccept: !settling.running

    Timer {
        id: settling

        objectName: "clipboardPermissionDelay"
        interval: dialog.delay
        running: dialog.delay > 0
    }

    Column {
        width: parent.width
        spacing: Theme.paddingLarge

        DialogHeader {
            //: Lets the site read what was copied, this once
            acceptText: qsTr("Allow")
            //: Refuses the site this time; it may ask again
            cancelText: qsTr("Not now")
        }

        Label {
            objectName: "clipboardPermissionQuestion"
            x: Theme.horizontalPageMargin
            width: parent.width - 2 * x
            //: %1 is the site asking, its host alone. "Read" as in: get the text that was copied last
            text: qsTr("Allow %1 to read the clipboard?").arg(dialog.host)
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontSizeLarge
            color: Theme.highlightColor
        }
    }
}
