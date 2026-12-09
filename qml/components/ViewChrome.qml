// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0

QtObject {
    id: chrome

    property Item view: null
    property real cutoutInset: 0

    property Binding gesture: Binding {
        target: chrome.view
        property: "chromeGestureEnabled"
        value: true
    }

    property Binding threshold: Binding {
        target: chrome.view
        property: "chromeGestureThreshold"
        value: Theme.itemSizeLarge
    }

    property Binding safeArea: Binding {
        target: chrome.view
        property: "safeAreaTop"
        value: 0
        when: chrome.cutoutInset > 0
    }
}
