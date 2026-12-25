// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

QtObject {
    id: runner

    property Item view
    property bool ready: false
    property int lastId: 0
    property var waiting: ({})

    function run(script, done, failed) {
        if (!ready) {
            if (failed) {
                failed()
            }
            return
        }
        lastId += 1
        waiting[lastId] = { "done": done, "failed": failed }
        view.sendAsyncMessage(EngineMessages.pageScriptMessage, { "id": lastId, "script": script })
    }

    function finish(answer) {
        var run = waiting[answer.id]
        if (!run) {
            return
        }
        delete waiting[answer.id]
        if (answer.result === undefined) {
            if (run.failed) {
                run.failed()
            }
        } else if (run.done) {
            run.done(JSON.parse(answer.result)[0])
        }
    }

    property Connections page: Connections {
        target: runner.view
        onViewInitialized: runner.ready = true
        onRecvAsyncMessage: {
            if (message === EngineMessages.pageScriptResultMessage) {
                runner.finish(data)
            }
        }
    }

    Component.onCompleted: {
        view.addMessageListener(EngineMessages.pageScriptResultMessage)
        view.loadFrameScript(EngineMessages.pageScriptUrl)
    }
}
