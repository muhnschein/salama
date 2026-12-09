// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0

TextField {
    id: field

    property bool keepsFocus: false

    objectName: "addressField"
    placeholderText: qsTr("Search or enter address")
    font.pixelSize: Theme.fontSizeMedium
    inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase | Qt.ImhUrlCharactersOnly
    labelVisible: false
    textTopMargin: (height - lineMetrics.height) / 2
    background: Rectangle {
        objectName: "addressFieldSlab"
        anchors.fill: parent
        color: Theme.primaryColor
        opacity: 0.1
    }
    EnterKey.enabled: text.length > 0
    EnterKey.iconSource: "image://theme/icon-m-enter-accept"

    FontMetrics {
        id: lineMetrics

        font: field.font
    }

    Binding {
        target: field
        property: "textLeftMargin"
        value: Theme.horizontalPageMargin
    }

    Binding {
        target: field
        property: "textRightMargin"
        value: Theme.paddingLarge
    }

    Binding {
        target: field
        property: "focusOutBehavior"
        value: field.keepsFocus ? FocusBehavior.KeepFocus : FocusBehavior.ClearItemFocus
    }
}
