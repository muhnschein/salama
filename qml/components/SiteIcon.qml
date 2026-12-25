// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import harbour.salama 1.0

Image {
    property string address

    fillMode: Image.PreserveAspectFit
    asynchronous: true
    source: SiteIcons.source(address, SiteIcons.revision)
}
