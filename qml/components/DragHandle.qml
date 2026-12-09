// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0

Rectangle {
    id: handle

    property bool active: false

    objectName: "dragHandle"
    width: Theme.itemSizeMedium
    height: Theme.paddingSmall
    radius: height / 2
    color: handle.active ? Theme.highlightColor : Theme.primaryColor
}
