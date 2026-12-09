pragma Singleton
import QtQuick 2.6

QtObject {
    property int popupCount: 0
    property int itemCount: 0
    property Item popupItem: null
    property string popupText

    function popupAction(item, text, callback) {
        popupCount += 1
        popupItem = item
        popupText = text
        callback()
    }

    function itemAction(item, text, callback) {
        itemCount += 1
        callback()
    }
}
