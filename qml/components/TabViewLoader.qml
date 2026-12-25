// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

Loader {
    readonly property int tabId: model.tabId
    readonly property bool isCurrent: model.activeTab
    readonly property bool liveTab: model.liveTab
    readonly property bool desktopVersion: model.desktopVersion
    readonly property string initialUrl: model.url
    property bool shown: false
    property bool startPageBehind: false

    objectName: "webViewLoader"
    anchors.fill: parent
    active: shown && liveTab && initialUrl.length > 0
    visible: isCurrent
    onIsCurrentChanged: {
        if (isCurrent) {
            shown = true
        }
    }
    onLiveTabChanged: {
        if (!liveTab) {
            shown = false
        }
    }
    Component.onCompleted: {
        if (isCurrent) {
            shown = true
        }
    }

    function openFromStartPage(url) {
        startPageBehind = true
        TabModel.request(tabId, url)
    }

    function backToStartPage() {
        startPageBehind = false
        TabModel.showStartPage(tabId)
    }
}
