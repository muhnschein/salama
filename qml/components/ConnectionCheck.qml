// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6

QtObject {
    id: check

    property Item view: null
    property string url
    readonly property bool https: url.indexOf("https://") === 0
    readonly property bool inReader: view !== null && !!view.reader && view.reader.active === true
    readonly property var security: view !== null && !inReader && view.security
                                    ? view.security : null
    readonly property bool known: https && security !== null && security.validState === true
    readonly property bool secure: known && !broken
    readonly property bool broken:
        known
        && (!security.isSecure || security.isBroken
            || security.domainMismatch || security.notValidAtThisTime || security.untrusted
            || security.usesWeakCrypto || security.loadedMixedActiveContent
            || security.loadedMixedDisplayContent)
}
