import QtQuick 2.6

Item {
    property alias text: label.text
    property alias description: descriptionLabel.text
    property real leftMargin
    property bool highlighted: false
    property bool checked: false
    property bool automaticCheck: true
    property bool busy: false

    signal clicked()
    signal pressAndHold()

    Label {
        id: label

        objectName: "textSwitchText"
    }

    Label {
        id: descriptionLabel

        objectName: "textSwitchDescription"
    }
}
