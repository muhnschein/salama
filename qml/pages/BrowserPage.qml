// SPDX-License-Identifier: MPL-2.0
// Copyright (c) 2026 salama contributors
import QtQuick 2.6
import Sailfish.Silica 1.0
import Sailfish.WebView 1.0
import Sailfish.WebEngine 1.0
import Nemo.KeepAlive 1.2
import harbour.salama 1.0
import "../components"

WebViewPage {
    id: browserPage

    property Item currentView: null
    property Item currentLoader: null
    property NotificationCenter notifications: NotificationCenter { page: browserPage }
    property EnginePreferences preferences: EnginePreferences {}
    property SheetMaker browserMenu: SheetMaker { component: browserMenuComponent }
    property SheetMaker tabHistory: SheetMaker { component: tabHistoryComponent }
    property SheetMaker linkMenu: SheetMaker { component: linkMenuComponent }
    property PressPicture pressPicture: PressPicture {}
    readonly property bool linkPreviewShown: linkMenu.item !== null && linkMenu.item.previewShown

    readonly property bool pageFullscreen: currentView !== null && currentView.fullscreen.active
    property DisplayBlanking blanking: DisplayBlanking {
        objectName: "displayBlanking"
        preventBlanking: PageActivity.watching
    }

    property alias tabsOpen: deck.tabsOpen
    property alias dragging: deck.dragging
    property alias tabsOffset: deck.tabsOffset
    property alias fullHeight: deck.fullHeight
    property alias pullThreshold: deck.pullThreshold

    readonly property real barHeight: navigationBar.height
    readonly property real viewHeight: pageFullscreen
                                       ? fullHeight
                                       : fullHeight - banners.height
                                         - (navigationBar.compact || navigationBar.resizing
                                            ? navigationBar.slimHeight : barHeight)

    readonly property CutoutInsets cutout: CutoutInsets { view: browserPage.currentView }
    readonly property real cutoutHeight: cutout.height
    readonly property real cutoutInset: cutout.inset
    readonly property real pageCutoutInset: pageFullscreen ? 0 : cutout.pageInset

    readonly property bool barCompact: {
        if (!currentView || navigationBar.editing || findBar.active || Settings.fixedToolbar) {
            return false
        }
        return currentView.chrome === false
    }

    onPageFullscreenChanged: {
        if (pageFullscreen) {
            navigationBar.endEditing()
            findBar.close()
        }
    }

    objectName: "browserPage"
    allowedOrientations: Orientation.Portrait

    function openUrl(url) {
        if (url.length === 0) {
            return
        }
        if (currentView) {
            currentView.open(url)
        } else if (startPageLayer.active && currentLoader) {
            currentLoader.openFromStartPage(url)
        } else {
            TabModel.newTab(url)
        }
    }

    function updateCurrentView() {
        var loader = webViews.itemAt(TabModel.activeTabIndex)
        currentLoader = loader ? loader : null
        currentView = loader && loader.item ? loader.item : null
    }

    function ensureTab() {
        if (TabModel.count === 0) {
            TabModel.newTab("")
        }
    }

    readonly property bool canGoBack: currentView ? currentView.canGoBack === true
                                                    || currentLoader !== null
                                                    && currentLoader.startPageBehind : false
    readonly property bool loading: currentView ? currentView.loading === true : false

    function goBack() {
        if (currentView && currentView.canGoBack) {
            currentView.goBack()
        } else if (canGoBack) {
            currentLoader.backToStartPage()
        }
    }

    function askBackHistory() {
        if (currentView) {
            currentView.history.ask()
        }
    }

    function showBackHistory() {
        uncover()
        tabHistory.get().showFor(currentView.history.entries)
    }

    function reloadOrStop() {
        if (!currentView) {
            return
        }
        if (currentView.loading) {
            currentView.file.settled = true
            currentView.stop()
        } else {
            currentView.reload()
        }
    }

    function captureCurrent(sink) {
        if (currentView) {
            currentView.captureThumbnail(sink)
        } else {
            startPageLayer.capture(sink)
        }
    }

    function applicationStateChanged(state) {
        if (state !== Qt.ApplicationActive) {
            captureCurrent()
        }
        PageActivity.background = state !== Qt.ApplicationActive
    }

    function suspendPages() {
        for (var i = 0; i < webViews.count; ++i) {
            var loader = webViews.itemAt(i)
            if (loader && loader.item && !NotificationPermissions.isAllowed(String(loader.item.url))) {
                loader.item.suspend()
            }
        }
    }

    function trimMemory() {
        WebEngine.notifyObservers(EngineNotices.memoryPressureTopic,
                                  EngineNotices.heapMinimizePayload)
    }

    function uncover() {
        var sheets = [browserMenu, linkMenu, tabHistory]
        for (var i = 0; i < sheets.length; ++i) {
            if (sheets[i].item) {
                sheets[i].item.hide()
            }
        }
        navigationBar.endEditing()
        deck.settle(false)
    }

    function openOmnibar(forNewTab) {
        uncover()
        findBar.close()
        navigationBar.beginEditing(forNewTab)
    }

    function openChosen(url, inNewTab) {
        navigationBar.endEditing()
        if (inNewTab && url.length > 0) {
            captureCurrent()
            TabModel.newTab(url)
        } else {
            openUrl(url)
        }
    }

    function openDownload(downloadId, done) {
        navigationBar.endEditing()
        if (done) {
            Qt.openUrlExternally(DownloadModel.fileUrl(DownloadModel.rowOf(downloadId)))
        } else {
            pageStack.push(Qt.resolvedUrl("DownloadsPage.qml"))
        }
    }

    function touchPage(position, phase) {
        if (!currentView) {
            return
        }
        var at = currentView.mapFromItem(null, position.x, position.y)
        var touches = [Qt.point(at.x, at.y)]
        if (phase === "start") {
            currentView.forceActiveFocus()
            currentView.synthTouchBegin(touches)
        } else if (phase === "move") {
            currentView.synthTouchMove(touches)
        } else {
            currentView.synthTouchEnd(touches)
        }
    }

    function pageZoom() {
        return Settings.pageZoom(Theme.pixelRatio)
    }

    Connections {
        target: Qt.application
        onStateChanged: browserPage.applicationStateChanged(Qt.application.state)
    }

    Connections {
        target: PageActivity
        onAsleepChanged: {
            if (PageActivity.asleep) {
                browserPage.suspendPages()
            }
        }
    }

    Connections {
        target: WebEngine
        onRecvObserve: {
            PageActivity.observe(message, data)
            DownloadModel.observe(message, data)
            if (message === PageClipboard.readTopic) {
                WebEngine.notifyObservers(PageClipboard.textTopic, Clipboard.text)
            }
        }
    }

    Connections {
        target: DownloadModel
        onEngineRequest: WebEngine.notifyObservers(topic, data)
    }

    Timer {
        id: trimTimer

        objectName: "trimTimer"
        interval: 600000
        running: Qt.application.state !== Qt.ApplicationActive
        onTriggered: browserPage.trimMemory()
    }

    Component.onCompleted: {
        WebEngineSettings.pixelRatio = pageZoom()
        WebEngineSettings.downloadDir = DownloadModel.directory
        WebEngineSettings.useDownloadDir = true
        for (var i = 0; i < PageActivity.topics.length; ++i) {
            WebEngine.addObserver(PageActivity.topics[i])
        }
        WebEngine.addObserver(DownloadModel.topic)
        WebEngine.addObserver(PageClipboard.readTopic)
        ensureTab()
        updateCurrentView()
        browserMenu.make(deck.parent)
        tabHistory.make(deck.parent)
        linkMenu.make(deck.parent)
    }

    Connections {
        target: TabModel
        onActiveTabChanged: browserPage.updateCurrentView()
        onCountChanged: browserPage.ensureTab()
    }

    TabDeck {
        id: deck

        objectName: "tabDeck"
        width: parent.width
        pageHeight: browserPage.height
        onTabsOpenChanged: {
            if (tabsOpen) {
                navigationBar.endEditing()
                deck.forceActiveFocus()
            }
        }

        Rectangle {
            objectName: "cutoutBand"
            width: parent.width
            height: browserPage.pageCutoutInset
            color: browserPage.currentView
                   && browserPage.currentView.pageThemeColor.length > 0
                   ? browserPage.currentView.pageThemeColor : Theme.highlightDimmerColor
        }

        Item {
            id: viewArea

            objectName: "viewArea"
            anchors {
                left: parent.left
                right: parent.right
            }
            height: browserPage.viewHeight

            Repeater {
                id: webViews

                objectName: "webViews"
                model: TabModel
                delegate: TabViewLoader {
                    sourceComponent: webViewComponent
                    onItemChanged: browserPage.updateCurrentView()
                }
            }

            StartPageLayer {
                id: startPageLayer

                anchors {
                    fill: parent
                    topMargin: browserPage.pageCutoutInset
                }
                onOpenRequested: browserPage.openUrl(url)
            }
        }

        NavigationBar {
            id: navigationBar

            objectName: "navigationBar"
            width: parent.width
            y: (editing || findBar.active ? browserPage.height : browserPage.fullHeight) - height
            visible: !browserPage.pageFullscreen

            view: browserPage.currentView
            canGoBack: browserPage.canGoBack
            holdsBack: !!browserPage.currentView
                       && browserPage.currentView.history.entries.length > 0
            compact: browserPage.barCompact
            onAccepted: browserPage.openChosen(omnibar.enter(text), inNewTab)
            onBack: browserPage.goBack()
            onBackPressed: browserPage.askBackHistory()
            onBackHeld: browserPage.showBackHistory()
            onReloadOrStop: browserPage.reloadOrStop()
            onShowMenu: browserMenu.get().show()
            onDragArmed: {
                pressPicture.arm()
                browserPage.captureCurrent(function (id, image) { pressPicture.take(id, image) })
                deck.prime()
            }
            onDragDisarmed: {
                pressPicture.drop()
                deck.unprime()
            }
            onDragStarted: {
                pressPicture.keep()
                deck.beginDrag()
            }
            onDragMoved: deck.dragTo(distance)
            onDragFinished: deck.settle(distance > deck.pullThreshold)
            onPageTouchStarted: browserPage.touchPage(position, "start")
            onPageTouchMoved: browserPage.touchPage(position, "move")
            onPageTouchEnded: browserPage.touchPage(position, "end")
        }

        BarBanners {
            id: banners

            width: parent.width
            y: navigationBar.y - height
            allowed: !navigationBar.editing && !findBar.active && !browserPage.tabsOpen
                     && !browserPage.dragging && !browserPage.pageFullscreen
        }

        DownloadNotice {}

        FullscreenCloseButton {
            x: Theme.paddingLarge
            y: browserPage.cutoutHeight + Theme.paddingLarge
            view: browserPage.currentView
            fullscreen: browserPage.pageFullscreen
        }

        FindBar {
            id: findBar

            anchors.fill: navigationBar
            view: browserPage.currentView
        }

        OmnibarView {
            id: omnibar

            width: parent.width
            y: browserPage.cutoutInset
            height: navigationBar.y - y
            active: navigationBar.paneUp
            text: navigationBar.typedText
            forNewTab: navigationBar.forNewTab
            onGoRequested: browserPage.openChosen(url, forNewTab)
            onSearchRequested: browserPage.openChosen(url, forNewTab)
            onUrlChosen: browserPage.openChosen(url, forNewTab)
            onTabChosen: {
                navigationBar.endEditing()
                TabModel.activateTabById(tabId)
            }
            onDownloadChosen: browserPage.openDownload(downloadId, done)
            onDismissed: navigationBar.endEditing()
        }

        grid: TabsView {
            id: tabsView

            anchors.fill: parent
            cutoutHeight: browserPage.cutoutInset
            visible: deck.tabsOffset > 0 || deck.primed
            onPullStarted: deck.beginDrag()
            onPulled: deck.dragTo(deck.fullHeight - distance)
            onPullFinished: deck.settle(distance <= deck.pullThreshold)
            onTabActivated: deck.settle(false)
        }
    }

    Component {
        id: browserMenuComponent

        BrowserMenu {
            view: browserPage.currentView
            onFindRequested: findBar.open()
        }
    }

    Component {
        id: tabHistoryComponent

        TabHistoryPanel {
            onEntryChosen: {
                if (browserPage.currentView) {
                    browserPage.currentView.history.go(entry)
                }
            }
        }
    }

    Component {
        id: linkMenuComponent

        LinkMenu {
            id: linkSheet

            topInset: browserPage.pageCutoutInset
            previewView: Component { WebView { objectName: "linkPreviewView"; url: linkSheet.target.link } }
            onOpenRequested: browserPage.openChosen(url, inNewTab)
            onOpenedBehind: banners.tabOpened(tabId, title)
        }
    }

    Component {
        id: webViewComponent

        WebView {
            id: webView

            objectName: "webView"
            y: browserPage.pageCutoutInset
            width: viewArea.width
            height: viewArea.height - y
            active: isCurrent && !PageActivity.asleep && !browserPage.linkPreviewShown
                    && (browserPage.status === PageStatus.Active
                        || browserPage.status === PageStatus.Deactivating)
            visible: !browserPage.linkPreviewShown
            downloadsEnabled: true
            desktopMode: desktopVersion && initialized

            property ViewChrome viewChrome: ViewChrome {
                view: webView
                cutoutInset: browserPage.pageCutoutInset
            }

            property string pageThemeColor: ""

            function fetchThemeColor() {
                pageScript.run(EngineMessages.themeColorScript, function (value) {
                    webView.pageThemeColor = EngineMessages.themeColor(value)
                }, function () {
                    webView.pageThemeColor = ""
                })
            }

            property bool suspended: false

            function suspend() {
                suspended = true
                refreshes.hold()
                suspendView()
            }

            function resume() {
                if (suspended) {
                    suspended = false
                    resumeView()
                    refreshes.release()
                }
            }

            onActiveChanged: {
                if (active) {
                    resume()
                }
            }

            function captureThumbnail(sink) {
                if (!isCurrent) {
                    return
                }
                var id = tabId
                grabToImage(function (result) {
                    if (sink) {
                        sink(id, result.image)
                    } else {
                        TabModel.storeThumbnail(id, result.image)
                    }
                }, Qt.size(width / 2, height / 2))
            }

            property PageScript pageScript: PageScript { view: webView }
            property PageFetch fetch: PageFetch { view: webView }
            property ReaderMode reader: ReaderMode { view: webView }
            property PageIdentity identity: PageIdentity { view: webView; pageTabId: tabId }
            property PageFile file: PageFile { view: webView; onBroughtOnlyFile: startPageBehind ? backToStartPage() : TabModel.leaveTab(tabId) }
            property PageMediaLink media: PageMediaLink { view: webView; pageTabId: tabId }
            property PageNotificationLink notices: PageNotificationLink { view: webView; pageTabId: tabId }
            property PageViewport viewport: PageViewport { view: webView }
            property PageSearchLink searches: PageSearchLink { view: webView }
            property PageHistoryLink history: PageHistoryLink { view: webView }
            property PageRefreshes refreshes: PageRefreshes { view: webView }
            property PageFullscreen fullscreen: PageFullscreen { view: webView }
            property PageClipboardLink clipboard: PageClipboardLink { view: webView; pageTabId: tabId; center: browserPage.notifications }
            property PageNewTabLink newTabs: PageNewTabLink { view: webView; onRequested: if (isCurrent) browserPage.openChosen(address, true) }
            property PageLinkMenu links: PageLinkMenu { view: webView; onRequested: if (isCurrent) linkMenu.get().openFor(target, webView) }

            property bool requesting: false
            property bool initialized: false

            function open(address) {
                requesting = true
                url = address
                requesting = false
            }

            onUrlChanged: {
                if (requesting) {
                    TabModel.request(tabId, reader.follow(url))
                } else {
                    TabModel.updateUrl(tabId, reader.follow(url), !loading && !identity.failed)
                    identity.forgetOldTitle()
                }
            }
            onLoadingChanged: {
                if (suspended && PageActivity.asleep) {
                    refreshes.hold()
                    suspendView()
                }
                if (loading) {
                    chrome = true
                    pageThemeColor = ""
                } else {
                    fetchThemeColor()
                    captureThumbnail()
                }
            }
            Component.onCompleted: {
                addMessageListener(EngineMessages.findResultMessage)
                if (!desktopVersion) {
                    open(initialUrl)
                }
            }
            onViewInitialized: {
                initialized = true
                if (String(url).length === 0) {
                    open(initialUrl)
                }
            }
        }
    }
}
