// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

QtObject {
    id: fetch

    property Item view
    property int lastId: 0
    property var waiting: ({})

    function picture(address, area, done) {
        ask({ "address": address, "area": area, "seen": false }, done)
    }

    function seenPicture(address, area, done) {
        ask({ "address": address, "area": area, "seen": true }, done)
    }

    function text(address, done) {
        ask({ "address": address, "area": 0, "seen": false }, done)
    }

    function ask(request, done) {
        lastId += 1
        waiting[lastId] = done
        request.id = lastId
        view.sendAsyncMessage(EngineFetch.fetchMessage, request)
    }

    property Connections page: Connections {
        target: fetch.view
        onRecvAsyncMessage: {
            if (message === EngineFetch.answerMessage && fetch.waiting[data.id]) {
                var done = fetch.waiting[data.id]
                delete fetch.waiting[data.id]
                done(data.data)
            }
        }
    }

    Component.onCompleted: {
        view.addMessageListener(EngineFetch.answerMessage)
        view.loadFrameScript(EngineFetch.scriptUrl)
    }
}
