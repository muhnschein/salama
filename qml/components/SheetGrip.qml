// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0

DragHandle {
    property Item edgeOf

    parent: edgeOf ? edgeOf.parent : null
    x: edgeOf.x + (edgeOf.width - width) / 2
    y: edgeOf.y + Theme._lineWidth / 2 - height / 2
    z: edgeOf.z + 1
    visible: parent !== null && edgeOf.visible && edgeOf.y < parent.height
}
