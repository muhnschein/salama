// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6

Item {
    property string linkHref
    property string linkTitle
    property string linkProtocol
    property string imageSrc
    property string contentType
    property int viewId
    property bool downloadsEnabled
    property var pageStack
    property var tabModel
    readonly property bool active: false

    objectName: "platformMenuStandIn"
    visible: false

    function show() {
    }
}
