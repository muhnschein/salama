import QtQuick 2.6

Item {
    visible: open
    clip: true
    property bool open: false
    property int dock: 0
    property bool modal: false
    property bool moving: false
    property int animationDuration: 0
    property bool expanded: open

    function show() {
        open = true
    }

    function hide() {
        open = false
    }

    function place() {
        if (dock === 2 && parent) {
            y = open ? parent.height - height : parent.height
        } else if (dock === 1) {
            y = open ? 0 : -height
        }
    }

    onOpenChanged: place()
    onHeightChanged: place()
    Component.onCompleted: place()
}
