// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6

QtObject {
    id: maker

    property Component component
    property Item item: null
    property var incubator: null

    function make(into) {
        incubator = component.incubateObject(into)
        if (incubator.status === Component.Ready) {
            item = incubator.object
        } else {
            incubator.onStatusChanged = function (status) {
                if (status === Component.Ready) {
                    maker.item = maker.incubator.object
                }
            }
        }
    }

    function get() {
        if (incubator && incubator.status === Component.Loading) {
            incubator.forceCompletion()
        }
        return item
    }
}
