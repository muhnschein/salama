// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0
import Sailfish.Share 1.0
import harbour.salama 1.0

DockedPanel {
    id: menu

    property var target: ({
                              "link": "",
                              "kind": "",
                              "scheme": "",
                              "title": "",
                              "image": "",
                              "contentType": "",
                              "address": ""
                          })
    property string picture
    property Item view: null
    property Component previewView
    property real topInset: 0

    readonly property bool hasLink: target.link.length > 0
    readonly property bool opensPage: target.kind === "page"
    readonly property bool forApp: target.kind === "app"
    readonly property bool hasImage: target.image.length > 0

    property bool bringsFile: false
    readonly property bool previewOffered: opensPage && !hasImage && !bringsFile
                                           && TabModel.activeMediaState !== TabModel.MediaPlaying
    readonly property bool previewWanted: open && previewOffered && Settings.linkPreview
                                          && view !== null
    property var pageStill: null
    readonly property bool previewShown: previewWanted && pageStill !== null

    readonly property real pull: 2 * sheet.overscroll
    readonly property real closeDistance: Math.min(height / 3, Theme.itemSizeLarge)

    signal openRequested(string url, bool inNewTab)
    signal openedBehind(int tabId, string title)

    objectName: "linkMenu"
    width: parent.width
    height: content.height
    dock: Dock.Bottom
    z: 2

    function openFor(pressed, page) {
        pageStill = null
        bringsFile = false
        if (pressed.image !== target.image) {
            picture = ""
        }
        target = pressed
        view = page
        if (pressed.image.length > 0 && picture.length === 0) {
            page.fetch.seenPicture(pressed.image, Screen.width * Screen.height, function (fetched) {
                if (menu.target.image === pressed.image) {
                    menu.picture = fetched
                }
            })
        }
        show()
    }

    function appIcon(scheme) {
        if (scheme === "mailto") {
            return "image://theme/icon-m-mail"
        }
        if (scheme === "tel") {
            return "image://theme/icon-m-call"
        }
        if (scheme === "sms") {
            return "image://theme/icon-m-sms"
        }
        return scheme === "geo" ? "image://theme/icon-m-location" : ""
    }

    function appAction(scheme) {
        if (scheme === "mailto") {
            //: The link sheet's action for an email address: the mail app, writing to it
            return qsTr("Write email")
        }
        if (scheme === "tel") {
            //: The link sheet's action for a phone number
            return qsTr("Call")
        }
        if (scheme === "sms") {
            //: The link sheet's action for a phone number to text
            return qsTr("Send message")
        }
        //: The link sheet's action for a place: the maps app, showing it
        return qsTr("Show on map")
    }

    function openBehind() {
        hide()
        var title = target.title.length > 0 ? target.title : target.address
        var tabId = TabModel.newTabBehind(target.link, target.title)
        if (tabId > 0) {
            openedBehind(tabId, title)
        }
    }

    function share() {
        hide()
        shareAction.resources = [{
                                     "type": "text/x-url",
                                     "linkTitle": target.title,
                                     "status": target.link
                                 }]
        shareAction.trigger()
    }

    function save(url, contentType) {
        hide()
        DownloadModel.save(url, contentType)
    }

    function copy(text, said) {
        hide()
        Clipboard.text = text
        copiedNotice.text = said
        copiedNotice.show()
    }

    function copyPressed() {
        if (forApp) {
            //: Shown for a moment once the link sheet has put an email address, a phone
            //: number or a place on the clipboard
            copy(target.address, qsTr("Copied"))
        } else if (hasLink) {
            //: Shown for a moment once the link sheet has put a link on the clipboard
            copy(target.link, qsTr("Link copied"))
        } else {
            copy(target.image, imageCopied())
        }
    }

    function imageCopied() {
        //: Shown for a moment once the link sheet has put a picture's address on the clipboard
        return qsTr("Image link copied")
    }

    function takeStill() {
        var page = view
        page.grabToImage(function (result) {
            if (menu.previewWanted && menu.view === page) {
                var at = page.mapToItem(overlay, 0, 0)
                overlay.stillRect = Qt.rect(at.x, at.y, page.width, page.height)
                menu.pageStill = result
            }
        }, Qt.size(page.width, page.height))
    }

    onPreviewWantedChanged: {
        if (previewWanted) {
            takeStill()
        } else {
            pageStill = null
        }
    }

    onPullChanged: {
        if (open) {
            y = parent.height - height + pull
        }
    }

    Connections {
        target: TabModel
        onActiveTabChanged: menu.hide()
    }

    Connections {
        target: DownloadModel
        onRefused: menu.bringsFile = true
    }

    LinkMenuOverlay {
        id: overlay

        parent: menu.parent
        anchors.fill: parent
        z: menu.z - 2
        pictureZ: menu.z + 1
        shown: menu.open
        roomTop: menu.topInset
        roomBottom: parent.height - menu.height
        still: menu.pageStill
        stillShown: menu.previewShown
        picture: menu.picture
    }

    ShareAction {
        id: shareAction

        objectName: "linkShareAction"
        mimeType: "text/x-url"
    }

    SheetBackground {
        anchors.fill: parent
        headHeight: headGap.y + headGap.height / 2
    }

    Notice {
        id: copiedNotice

        objectName: "linkCopiedNotice"
        duration: Notice.Short
        verticalOffset: -Theme.itemSizeLarge
    }

    SheetShade {
        objectName: "linkMenuDim"
        edgeOf: menu
        strength: menu.hasImage ? Theme.opacityOverlay : Theme.opacityHigh
        reach: overlay.pictureShown ? Math.max(0, menu.y - overlay.pictureTop) : 0
    }

    SheetGrip {
        objectName: "linkMenuDragHandle"
        edgeOf: menu
    }

    SheetFlickable {
        id: sheet

        objectName: "linkMenuSheet"
        width: parent.width
        height: parent.height
        contentHeight: content.height
        onDragEnded: {
            if (menu.pull > menu.closeDistance) {
                menu.hide()
            }
        }

        Column {
            id: content

            width: parent.width
            topPadding: Theme.paddingMedium
            bottomPadding: Theme.paddingMedium

            LinkMenuHeader {
                width: parent.width
                target: menu.target
                picture: menu.picture
                appIcon: menu.forApp ? menu.appIcon(menu.target.scheme) : ""
                onCopyRequested: menu.copyPressed()
            }

            LinkPreview {
                width: parent.width
                offered: menu.previewOffered
                shown: menu.previewShown
                pageView: menu.previewView
                frameHeight: Math.round(menu.parent.height / 3)
                onOpenRequested: {
                    menu.hide()
                    menu.openRequested(menu.target.link, false)
                }
            }

            Item {
                id: headGap

                objectName: "linkHeadGap"
                width: parent.width
                height: Theme.paddingMedium
            }

            LinkActions {
                objectName: "linkActions"
                width: parent.width
                sheet: menu
            }
        }
    }
}
