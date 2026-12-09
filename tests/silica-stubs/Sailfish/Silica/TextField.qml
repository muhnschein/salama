import QtQuick 2.6

Text {
    id: textField

    property string label
    property string placeholderText
    property int inputMethodHints: 0
    property bool readOnly: false
    property int selectAllCount: 0
    property real textVerticalCenterOffset: 0
    property real textLeftMargin: 24
    property real textRightMargin: 24
    property real textTopMargin: 0
    property bool labelVisible: true
    property Item background

    onBackgroundChanged: {
        if (background) {
            background.parent = textField
        }
    }
    property bool errorHighlight: false
    property int focusOutBehavior: 0
    property Item leftItem
    property Item rightItem

    function selectAll() {
        selectAllCount += 1
    }
}
