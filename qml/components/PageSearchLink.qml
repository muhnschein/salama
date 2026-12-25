// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

QtObject {
    id: link

    property Item view

    property Connections page: Connections {
        target: link.view
        onRecvAsyncMessage: {
            if (message === EngineMessages.searchOfferedMessage && PrivacySettings.rememberHistory) {
                var offer = EngineMessages.searchOffered(data)
                if (SearchEngines.askForEngine(offer.title, offer.href)) {
                    link.view.fetch.text(offer.href, function (description) {
                        if (PrivacySettings.rememberHistory) {
                            SearchEngines.offerEngine(offer.title, offer.href, offer.host,
                                                      description)
                        }
                    })
                }
            }
        }
    }

    Component.onCompleted: view.addMessageListener(EngineMessages.searchOfferedMessage)
}
