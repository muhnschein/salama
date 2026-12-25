// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0
import harbour.salama 1.0

Item {
    id: address

    property string url
    property bool tlsBroken: false
    property bool pressed: false
    property int mediaState: TabModel.NoMedia
    property bool muted: false
    property bool mutePressed: false
    readonly property bool showsMute: muteIcon.visible
    readonly property real muteEnd: muteIcon.x + muteIcon.width + muteGap / 2
    property real leftEdge: 0
    property real rightEdge: 0
    property real fontSize: Theme.fontSizeMedium
    property real iconSize: Theme.iconSizeSmallPlus
    readonly property real spacing: Theme.paddingSmall
    readonly property real muteGap: Theme.paddingMedium
    readonly property string shownAddress: SearchSettings.displayAddress(url)
    readonly property bool showsHost: shownAddress !== url
    readonly property real rowLeft: leftEdge + (muteIcon.visible ? muteIcon.width + muteGap : 0)
    readonly property real available: rightEdge - rowLeft
                                      - (securityIcon.visible ? securityIcon.width + spacing : 0)

    x: Math.round(Math.max(rowLeft, Math.min((parent.width - width) / 2, rightEdge - width)))
    width: row.width
    height: row.height

    MediaIcon {
        id: muteIcon

        objectName: "muteButton"
        anchors {
            right: row.left
            rightMargin: address.muteGap
            verticalCenter: parent.verticalCenter
        }
        width: address.iconSize
        visible: address.mediaState !== TabModel.NoMedia || address.muted
        heard: address.mediaState === TabModel.MediaPlaying && !address.muted
        color: Theme.highlightColor
        highlightColor: Theme.secondaryHighlightColor
        highlighted: address.mutePressed
    }

    Row {
        id: row

        spacing: address.spacing

        Icon {
            id: securityIcon

            objectName: "securityWarning"
            anchors.verticalCenter: parent.verticalCenter
            width: Theme.iconSizeSmall
            height: width
            visible: address.tlsBroken
            source: "image://theme/icon-s-filled-warning"
            color: Theme.errorColor
        }

        Item {
            objectName: "addressText"
            anchors.verticalCenter: parent.verticalCenter
            width: textWindow.width
            height: textWindow.height

            Item {
                id: textWindow

                readonly property bool overflows: label.width > address.available

                objectName: "addressWindow"
                width: overflows ? Math.max(0, address.available) : label.width
                height: label.height
                clip: overflows

                Label {
                    id: label

                    objectName: "addressLabel"
                    x: address.showsHost ? Math.round(textWindow.width - width) : 0
                    text: address.url.length > 0 ? address.shownAddress
                                                 : qsTr("Search or enter address")
                    color: address.pressed ? Theme.highlightColor : Theme.primaryColor
                    font.pixelSize: address.fontSize
                }
            }

            OpacityRampEffect {
                objectName: "addressFade"
                sourceItem: textWindow
                enabled: textWindow.overflows
                direction: address.showsHost ? OpacityRamp.RightToLeft : OpacityRamp.LeftToRight
                slope: 1 + 20 * textWindow.width / Screen.width
                offset: 1 - 1 / slope
            }
        }
    }
}
