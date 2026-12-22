import QtQuick
import QtWebEngine

Item {
    id: pane

    property var windowRef: null
    readonly property url currentUrl: view.url

    function navigateTo(targetUrl) {
        backend.clearLoadError()
        view.url = targetUrl
    }

    function goBack() {
        if (view.canGoBack) {
            backend.clearLoadError()
            view.goBack()
        }
    }

    function goForward() {
        if (view.canGoForward) {
            backend.clearLoadError()
            view.goForward()
        }
    }

    function reloadOrStop() {
        if (view.loading) {
            view.stop()
        } else {
            backend.clearLoadError()
            view.reload()
        }
    }

    function findText(query, backwards) {
        if (backwards)
            view.findText(query, WebEngineView.FindBackward)
        else
            view.findText(query)
    }

    function clearFind() {
        view.findText("")
    }

    function focusPage() {
        view.forceActiveFocus()
    }

    function applyThemeBridge() {
        const script = backend.themeStyleScript(
            theme.background,
            theme.foreground,
            theme.accent,
            theme.colors.selection,
            theme.light,
            backend.syncColorScheme
        )
        view.runJavaScript(script)
    }

    function applyAdBlock() {
        view.runJavaScript(backend.adBlockScript(backend.adBlockEnabled))
    }

    WebEngineView {
        id: view
        anchors.fill: parent
        profile: webProfile
        backgroundColor: theme.background
        zoomFactor: backend.zoomFactor
        url: backend.initialUrl

        settings.autoLoadImages: true
        settings.javascriptEnabled: true
        settings.localStorageEnabled: true
        settings.pluginsEnabled: false
        settings.fullScreenSupportEnabled: true
        settings.scrollAnimatorEnabled: true
        settings.forceDarkMode: false
        settings.errorPageEnabled: false

        onUrlChanged: {
            backend.reportUrl(url)
            if (!loading) {
                pane.applyThemeBridge()
                pane.applyAdBlock()
            }
        }
        onTitleChanged: backend.reportTitle(title)
        onCanGoBackChanged: backend.setCanGoBack(canGoBack)
        onCanGoForwardChanged: backend.setCanGoForward(canGoForward)
        onLoadProgressChanged: backend.setLoadProgress(loadProgress)

        onLoadingChanged: function(loadRequest) {
            if (loadRequest.status === WebEngineView.LoadStartedStatus) {
                backend.setLoading(true)
                backend.clearLoadError()
            } else if (loadRequest.status === WebEngineView.LoadSucceededStatus) {
                backend.setLoading(false)
                backend.clearLoadError()
                pane.applyThemeBridge()
                pane.applyAdBlock()
            } else if (loadRequest.status === WebEngineView.LoadFailedStatus) {
                backend.setLoading(false)
                const msg = loadRequest.errorString && loadRequest.errorString.length > 0
                    ? loadRequest.errorString
                    : qsTr("Could not load %1").arg(loadRequest.url.toString())
                backend.reportLoadError(msg)
            } else if (loadRequest.status === WebEngineView.LoadStoppedStatus) {
                backend.setLoading(false)
            }
        }

        onNavigationRequested: function(request) {
            if (!backend.isAllowedNavigation(request.url)) {
                request.reject()
                return
            }
            if (request.isMainFrame && request.navigationType === WebEngineView.LinkClickedNavigation
                && backend.isExternalHost(request.url)) {
                request.reject()
                backend.openUrlExternally(request.url)
                return
            }
            request.accept()
        }

        onNewWindowRequested: function(request) {
            if (!backend.isAllowedNavigation(request.requestedUrl))
                return
            if (backend.isExternalHost(request.requestedUrl)) {
                backend.openUrlExternally(request.requestedUrl)
            } else {
                request.openIn(view)
            }
        }

        onFullScreenRequested: function(request) {
            request.accept()
            if (pane.windowRef)
                pane.windowRef.setWebFullscreen(request.toggleOn)
        }
    }

    Connections {
        target: theme
        function onChanged() {
            pane.applyThemeBridge()
        }
    }

    Connections {
        target: backend
        function onSyncColorSchemeChanged() {
            pane.applyThemeBridge()
        }
        function onAdBlockEnabledChanged() {
            pane.applyAdBlock()
        }
    }
}
