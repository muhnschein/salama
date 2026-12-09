// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

QtObject {
    property string phase: "idle"
    property int tabId: -1
    property var image: null

    function arm() {
        phase = "held"
        image = null
    }

    function take(id, picture) {
        if (phase === "kept") {
            TabModel.storeThumbnail(id, picture)
        } else if (phase === "held") {
            tabId = id
            image = picture
        }
    }

    function keep() {
        if (phase === "held" && image !== null) {
            TabModel.storeThumbnail(tabId, image)
        }
        phase = "kept"
        image = null
    }

    function drop() {
        phase = "idle"
        image = null
    }
}
