// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

QtObject {
    id: link

    property Item view
    property int pageTabId: 0
    readonly property int artworkArea: 512 * 512
    readonly property bool loading: view !== null && view.loading === true

    property Connections requests: Connections {
        target: PageMedia
        onRequested: {
            if (tab !== 0 && tab !== link.pageTabId) {
                return
            }
            var id = link.pageTabId
            link.view.pageScript.run(PageMedia.script(id, command), function (answer) {
                PageMedia.answer(id, command, answer)
            }, function () {
                PageMedia.answer(id, command, "")
            })
        }
        onArtworkWanted: {
            if (tab === link.pageTabId) {
                link.view.fetch.picture(artwork, link.artworkArea, function (picture) {
                    PageMedia.showArtwork(tab, artwork, picture)
                })
            }
        }
    }

    property Connections page: Connections {
        target: link.view
        onRecvAsyncMessage: {
            if (message === PageScripts.songMessage) {
                PageMedia.songChanged(link.pageTabId)
            }
        }
    }

    Component.onCompleted: {
        view.addMessageListener(PageScripts.songMessage)
        view.loadFrameScript(PageScripts.songScriptUrl)
    }

    onLoadingChanged: {
        if (loading) {
            PageMedia.forget(pageTabId)
        }
    }
}
