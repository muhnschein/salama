// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0
import harbour.salama 1.0

Item {
    function install(title, href) {
        var added = SearchEngines.addFoundEngine(href)
        notice.text = added ? qsTr("%1 search added").arg(title)
                            : qsTr("Could not add %1").arg(title)
        notice.show()
    }

    Notice {
        id: notice

        objectName: "searchEngineNotice"
        duration: Notice.Short
    }
}
