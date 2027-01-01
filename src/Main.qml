import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1280
    height: 820
    minimumWidth: 680
    minimumHeight: 480
    visible: true
    title: backend.pageTitle.length > 0
        ? "%1 — PoE 2 Mobalytics".arg(backend.pageTitle)
        : "PoE 2 Mobalytics"
    color: theme.background

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft
    readonly property int baseFontSize: theme.textSize
    readonly property var webView: webLoader.item
    readonly property color surfaceColor: theme.colors.lighter_background || theme.background
    readonly property color borderColor: theme.colors.selection || theme.colors.muted || theme.foreground
    readonly property color mutedText: theme.colors.light_foreground || theme.colors.muted || theme.foreground
    property bool bookmarksOpen: false
    property bool findBarOpen: false
    property bool isFullscreen: false
    property bool toolbarBeforeFullscreen: true

    function setWebFullscreen(enabled) {
        if (enabled === win.isFullscreen)
            return
        if (enabled) {
            win.toolbarBeforeFullscreen = backend.toolbarVisible
            backend.setToolbarVisible(false)
            win.showFullScreen()
            win.isFullscreen = true
        } else {
            win.showNormal()
            win.isFullscreen = false
            backend.setToolbarVisible(win.toolbarBeforeFullscreen)
        }
    }

    function navigateInput(raw) {
        const target = backend.normalizeUrl(raw)
        if (!target.toString().length) {
            backend.reportInvalidAddressError()
            return
        }
        backend.clearLoadError()
        backend.reportUrl(target)
        if (win.webView) {
            win.webView.navigateTo(target)
            win.webView.focusPage()
        }
        addressBar.text = backend.currentUrl
        addressBar.focus = false
    }

    function openBookmark(urlString) {
        win.bookmarksOpen = false
        win.navigateInput(urlString)
    }

    function focusAddressBar() {
        if (!backend.toolbarVisible)
            backend.setToolbarVisible(true)
        addressBar.text = backend.currentUrl
        addressBar.forceActiveFocus()
        addressBar.selectAll()
    }

    function toggleFindBar() {
        win.findBarOpen = !win.findBarOpen
        if (win.findBarOpen) {
            findField.forceActiveFocus()
            findField.selectAll()
        } else {
            if (win.webView) {
                win.webView.clearFind()
                win.webView.focusPage()
            }
        }
    }

    function handleEscape() {
        if (helpPopup.opened) {
            helpPopup.close()
        } else if (win.bookmarksOpen) {
            win.bookmarksOpen = false
        } else if (win.findBarOpen) {
            win.toggleFindBar()
        } else if (addressBar.activeFocus) {
            addressBar.text = backend.currentUrl
            if (win.webView)
                win.webView.focusPage()
        } else if (win.isFullscreen) {
            win.setWebFullscreen(false)
        }
    }

    Shortcut { sequence: "Ctrl+L"; onActivated: win.focusAddressBar() }
    Shortcut { sequence: "Ctrl+R"; onActivated: if (win.webView) win.webView.reloadOrStop() }
    Shortcut { sequence: "F5"; onActivated: if (win.webView) win.webView.reloadOrStop() }
    Shortcut { sequence: "Alt+Left"; onActivated: if (win.webView) win.webView.goBack() }
    Shortcut { sequence: "Alt+Right"; onActivated: if (win.webView) win.webView.goForward() }
    Shortcut { sequence: "Alt+Home"; onActivated: win.navigateInput(backend.homeUrl) }
    Shortcut { sequence: "Ctrl+F"; onActivated: win.toggleFindBar() }
    Shortcut { sequence: "Ctrl+D"; onActivated: backend.toggleBookmark() }
    Shortcut { sequence: "Ctrl+Shift+B"; onActivated: win.bookmarksOpen = !win.bookmarksOpen }
    Shortcut { sequence: "Ctrl+B"; onActivated: backend.toggleToolbar() }
    Shortcut { sequence: "Ctrl++"; onActivated: backend.zoomIn() }
    Shortcut { sequence: "Ctrl+="; onActivated: backend.zoomIn() }
    Shortcut { sequence: "Ctrl+-"; onActivated: backend.zoomOut() }
    Shortcut { sequence: "Ctrl+0"; onActivated: backend.zoomReset() }
    Shortcut { sequence: "Ctrl+Shift+T"; onActivated: backend.toggleSyncColorScheme() }
    Shortcut { sequence: "Ctrl+Shift+A"; onActivated: backend.toggleAdBlock() }
    Shortcut { sequence: "Ctrl+Shift+O"; onActivated: backend.openCurrentInBrowser() }
    Shortcut { sequence: "Ctrl+Shift+C"; onActivated: backend.copyCurrentUrl() }
    Shortcut { sequence: "F11"; onActivated: win.setWebFullscreen(!win.isFullscreen) }
    Shortcut { sequence: "F1"; onActivated: helpPopup.opened ? helpPopup.close() : helpPopup.open() }
    Shortcut { sequence: "Ctrl+?"; onActivated: helpPopup.opened ? helpPopup.close() : helpPopup.open() }
    Shortcut {
        sequence: "Escape"
        enabled: helpPopup.opened || win.bookmarksOpen || win.findBarOpen || addressBar.activeFocus || win.isFullscreen
        onActivated: win.handleEscape()
    }
    Shortcut { sequence: "Ctrl+Q"; onActivated: Qt.quit() }
    Shortcut { sequence: "Ctrl+W"; onActivated: Qt.quit() }

    Connections {
        target: backend
        function onCurrentUrlChanged() {
            if (!addressBar.activeFocus)
                addressBar.text = backend.currentUrl
        }
    }

    Item {
        id: root
        anchors.fill: parent
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            // Native Omarchy navigation bar, hidden cleanly in zen/fullscreen mode.
            Rectangle {
                id: toolbar
                objectName: "toolbar"
                Layout.fillWidth: true
                Layout.preferredHeight: backend.toolbarVisible ? Math.max(42, win.baseFontSize * 2 + 16) : 0
                visible: backend.toolbarVisible
                color: win.surfaceColor

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    spacing: 4

                    ToolButton {
                        id: backButton
                        objectName: "backButton"
                        Layout.preferredWidth: 34
                        Layout.preferredHeight: 32
                        enabled: backend.canGoBack
                        text: win.rightToLeft ? "\u2192" : "\u2190"
                        font.pixelSize: win.baseFontSize + 2
                        focusPolicy: Qt.NoFocus
                        Material.roundedScale: theme.radius
                        ToolTip.visible: hovered
                        ToolTip.delay: 450
                        ToolTip.text: qsTr("Back")
                        onClicked: if (win.webView) win.webView.goBack()
                    }

                    ToolButton {
                        id: forwardButton
                        objectName: "forwardButton"
                        Layout.preferredWidth: 34
                        Layout.preferredHeight: 32
                        enabled: backend.canGoForward
                        text: win.rightToLeft ? "\u2190" : "\u2192"
                        font.pixelSize: win.baseFontSize + 2
                        focusPolicy: Qt.NoFocus
                        Material.roundedScale: theme.radius
                        ToolTip.visible: hovered
                        ToolTip.delay: 450
                        ToolTip.text: qsTr("Forward")
                        onClicked: if (win.webView) win.webView.goForward()
                    }

                    ToolButton {
                        id: reloadButton
                        objectName: "reloadButton"
                        Layout.preferredWidth: 34
                        Layout.preferredHeight: 32
                        text: backend.loading ? "\u2715" : "\u21bb"
                        font.pixelSize: win.baseFontSize + 1
                        focusPolicy: Qt.NoFocus
                        Material.roundedScale: theme.radius
                        ToolTip.visible: hovered
                        ToolTip.delay: 450
                        ToolTip.text: backend.loading ? qsTr("Stop") : qsTr("Reload")
                        onClicked: if (win.webView) win.webView.reloadOrStop()
                    }

                    ToolButton {
                        id: homeButton
                        objectName: "homeButton"
                        Layout.preferredWidth: 34
                        Layout.preferredHeight: 32
                        text: "\u2302"
                        font.pixelSize: win.baseFontSize + 2
                        focusPolicy: Qt.NoFocus
                        Material.roundedScale: theme.radius
                        ToolTip.visible: hovered
                        ToolTip.delay: 450
                        ToolTip.text: qsTr("PoE 2 Home")
                        onClicked: win.navigateInput(backend.homeUrl)
                    }

                    // Address input framed cleanly to match the Omarchy palette and rounding.
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.max(30, win.baseFontSize + 18)
                        Layout.leftMargin: 4
                        Layout.rightMargin: 4
                        color: theme.background
                        radius: Math.min(4, theme.radius)
                        border.width: addressBar.activeFocus ? 2 : 1
                        border.color: addressBar.activeFocus ? theme.accent : win.borderColor

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 6

                            Rectangle {
                                Layout.preferredWidth: 7
                                Layout.preferredHeight: 7
                                radius: 4
                                color: backend.loading
                                    ? theme.accent
                                    : (backend.loadError.length > 0 ? theme.colors.red : (theme.colors.green || theme.accent))
                            }

                            TextInput {
                                id: addressBar
                                objectName: "addressBar"
                                Layout.fillWidth: true
                                text: backend.currentUrl
                                color: theme.foreground
                                selectionColor: theme.accent
                                selectedTextColor: theme.accentForeground
                                font.pixelSize: Math.max(11, win.baseFontSize - 1)
                                verticalAlignment: TextInput.AlignVCenter
                                clip: true
                                selectByMouse: true
                                horizontalAlignment: TextInput.AlignLeft
                                LayoutMirroring.enabled: false
                                onAccepted: win.navigateInput(text)
                            }
                        }
                    }

                    ToolButton {
                        id: bookmarkButton
                        objectName: "bookmarkButton"
                        Layout.preferredWidth: 34
                        Layout.preferredHeight: 32
                        text: backend.currentBookmarked ? "\u2605" : "\u2606"
                        font.pixelSize: win.baseFontSize + 2
                        focusPolicy: Qt.NoFocus
                        Material.roundedScale: theme.radius
                        Material.foreground: backend.currentBookmarked ? theme.accent : theme.foreground
                        ToolTip.visible: hovered
                        ToolTip.delay: 450
                        ToolTip.text: backend.currentBookmarked ? qsTr("Remove bookmark") : qsTr("Bookmark page")
                        onClicked: backend.toggleBookmark()
                    }

                    ToolButton {
                        id: bookmarksDrawerButton
                        objectName: "bookmarksDrawerButton"
                        Layout.preferredWidth: 34
                        Layout.preferredHeight: 32
                        text: "\u2630"
                        font.pixelSize: win.baseFontSize + 1
                        focusPolicy: Qt.NoFocus
                        Material.roundedScale: theme.radius
                        Material.foreground: win.bookmarksOpen ? theme.accent : theme.foreground
                        ToolTip.visible: hovered
                        ToolTip.delay: 450
                        ToolTip.text: qsTr("Bookmarks")
                        onClicked: win.bookmarksOpen = !win.bookmarksOpen
                    }

                    ToolButton {
                        id: adBlockButton
                        objectName: "adBlockButton"
                        Layout.preferredWidth: 34
                        Layout.preferredHeight: 32
                        text: "\u2298"
                        font.pixelSize: win.baseFontSize + 1
                        focusPolicy: Qt.NoFocus
                        Material.roundedScale: theme.radius
                        Material.foreground: backend.adBlockEnabled ? theme.accent : win.mutedText
                        ToolTip.visible: hovered
                        ToolTip.delay: 450
                        ToolTip.text: backend.adBlockEnabled
                            ? qsTr("Ad blocker: on")
                            : qsTr("Ad blocker: off")
                        onClicked: backend.toggleAdBlock()
                    }

                    ToolButton {
                        id: themeSyncButton
                        objectName: "themeSyncButton"
                        Layout.preferredWidth: 34
                        Layout.preferredHeight: 32
                        text: "\u25d0"
                        font.pixelSize: win.baseFontSize + 1
                        focusPolicy: Qt.NoFocus
                        Material.roundedScale: theme.radius
                        Material.foreground: backend.syncColorScheme ? theme.accent : win.mutedText
                        ToolTip.visible: hovered
                        ToolTip.delay: 450
                        ToolTip.text: backend.syncColorScheme
                            ? qsTr("System theme sync: on")
                            : qsTr("System theme sync: off")
                        onClicked: backend.toggleSyncColorScheme()
                    }

                    ToolButton {
                        id: externalButton
                        objectName: "externalButton"
                        Layout.preferredWidth: 34
                        Layout.preferredHeight: 32
                        text: "\u2197"
                        font.pixelSize: win.baseFontSize + 1
                        focusPolicy: Qt.NoFocus
                        Material.roundedScale: theme.radius
                        ToolTip.visible: hovered
                        ToolTip.delay: 450
                        ToolTip.text: qsTr("Open in browser")
                        onClicked: backend.openCurrentInBrowser()
                    }

                    ToolButton {
                        id: helpButton
                        objectName: "helpButton"
                        Layout.preferredWidth: 34
                        Layout.preferredHeight: 32
                        text: "?"
                        font.pixelSize: win.baseFontSize + 1
                        font.bold: true
                        focusPolicy: Qt.NoFocus
                        Material.roundedScale: theme.radius
                        ToolTip.visible: hovered
                        ToolTip.delay: 450
                        ToolTip.text: qsTr("Keyboard shortcuts")
                        onClicked: helpPopup.opened ? helpPopup.close() : helpPopup.open()
                    }
                }

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    height: 1
                    color: win.borderColor
                }
            }

            // Inline find bar toggled with Ctrl+F.
            Rectangle {
                id: findBar
                objectName: "findBar"
                Layout.fillWidth: true
                Layout.preferredHeight: win.findBarOpen ? Math.max(40, win.baseFontSize + 26) : 0
                visible: win.findBarOpen
                color: win.surfaceColor

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 8
                    spacing: 6

                    Label {
                        text: qsTr("Find")
                        font.pixelSize: Math.max(11, win.baseFontSize - 1)
                        color: win.mutedText
                    }

                    Rectangle {
                        Layout.preferredWidth: 280
                        Layout.preferredHeight: Math.max(28, win.baseFontSize + 16)
                        color: theme.background
                        radius: Math.min(4, theme.radius)
                        border.width: findField.activeFocus ? 2 : 1
                        border.color: findField.activeFocus ? theme.accent : win.borderColor

                        TextInput {
                            id: findField
                            objectName: "findField"
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            color: theme.foreground
                            selectionColor: theme.accent
                            selectedTextColor: theme.accentForeground
                            font.pixelSize: Math.max(11, win.baseFontSize - 1)
                            verticalAlignment: TextInput.AlignVCenter
                            clip: true
                            selectByMouse: true
                            onTextChanged: if (win.webView) win.webView.findText(text, false)
                            onAccepted: if (win.webView) win.webView.findText(text, false)
                        }

                        Label {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            verticalAlignment: Text.AlignVCenter
                            visible: findField.text.length === 0
                            text: qsTr("Search page")
                            font.pixelSize: Math.max(11, win.baseFontSize - 1)
                            color: win.mutedText
                        }
                    }

                    ToolButton {
                        text: "\u2191"
                        focusPolicy: Qt.NoFocus
                        Material.roundedScale: theme.radius
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Previous match")
                        onClicked: if (win.webView) win.webView.findText(findField.text, true)
                    }

                    ToolButton {
                        text: "\u2193"
                        focusPolicy: Qt.NoFocus
                        Material.roundedScale: theme.radius
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Next match")
                        onClicked: if (win.webView) win.webView.findText(findField.text, false)
                    }

                    Item { Layout.fillWidth: true }

                    ToolButton {
                        text: "\u2715"
                        focusPolicy: Qt.NoFocus
                        Material.roundedScale: theme.radius
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Close")
                        onClicked: win.toggleFindBar()
                    }
                }

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    height: 1
                    color: win.borderColor
                }
            }

            // Main content area: WebEngineView + optional bookmarks drawer + error state.
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true

                Loader {
                    id: webLoader
                    anchors.fill: parent
                    active: backend.webEngineEnabled && webProfile !== null
                    source: "qrc:/WebViewPane.qml"
                    onLoaded: win.webView.windowRef = win
                }

                // Thin accent progress indicator overlaid along the top edge so
                // hiding the toolbar leaves zero empty spacer strip above the page.
                Rectangle {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    height: 2
                    z: 5
                    visible: backend.loading && backend.loadProgress > 0 && backend.loadProgress < 100
                    width: parent.width * (backend.loadProgress / 100.0)
                    color: theme.accent
                    Behavior on width {
                        NumberAnimation { duration: 120; easing.type: Easing.OutCubic }
                    }
                }

                // Shown when running in offscreen/test mode without WebEngine.
                Rectangle {
                    id: placeholderPane
                    objectName: "placeholderPane"
                    anchors.fill: parent
                    visible: !backend.webEngineEnabled
                    color: theme.background

                    ColumnLayout {
                        anchors.centerIn: parent
                        width: Math.min(parent.width - 64, 520)
                        spacing: 14

                        Image {
                            Layout.alignment: Qt.AlignHCenter
                            Layout.preferredWidth: 72
                            Layout.preferredHeight: 72
                            source: "qrc:/poe2-mobalytics.svg"
                            sourceSize.width: 72
                            sourceSize.height: 72
                            fillMode: Image.PreserveAspectFit
                        }

                        Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: "PoE 2 Mobalytics"
                            font.pixelSize: win.baseFontSize + 10
                            font.bold: true
                            color: theme.foreground
                        }

                        Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: qsTr("Path of Exile 2 builds, guides, and tools in an Omarchy-themed window.")
                            wrapMode: Text.Wrap
                            font.pixelSize: win.baseFontSize
                            color: win.mutedText
                        }

                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: backend.displayHost + "  \u2022  " + qsTr("Zoom %1%").arg(Math.round(backend.zoomFactor * 100))
                            font.pixelSize: Math.max(11, win.baseFontSize - 1)
                            color: theme.accent
                        }
                    }
                }

                // Error overlay when a page fails to load.
                Rectangle {
                    id: errorOverlay
                    objectName: "errorOverlay"
                    anchors.fill: parent
                    visible: backend.loadError.length > 0
                    color: theme.background

                    Rectangle {
                        anchors.centerIn: parent
                        width: Math.min(parent.width - 48, 460)
                        height: errorColumn.implicitHeight + 48
                        color: win.surfaceColor
                        border.width: 1
                        border.color: theme.colors.red || win.borderColor
                        radius: theme.radius

                        ColumnLayout {
                            id: errorColumn
                            anchors.fill: parent
                            anchors.margins: 24
                            spacing: 14

                            Label {
                                Layout.fillWidth: true
                                text: qsTr("Page failed to load")
                                font.pixelSize: win.baseFontSize + 6
                                font.bold: true
                                color: theme.foreground
                            }

                            Label {
                                Layout.fillWidth: true
                                text: backend.loadError
                                textFormat: Text.PlainText
                                wrapMode: Text.Wrap
                                font.pixelSize: win.baseFontSize
                                color: win.mutedText
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                Button {
                                    id: retryButton
                                    text: qsTr("Retry")
                                    highlighted: true
                                    focusPolicy: Qt.NoFocus
                                    Material.roundedScale: theme.radius
                                    onClicked: {
                                        backend.clearLoadError()
                                        if (win.webView)
                                            win.webView.reloadOrStop()
                                    }
                                    contentItem: Label {
                                        text: retryButton.text
                                        font: retryButton.font
                                        color: theme.accentForeground
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }
                                }

                                Button {
                                    text: qsTr("Open in browser")
                                    focusPolicy: Qt.NoFocus
                                    Material.roundedScale: theme.radius
                                    onClicked: backend.openCurrentInBrowser()
                                }

                                Item { Layout.fillWidth: true }
                            }
                        }
                    }
                }

                // Scrim for bookmarks drawer.
                Rectangle {
                    anchors.fill: parent
                    visible: win.bookmarksOpen
                    color: Qt.rgba(0, 0, 0, 0.35)
                    MouseArea {
                        anchors.fill: parent
                        onClicked: win.bookmarksOpen = false
                    }
                }

                // Slide-over bookmarks drawer (flips automatically under LayoutMirroring).
                Rectangle {
                    id: bookmarksDrawer
                    objectName: "bookmarksDrawer"
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    anchors.right: parent.right
                    width: Math.min(320, parent.width * 0.78)
                    visible: win.bookmarksOpen
                    color: win.surfaceColor
                    border.width: 1
                    border.color: win.borderColor

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Label {
                                Layout.fillWidth: true
                                text: qsTr("Bookmarks")
                                font.pixelSize: win.baseFontSize + 3
                                font.bold: true
                                color: theme.foreground
                            }

                            Button {
                                id: addBookmarkButton
                                text: backend.currentBookmarked ? qsTr("Saved") : qsTr("Save current")
                                enabled: !backend.currentBookmarked
                                highlighted: !backend.currentBookmarked
                                focusPolicy: Qt.NoFocus
                                Material.roundedScale: theme.radius
                                onClicked: backend.toggleBookmark()
                                contentItem: Label {
                                    text: addBookmarkButton.text
                                    font: addBookmarkButton.font
                                    color: addBookmarkButton.enabled ? theme.accentForeground : win.mutedText
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 1
                            color: win.borderColor
                        }

                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true

                            ListView {
                                id: bookmarksList
                                objectName: "bookmarksList"
                                anchors.fill: parent
                                clip: true
                                spacing: 4
                                model: backend.bookmarks
                                delegate: Rectangle {
                                    required property var modelData
                                    width: ListView.view.width
                                    height: Math.max(48, win.baseFontSize * 2 + 20)
                                    radius: Math.min(4, theme.radius)
                                    color: rowMouse.containsMouse
                                        ? (theme.colors.selection || win.surfaceColor)
                                        : (modelData.url === backend.currentUrl ? theme.background : "transparent")
                                    border.width: modelData.url === backend.currentUrl ? 1 : 0
                                    border.color: theme.accent

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 10
                                        anchors.rightMargin: 6
                                        spacing: 6

                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: 1

                                            Label {
                                                Layout.fillWidth: true
                                                text: modelData.title
                                                textFormat: Text.PlainText
                                                font.pixelSize: win.baseFontSize
                                                color: theme.foreground
                                                elide: Text.ElideRight
                                            }

                                            Label {
                                                Layout.fillWidth: true
                                                text: modelData.url
                                                textFormat: Text.PlainText
                                                font.pixelSize: Math.max(10, win.baseFontSize - 3)
                                                color: win.mutedText
                                                elide: Text.ElideMiddle
                                                horizontalAlignment: Text.AlignLeft
                                                LayoutMirroring.enabled: false
                                            }
                                        }

                                        ToolButton {
                                            Layout.preferredWidth: 28
                                            Layout.preferredHeight: 28
                                            text: "\u2715"
                                            font.pixelSize: Math.max(10, win.baseFontSize - 2)
                                            focusPolicy: Qt.NoFocus
                                            Material.roundedScale: theme.radius
                                            onClicked: backend.removeBookmark(modelData.url)
                                        }
                                    }

                                    MouseArea {
                                        id: rowMouse
                                        anchors.fill: parent
                                        anchors.rightMargin: 36
                                        hoverEnabled: true
                                        onClicked: win.openBookmark(modelData.url)
                                    }
                                }
                            }

                            Label {
                                anchors.centerIn: parent
                                width: parent.width - 24
                                horizontalAlignment: Text.AlignHCenter
                                wrapMode: Text.Wrap
                                visible: bookmarksList.count === 0
                                text: qsTr("No bookmarks yet. Press Ctrl+D to save a page.")
                                color: win.mutedText
                            }
                        }

                        Label {
                            Layout.fillWidth: true
                            text: qsTr("%Ln bookmarks", "", backend.bookmarks.length) + "  \u2022  " + translator.language
                            visible: backend.bookmarks.length > 0
                            font.pixelSize: Math.max(10, win.baseFontSize - 2)
                            color: win.mutedText
                        }
                    }
                }

                // Subtle bottom-center notice pill for zoom, copy, and bookmark feedback.
                Rectangle {
                    id: noticePill
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 18
                    visible: opacity > 0.01
                    opacity: backend.notice.length > 0 ? 1.0 : 0.0
                    width: noticeLabel.implicitWidth + 28
                    height: noticeLabel.implicitHeight + 14
                    color: win.surfaceColor
                    border.width: 1
                    border.color: theme.accent
                    radius: Math.min(4, theme.radius)

                    Behavior on opacity {
                        NumberAnimation { duration: 150; easing.type: Easing.OutCubic }
                    }

                    Label {
                        id: noticeLabel
                        anchors.centerIn: parent
                        text: backend.notice
                        font.pixelSize: Math.max(11, win.baseFontSize - 1)
                        color: theme.foreground
                    }
                }
            }
        }
    }

    Popup {
        id: helpPopup
        objectName: "help"
        anchors.centerIn: Overlay.overlay
        modal: true
        focus: true
        padding: 24
        background: Rectangle {
            color: theme.background
            border.color: win.borderColor
            border.width: 1
            radius: theme.radius
        }

        ColumnLayout {
            spacing: 8
            // A popup is not an Item and doesn't inherit the window's
            // mirroring, so its content opts in.
            LayoutMirroring.enabled: win.rightToLeft
            LayoutMirroring.childrenInherit: true

            Label {
                Layout.bottomMargin: 6
                text: qsTr("Keyboard shortcuts")
                font.pixelSize: win.baseFontSize + 4
                font.bold: true
                color: theme.foreground
            }

            Repeater {
                model: [
                    { keys: "Ctrl+L", action: qsTr("Focus address bar") },
                    { keys: "Ctrl+R / F5", action: qsTr("Reload or stop") },
                    { keys: "Alt+Left / Right", action: qsTr("Back or forward") },
                    { keys: "Alt+Home", action: qsTr("Go to PoE 2 Home") },
                    { keys: "Ctrl+F", action: qsTr("Find in page") },
                    { keys: "Ctrl+D", action: qsTr("Bookmark or remove current page") },
                    { keys: "Ctrl+Shift+B", action: qsTr("Show or hide bookmarks") },
                    { keys: "Ctrl+B", action: qsTr("Show or hide toolbar") },
                    { keys: "Ctrl++ / = / - / 0", action: qsTr("Zoom in, out, or reset") },
                    { keys: "Ctrl+Shift+T", action: qsTr("Toggle system theme sync") },
                    { keys: "Ctrl+Shift+A", action: qsTr("Toggle ad blocker") },
                    { keys: "Ctrl+Shift+C", action: qsTr("Copy current URL") },
                    { keys: "Ctrl+Shift+O", action: qsTr("Open in default browser") },
                    { keys: "F11", action: qsTr("Toggle fullscreen") },
                    { keys: "F1 / Ctrl+?", action: qsTr("Show or hide the shortcuts") },
                    { keys: "Escape", action: qsTr("Close overlay, find bar, or fullscreen") },
                    { keys: "Ctrl+Q / Ctrl+W", action: qsTr("Quit") }
                ]
                delegate: RowLayout {
                    required property var modelData
                    spacing: 24

                    Label {
                        Layout.preferredWidth: Math.max(150, win.baseFontSize * 12)
                        text: modelData.keys
                        color: theme.accent
                        font.bold: true
                        font.pixelSize: Math.max(11, win.baseFontSize - 1)
                        horizontalAlignment: Text.AlignLeft
                        LayoutMirroring.enabled: false
                    }
                    Label {
                        text: modelData.action
                        color: theme.foreground
                        font.pixelSize: Math.max(11, win.baseFontSize - 1)
                    }
                }
            }
        }
    }
}
