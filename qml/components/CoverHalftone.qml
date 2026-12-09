// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import QtGraphicalEffects 1.0
import Sailfish.Silica 1.0

Item {
    id: halftone

    property real strength: 1

    objectName: "coverHalftone"

    Image {
        id: dots

        objectName: "coverHalftoneDots"
        anchors.fill: parent
        visible: false
        fillMode: Image.PreserveAspectCrop
        smooth: true
        asynchronous: true
        sourceSize.width: width
        source: width > 0 ? Qt.resolvedUrl("../../art/cover/halftone.png") : ""
    }

    ColorOverlay {
        objectName: "coverHalftoneTint"
        anchors.fill: dots
        source: dots
        color: Theme.highlightColor
        opacity: halftone.strength
    }
}
