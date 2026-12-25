// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

Loader {
    id: startLayer

    signal openRequested(string url)

    objectName: "startPageLayer"
    clip: true
    active: TabModel.activeTabId > 0 && TabModel.activeUrl.length === 0
    sourceComponent: Component {
        StartPageView {
            onOpenRequested: startLayer.openRequested(url)
            onNewTabRequested: TabModel.newTab(url)
        }
    }

    function capture(sink) {
        if (!item) {
            return
        }
        var tabId = TabModel.activeTabId
        item.grabToImage(function (result) {
            if (sink) {
                sink(tabId, result.image)
            } else {
                TabModel.storeThumbnail(tabId, result.image)
            }
        }, Qt.size(width / 2, height / 2))
    }
}
