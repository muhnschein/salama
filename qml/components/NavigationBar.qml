// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0
import harbour.salama 1.0

Item {
    id: navigationBar

    property Item view: null
    property string url: TabModel.activeUrl
    readonly property bool loading: view ? view.loading === true : false
    property bool canGoBack: view ? view.canGoBack === true : false
    property bool holdsBack: false
    readonly property int loadProgress: view ? view.loadProgress : 0
    readonly property bool tlsBroken: {
        if (!view || url.indexOf("https://") !== 0 || (view.reader && view.reader.active)) {
            return false
        }
        var security = view.security
        return !!security && !!security.validState && !security.allGood
    }
    readonly property int mediaState: TabModel.activeMediaState
    readonly property bool muted: TabModel.activeMuted
    property bool editing: false
    readonly property string typedText: urlField.text
    property string openedWith
    readonly property bool edited: typedText !== openedWith
    property bool forNewTab: false
    readonly property bool paneUp: editing && (forNewTab
                                               || (edited && typedText.trim().length > 0))
    property bool compact: false

    signal accepted(string text, bool inNewTab)
    signal back()
    signal backPressed()
    signal backHeld()
    signal reloadOrStop()
    signal showMenu()
    signal dragArmed()
    signal dragDisarmed()
    signal dragStarted()
    signal dragMoved(real distance)
    signal dragFinished(real distance)
    signal pageTouchStarted(point position)
    signal pageTouchMoved(point position)
    signal pageTouchEnded(point position)

    readonly property real addressLeft: compact ? Theme.horizontalPageMargin
                                                : backIcon.x + backIcon.width + Theme.paddingMedium
    readonly property real addressRight: compact ? width - Theme.horizontalPageMargin
                                                 : reloadIcon.x - Theme.paddingMedium
    readonly property real centredWidth: 2 * Math.min(width / 2 - addressLeft,
                                                      addressRight - width / 2)

    readonly property real fieldLeft: 0
    readonly property real fieldRight: menuIcon.x - Theme.paddingLarge

    readonly property real slimHeight: Theme.itemSizeSmall
    readonly property real expansion: (height - slimHeight) / (Theme.itemSizeLarge - slimHeight)
    readonly property bool resizing: heightSlide.running

    height: compact ? slimHeight : Theme.itemSizeLarge

    Behavior on height {
        NumberAnimation {
            id: heightSlide

            duration: 200
            easing.type: Easing.InOutQuad
        }
    }

    function beginEditing(newTab) {
        forNewTab = newTab === true
        openedWith = forNewTab ? "" : navigationBar.url
        urlField.text = openedWith
        editing = true
        urlField.forceActiveFocus()
        if (!forNewTab) {
            urlField.selectAll()
        }
    }

    function endEditing() {
        if (!editing) {
            return
        }
        editing = false
        forNewTab = false
        urlField.focus = false
    }

    function focusChanged(hasFocus) {
        if (!hasFocus && !paneUp) {
            endEditing()
        }
    }

    function keyboardVisibilityChanged(keyboardVisible) {
        if (!keyboardVisible && paneUp) {
            urlField.focus = false
        } else if (!keyboardVisible) {
            endEditing()
        }
    }

    function submit() {
        var text = urlField.text
        var inNewTab = forNewTab
        endEditing()
        if (text.length > 0) {
            navigationBar.accepted(text, inNewTab)
        }
    }

    function regionAt(x) {
        if (navigationBar.compact) {
            return "address"
        }
        if (x >= menuIcon.x) {
            return "menu"
        }
        if (!navigationBar.editing) {
            if (x < navigationBar.addressLeft) {
                return "back"
            }
            if (x >= navigationBar.addressRight) {
                return "reload"
            }
            if (addressRow.showsMute && x - addressRow.x < addressRow.muteEnd) {
                return "mute"
            }
        }
        return "address"
    }

    function activate(region) {
        if (region === "menu") {
            navigationBar.endEditing()
            navigationBar.showMenu()
        } else if (region === "back") {
            if (navigationBar.canGoBack) {
                navigationBar.back()
            }
        } else if (region === "reload") {
            navigationBar.reloadOrStop()
        } else if (region === "mute") {
            PageMedia.toggleMuted(TabModel.activeTabId)
        } else if (region === "address") {
            navigationBar.tapAddress()
        }
    }

    function regionPressed(region) {
        if (region === "back" && navigationBar.canGoBack) {
            navigationBar.backPressed()
        }
    }

    function hold(region) {
        if (region === "back" && navigationBar.canGoBack && navigationBar.holdsBack) {
            navigationBar.backHeld()
            return true
        }
        return false
    }

    function tapAddress() {
        if (navigationBar.compact) {
            if (navigationBar.view) {
                navigationBar.view.chrome = true
            }
        } else if (!navigationBar.editing) {
            navigationBar.beginEditing()
        }
    }

    Rectangle {
        objectName: "navigationBarBackground"
        anchors.fill: parent
        color: Theme.highlightDimmerColor
    }

    Item {
        objectName: "loadProgress"
        anchors.fill: parent
        opacity: navigationBar.loading ? 1.0 : 0.0
        visible: navigationBar.loading || opacity > 0

        Behavior on opacity {
            FadeAnimation {}
        }

        Rectangle {
            objectName: "loadProgressFill"
            height: parent.height
            width: parent.width * navigationBar.loadProgress / 100
            gradient: Gradient {
                GradientStop {
                    position: 0.0
                    color: Theme.rgba(Theme.highlightBackgroundColor, Theme.opacityHigh)
                }
                GradientStop {
                    position: 1.0
                    color: Theme.rgba(Theme.highlightBackgroundColor, 0.0)
                }
            }

            Behavior on width {
                enabled: parent.opacity === 1.0
                SmoothedAnimation {
                    velocity: 480
                    duration: 200
                }
            }
        }
    }

    DragHandle {
        objectName: "barDragHandle"
        x: (navigationBar.width - width) / 2
        y: -height / 2
        active: gestureArea.pressed && !gestureArea.forwarding || gestureArea.dragging
    }

    Icon {
        id: backIcon

        objectName: "backButton"
        anchors {
            left: parent.left
            leftMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
        width: Theme.iconSizeMedium
        height: width
        opacity: navigationBar.expansion * (navigationBar.canGoBack ? 1.0 : Theme.opacityLow)
        visible: !navigationBar.editing && navigationBar.expansion > 0
        source: "image://theme/icon-m-back"
        highlighted: gestureArea.pressedRegion === "back"
    }

    Icon {
        id: menuIcon

        objectName: "menuButton"
        anchors {
            right: parent.right
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
        width: Theme.iconSizeMedium
        height: width
        opacity: navigationBar.expansion
        visible: opacity > 0
        source: "image://theme/icon-m-menu"
        highlighted: gestureArea.pressedRegion === "menu"
    }

    Icon {
        id: reloadIcon

        objectName: "reloadButton"
        anchors {
            right: menuIcon.left
            rightMargin: Theme.paddingLarge
            verticalCenter: parent.verticalCenter
        }
        width: Theme.iconSizeMedium
        height: width
        opacity: navigationBar.expansion * (navigationBar.view ? 1.0 : Theme.opacityLow)
        visible: !navigationBar.editing && opacity > 0
        source: navigationBar.loading ? "image://theme/icon-m-reset"
                                      : "image://theme/icon-m-refresh"
        highlighted: gestureArea.pressedRegion === "reload"
    }

    AddressLabel {
        id: addressRow

        objectName: "addressRow"
        anchors {
            horizontalCenter: parent.horizontalCenter
            verticalCenter: parent.verticalCenter
        }
        visible: !navigationBar.editing
        z: 1
        url: navigationBar.url
        tlsBroken: navigationBar.tlsBroken
        pressed: gestureArea.pressedRegion === "address"
        mediaState: navigationBar.mediaState
        muted: navigationBar.muted
        mutePressed: gestureArea.pressedRegion === "mute"
        maximumWidth: navigationBar.centredWidth
        fontSize: Theme.fontSizeSmall
                  + (Theme.fontSizeMedium - Theme.fontSizeSmall) * navigationBar.expansion
        iconSize: Theme.iconSizeSmall
                  + (Theme.iconSizeSmallPlus - Theme.iconSizeSmall) * navigationBar.expansion
    }

    AddressField {
        id: urlField

        x: navigationBar.fieldLeft
        width: navigationBar.fieldRight - navigationBar.fieldLeft
        height: parent.height
        z: 1
        visible: navigationBar.editing
        keepsFocus: navigationBar.paneUp
        EnterKey.onClicked: navigationBar.submit()
        onActiveFocusChanged: navigationBar.focusChanged(activeFocus)
    }

    Connections {
        target: Qt.inputMethod
        onVisibleChanged: navigationBar.keyboardVisibilityChanged(Qt.inputMethod.visible)
    }

    BarGesture {
        id: gestureArea

        objectName: "navigationBarGesture"
        bar: navigationBar
        reaching: !navigationBar.paneUp && navigationBar.view !== null
        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            topMargin: -reach
        }
    }
}
