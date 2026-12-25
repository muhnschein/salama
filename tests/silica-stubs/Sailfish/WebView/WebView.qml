import QtQuick 2.6
import Sailfish.Silica 1.0
import Sailfish.WebEngine 1.0

Item {
    id: webView

    property url url
    property string title
    property bool loading: false
    property int loadProgress: 0
    property bool canGoBack: false
    property bool canGoForward: false
    property bool active: false
    property bool privateMode: false
    property bool desktopMode: false
    property bool downloadsEnabled: false
    property bool domContentLoaded: false
    property string httpUserAgent
    property var popupProvider: QtObject {
        property var contextMenu: ({ "type": "item", "component": "ContextMenu.qml" })
    }
    property real footerMargin: 0
    property bool chrome: true
    property bool chromeGestureEnabled: true
    property real chromeGestureThreshold: 0
    property real cutoutSafeAreaTop: 90
    property real safeAreaTop: cutoutSafeAreaTop
    property real safeAreaRight: 0
    property real safeAreaBottom: 0
    property real safeAreaLeft: 0
    property bool hasThemeColor: false
    property color themeColor: "black"
    property QtObject security: QtObject {
        property bool validState: true
        readonly property bool allGood: isSecure && !isBroken && !domainMismatch
                                        && !notValidAtThisTime && !untrusted && !usesWeakCrypto
                                        && !loadedMixedActiveContent && !loadedMixedDisplayContent
                                        && subjectDisplayName.length > 0
        property bool isSecure: true
        property bool isBroken: false
        property bool domainMismatch: false
        property bool notValidAtThisTime: false
        property bool untrusted: false
        property bool usesWeakCrypto: false
        property bool loadedMixedActiveContent: false
        property bool loadedMixedDisplayContent: false
        property bool blockedTrackingContent: false
        property string subjectDisplayName: ""
        property string issuerDisplayName: ""
        property var serverCertDetails: ({})
        property var expiryDate: null
        property int protocolVersion: -1
        property string cipherName: ""
    }

    property var calls: []
    property var events: []
    property string lastScript
    property var scripts: []
    property var activeWhenRun: []
    property var scriptResult: ""
    property var answer: null
    property bool scriptFails: false
    property var siteIcon: null
    property var fetched: ({})
    property string lastGrabPath: ""
    property var lastGrabSize
    property int grabCount: 0
    property bool grabFails: false
    property bool grabSaveFails: false

    signal linkClicked(string url)
    signal viewInitialized()
    signal handleSingleTap(point point)
    signal recvAsyncMessage(string message, var data)
    signal aboutToOpenPopup(var topic, var data)

    function record(name) {
        var list = calls
        list.push(name)
        calls = list
        log(name)
    }

    function log(name) {
        var list = events
        list.push(name)
        events = list
    }

    function goBack() {
        record("goBack")
    }

    function goForward() {
        record("goForward")
    }

    function reload() {
        record("reload")
    }

    function stop() {
        record("stop")
    }

    function load(target, fromExternal) {
        record("load")
        url = target
    }

    property string location

    function locate(address) {
        location = String(address)
        if (String(url) === location) {
            urlChanged()
        } else {
            url = address
        }
    }

    function resolve() {
        if (String(url) !== location && WebEngine.files.indexOf(String(url)) < 0) {
            location = String(url).replace(/^(https?:\/\/[^\/?#]+)(?=[?#]|$)/, "$1/")
            if (String(url) === location) {
                urlChanged()
            } else {
                url = location
            }
        }
    }

    onUrlChanged: {
        if (String(url) !== location) {
            Qt.callLater(resolve)
        }
    }

    property string lastHtml

    function loadHtml(html, baseUrl) {
        record("loadHtml")
        lastHtml = html
        url = "data:text/html;charset=utf-8," + encodeURIComponent(html)
    }

    property var messages: []
    property var messageListeners: []

    function sendAsyncMessage(name, data) {
        if (name === "salama:page-script") {
            runPageScript(data)
            return
        }
        var list = messages
        list.push({ "name": name, "data": data })
        messages = list
        log(name + " " + JSON.stringify(data))
        if (name === "salama:site-icon" && siteIcon) {
            recvAsyncMessage("salama:site-icon-answer", { "address": siteIcon.address })
        } else if (name === "salama:site-icon-fetch" && siteIcon.image !== undefined) {
            recvAsyncMessage("salama:site-icon-answer", siteIcon)
        } else if (name === "salama:fetch" && fetched[data.address] !== undefined) {
            recvAsyncMessage("salama:fetch-answer",
                             { "id": data.id, "data": fetched[data.address] })
        }
    }

    function addMessageListener(name) {
        var list = messageListeners
        list.push(name)
        messageListeners = list
    }

    property var frameScripts: []

    function loadFrameScript(name) {
        var list = frameScripts
        list.push(name)
        frameScripts = list
    }

    property var touches: []

    function touch(phase, points) {
        var list = touches
        list.push({ "phase": phase, "x": points[0].x, "y": points[0].y })
        touches = list
    }

    function synthTouchBegin(points) {
        touch("begin", points)
    }

    function synthTouchMove(points) {
        touch("move", points)
    }

    function synthTouchEnd(points) {
        touch("end", points)
    }

    function suspendView() {
        record("suspendView")
    }

    function resumeView() {
        record("resumeView")
    }

    function grabToImage(callback, targetSize) {
        grabCount += 1
        lastGrabSize = targetSize
        if (grabFails) {
            return false
        }
        callback({
                     "image": GrabStub.image(webView.grabSaveFails ? 0 : targetSize.width,
                                             webView.grabSaveFails ? 0 : targetSize.height),
                     "url": "image://grab/" + grabCount,
                     "saveToFile": function (path) {
                         webView.lastGrabPath = path
                         return !webView.grabSaveFails
                     }
                 })
        return true
    }

    property bool holdsScripts: false
    property var held: []
    property var said: []

    function answerHeld(index) {
        answerPageScript(held.splice(index, 1)[0])
    }

    function runPageScript(asked) {
        lastScript = asked.script
        var list = scripts
        list.push(asked.script)
        scripts = list
        var states = activeWhenRun
        states.push(active)
        activeWhenRun = states
        if (holdsScripts) {
            held.push(asked)
        } else {
            answerPageScript(asked)
        }
    }

    function answerPageScript(asked) {
        var reply = { "id": asked.id }
        if (scriptFails) {
            reply.error = "stub failure"
        } else {
            reply.result = JSON.stringify([answer ? answer(asked.script) : scriptResult])
        }
        recvAsyncMessage("salama:page-script-result", reply)
    }

    Component.onCompleted: {
        if (!WebEngine.viewsWait) {
            viewInitialized()
        }
    }
}
