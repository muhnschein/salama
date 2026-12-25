import QtQuick 2.6

Item {
    id: header

    property string title
    property string description

    Label {
        objectName: "pageHeaderTitle"
        text: header.title
    }

    Label {
        objectName: "pageHeaderDescription"
        text: header.description
    }
}
