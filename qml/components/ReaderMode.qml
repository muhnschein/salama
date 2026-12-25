// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0
import harbour.salama 1.0

QtObject {
    id: reader

    property Item view: null

    property string source: ""
    readonly property bool active: source.length > 0
    property bool readerable: false
    property bool busy: false
    property bool asked: false
    property bool leaving: false

    readonly property var ambience: ({
        "primaryColor": Theme.primaryColor,
        "secondaryColor": Theme.secondaryColor,
        "highlightColor": Theme.highlightColor,
        "secondaryHighlightColor": Theme.secondaryHighlightColor,
        "highlightBackgroundColor": Theme.highlightBackgroundColor,
        "highlightDimmerColor": Theme.highlightDimmerColor,
        "overlayBackgroundColor": Theme.overlayBackgroundColor,
        "fontFamily": Theme.fontFamily,
        "fontFamilyHeading": Theme.fontFamilyHeading
    })

    onAmbienceChanged: restyle()

    function follow(url) {
        source = Reader.sourceUrl(url)
        readerable = false
        busy = false
        asked = false
        leaving = false
        return active ? source : String(url)
    }

    function ask() {
        if (asked) {
            return
        }
        asked = true
        if (view && !view.loading) {
            check()
        }
    }

    function check() {
        var url = view ? String(view.url) : ""
        if (active || !Reader.checksUrl(url)) {
            return
        }
        view.pageScript.run(Reader.readerableScript, function (answer) {
            if (String(view.url) === url) {
                readerable = Reader.readerable(answer)
            }
        })
    }

    function toggle() {
        if (active) {
            close()
        } else {
            open()
        }
    }

    function open() {
        if (!view || busy || active) {
            return
        }
        var url = String(view.url)
        busy = true
        view.pageScript.run(Reader.articleScript, function (article) {
            busy = false
            if (String(view.url) !== url) {
                return
            }
            var html = Reader.page(article, url, TabModel.activeTitle, TabModel.activeFavicon,
                                   ambience)
            if (html.length > 0) {
                view.loadHtml(html)
            } else {
                readerable = false
            }
        }, function () {
            busy = false
            readerable = false
        })
    }

    function close() {
        if (!active) {
            return
        }
        if (view.canGoBack) {
            leaving = true
            view.history.ask()
        } else {
            view.open(source)
        }
    }

    function leaveThrough(entries) {
        if (!leaving) {
            return
        }
        leaving = false
        for (var i = 0; i < entries.length; ++i) {
            if (entries[i].address === entries[i].url) {
                view.history.go(entries[i])
                return
            }
        }
        view.open(source)
    }

    function restyle() {
        if (!active || !view) {
            return
        }
        view.pageScript.run(Reader.styleScript(ambience), function () {
            view.fetchThemeColor()
        })
    }

    property Connections history: Connections {
        target: reader.view ? reader.view.history : null
        onAnswered: reader.leaveThrough(reader.view.history.entries)
    }

    property Connections settings: Connections {
        target: Reader
        onStyleChanged: reader.restyle()
    }

    property Connections loads: Connections {
        target: reader.view
        onLoadingChanged: {
            if (!reader.view.loading && reader.asked) {
                reader.check()
            }
        }
    }
}
