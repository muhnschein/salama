// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

QtObject {
    id: file

    property Item view
    property bool settled: false
    property bool loadEnded: false
    property bool downloadStarted: false

    signal broughtOnlyFile()

    function check() {
        if (loadEnded && downloadStarted && !settled && !view.identity.failed) {
            downloadStarted = false
            broughtOnlyFile()
        }
    }

    property Connections page: Connections {
        target: file.view
        onUrlChanged: {
            if (!file.view.requesting) {
                file.settled = true
            }
        }
        onLoadingChanged: {
            file.loadEnded = !file.view.loading
            if (file.view.loading) {
                file.downloadStarted = false
            } else {
                file.check()
            }
        }
    }

    property Connections downloads: Connections {
        target: DownloadModel
        onStarted: {
            file.downloadStarted = true
            file.check()
        }
    }
}
