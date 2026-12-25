// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

QtObject {
    id: link

    property Item view
    property int pageTabId: 0
    property NotificationCenter center

    function answer(id, accepted) {
        view.sendAsyncMessage(PageClipboard.answerMessage, { "id": id, "accepted": accepted })
    }

    function ask(request) {
        if (!center.mayAsk(pageTabId)) {
            answer(request.id, false)
            return
        }
        center.page.uncover()
        var dialog = pageStack.push(Qt.resolvedUrl("../pages/ClipboardPermissionDialog.qml"),
                                    { "host": PageClipboard.hostOf(request.origin),
                                      "delay": request.delay })
        dialog.accepted.connect(function () { link.answer(request.id, true) })
        dialog.rejected.connect(function () { link.answer(request.id, false) })
    }

    property Connections page: Connections {
        target: link.view
        onRecvAsyncMessage: {
            if (message === PageClipboard.askMessage) {
                link.ask(data)
            }
        }
    }

    Component.onCompleted: view.addMessageListener(PageClipboard.askMessage)
}
