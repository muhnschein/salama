// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0

ListItem {
    id: row

    property string title
    property string subtitle
    property string icon
    property var match: null
    readonly property string shownTitle: title.length > 0 ? title : subtitle

    contentHeight: Theme.itemSizeMedium

    MatchMarks {
        id: marks
    }

    SiteIcon {
        id: favicon

        objectName: "tabRowIcon"
        anchors {
            left: parent.left
            leftMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
        width: Theme.iconSizeSmall
        height: width
        address: row.icon
    }

    Column {
        anchors {
            left: favicon.right
            right: parent.right
            leftMargin: Theme.paddingMedium
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }

        Label {
            objectName: "tabRowTitle"
            width: parent.width
            text: row.match ? Theme.highlightText(row.shownTitle, row.match, Theme.highlightColor)
                            : marks.escaped(row.shownTitle)
            textFormat: Text.StyledText
            truncationMode: TruncationMode.Fade
            color: row.highlighted ? Theme.highlightColor : Theme.primaryColor
        }

        Label {
            objectName: "tabRowSubtitle"
            width: parent.width
            visible: text.length > 0
            text: row.match ? Theme.highlightText(row.subtitle, row.match,
                                                  Theme.secondaryHighlightColor)
                            : marks.escaped(row.subtitle)
            textFormat: Text.StyledText
            truncationMode: TruncationMode.Fade
            font.pixelSize: Theme.fontSizeExtraSmall
            color: row.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
        }
    }
}
