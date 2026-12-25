import QtQuick 2.6

Item {
    id: listItem

    property real contentHeight: 0

    implicitHeight: contentHeight
    property var menu
    property Item _menuItem: null
    property bool down: false
    property bool highlighted: down
    property bool menuOpen: false
    property int remorseCount: 0
    property bool holdsRemorse: false
    property var heldRemorse: null

    signal clicked()
    signal pressAndHold()

    function openMenu(properties) {
        if (menu && menu.createObject !== undefined && _menuItem === null) {
            _menuItem = menu.createObject(listItem, properties || {})
        }
        menuOpen = true
    }

    function closeMenu() {
        menuOpen = false
    }

    function remorseAction(text, callback) {
        remorseCount += 1
        if (holdsRemorse) {
            heldRemorse = callback
        } else {
            callback()
        }
    }

    function dropMenu() {
        menuOpen = false
        _menuItem.destroy()
    }

    function finishRemorse() {
        heldRemorse()
    }
}
