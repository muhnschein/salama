// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0
import Sailfish.WebEngine 1.0
import harbour.salama 1.0

QtObject {
    id: clearer

    property Item page

    function clear(range, tabs, history, siteData, cache) {
        Remorse.popupAction(clearer.page, qsTr("Clearing browsing data"), function () {
            if (tabs) {
                TabModel.closeAllTabs()
            }
            if (history) {
                var since = HistoryModel.rangeStart(range)
                HistoryModel.clearSince(since)
                DownloadModel.clearSince(since)
                IconCache.clearSince(since)
                if (range === HistoryModel.ClearEverything) {
                    ClosedTabs.clear()
                }
            }
            if (siteData) {
                WebEngine.notifyObservers(EngineMessages.clearPrivateDataTopic,
                                          EngineMessages.cookiesAndSiteDataPayload)
            }
            if (cache) {
                WebEngine.notifyObservers(EngineMessages.clearPrivateDataTopic,
                                          EngineMessages.cachePayload)
                IconCache.clearSince(0)
            }
        })
    }

    function open() {
        var dialog = pageStack.push(Qt.resolvedUrl("../pages/ClearDataDialog.qml"))
        dialog.accepted.connect(function () {
            clearer.clear(dialog.range, dialog.clearTabs, dialog.clearHistory,
                          dialog.clearSiteData, dialog.clearCache)
        })
    }
}
