// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0

BackgroundItem {
    id: button

    property string iconSource
    property string badge
    property bool checked: false
    readonly property bool lit: highlighted || checked

    height: Theme.itemSizeMedium
    opacity: enabled ? 1.0 : Theme.opacityLow
    highlightedColor: "transparent"

    BadgedIcon {
        objectName: "menuButtonIcon"
        anchors.centerIn: parent
        source: button.iconSource
        badge: button.badge
        highlighted: button.lit
    }
}
