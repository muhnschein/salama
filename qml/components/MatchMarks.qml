// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0

QtObject {
    function marked(styled) {
        return String(styled).replace(/<b>/g, "<b><font color=\"" + Theme.highlightColor + "\">")
                             .replace(/<\/b>/g, "</font></b>")
    }
}
