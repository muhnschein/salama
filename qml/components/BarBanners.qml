// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6

Item {
    id: banners

    property bool allowed: true

    function tabOpened(tabId, title) {
        tabBanner.opened(tabId, title)
    }

    objectName: "barBanners"
    height: tabBanner.visible ? tabBanner.height : 0

    TabBanner {
        id: tabBanner

        width: parent.width
        allowed: banners.allowed
    }
}
