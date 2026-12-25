// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0
import harbour.salama 1.0

Dialog {
    id: dialog

    property int bookmarkId: 0
    property alias url: urlField.text
    property alias title: titleField.text
    readonly property string typed: urlField.text.trim()
    readonly property string address: {
        if (/^[a-z][a-z0-9+.-]*:\D/i.test(typed)) {
            return typed
        }
        return SearchSettings.isAddress(typed) ? SearchSettings.urlForInput(typed) : ""
    }

    objectName: "bookmarkEditDialog"
    allowedOrientations: Orientation.Portrait
    canAccept: address.length > 0
    onAccepted: BookmarkModel.edit(bookmarkId, address, titleField.text)

    Column {
        width: parent.width

        DialogHeader {
            title: qsTr("Edit bookmark")
            acceptText: qsTr("Save")
        }

        TextField {
            id: titleField

            objectName: "bookmarkTitleField"
            width: parent.width
            label: qsTr("Title")
            placeholderText: label
            EnterKey.iconSource: "image://theme/icon-m-enter-next"
            EnterKey.onClicked: urlField.focus = true
        }

        TextField {
            id: urlField

            objectName: "bookmarkUrlField"
            width: parent.width
            label: qsTr("Address")
            placeholderText: label
            inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase | Qt.ImhUrlCharactersOnly
            errorHighlight: dialog.typed.length > 0 && !dialog.canAccept
            EnterKey.enabled: dialog.canAccept
            EnterKey.iconSource: "image://theme/icon-m-enter-accept"
            EnterKey.onClicked: dialog.accept()
        }
    }
}
