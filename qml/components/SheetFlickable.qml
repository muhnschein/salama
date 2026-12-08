// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0

SilicaFlickable {
    readonly property real overscroll: Math.max(0, originY - contentY)

    y: -overscroll
    flickableDirection: Flickable.VerticalFlick
    boundsBehavior: Flickable.DragOverBounds
    maximumFlickVelocity: 0
    quickScroll: false
    onContentYChanged: {
        if (contentY > originY) {
            contentY = originY
        }
    }
}
