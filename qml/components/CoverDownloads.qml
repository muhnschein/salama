// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0

Item {
    id: downloads

    property int count
    property int progress
    property bool progressKnown: true

    readonly property int shown: Math.floor(Math.max(0, Math.min(progress, 100)) / 5) * 5

    //: The downloads' progress on the cover: "64%". The number is set larger than what stands around it
    readonly property var aroundNumber: qsTr("%1%").split("%1")

    objectName: "coverDownloads"

    Label {
        id: heading

        objectName: "coverDownloadsHeading"
        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
        }
        //: On the cover, over the ring that shows how far the downloads have come
        text: qsTr("Downloading")
        truncationMode: TruncationMode.Fade
        font.pixelSize: Theme.fontSizeExtraSmall
        color: Theme.highlightColor
    }

    Item {
        id: room

        anchors {
            top: heading.bottom
            left: parent.left
            right: parent.right
            bottom: parent.bottom
            topMargin: Theme.paddingMedium
        }

        ProgressCircle {
            id: ring

            objectName: "coverDownloadsRing"
            anchors.centerIn: parent
            width: Math.min(room.width, room.height)
            height: width
            value: downloads.shown / 100
            progressColor: Theme.highlightColor
            backgroundColor: Theme.rgba(Theme.highlightColor, Theme.opacityFaint)
            borderWidth: Theme.paddingSmall
        }

        Column {
            anchors.centerIn: ring

            Row {
                objectName: "coverDownloadsNumber"
                visible: downloads.progressKnown
                anchors.horizontalCenter: parent.horizontalCenter

                Label {
                    objectName: "coverDownloadsUnitBefore"
                    anchors.baseline: percent.baseline
                    text: downloads.aroundNumber[0]
                    font.pixelSize: Theme.fontSizeMedium
                    color: Theme.secondaryColor
                }

                Label {
                    id: percent

                    objectName: "coverDownloadsPercent"
                    text: downloads.shown
                    font.pixelSize: Theme.fontSizeHuge
                    color: Theme.primaryColor
                }

                Label {
                    objectName: "coverDownloadsUnitAfter"
                    anchors.baseline: percent.baseline
                    text: downloads.aroundNumber[1]
                    font.pixelSize: Theme.fontSizeMedium
                    color: Theme.secondaryColor
                }
            }

            Label {
                objectName: "coverDownloadsCount"
                anchors.horizontalCenter: parent.horizontalCenter
                //: How many downloads are coming, on the cover, under their progress
                text: qsTr("%n file(s)", "", downloads.count)
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryColor
            }
        }
    }
}
