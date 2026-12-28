import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ToolBar {
    id: root
    required property var appWindow
    property alias navigation: navigation
    property alias libraryTab: libraryTab
    property alias djTab: djTab
    property alias settingsTab: settingsTab
    property alias themeSelector: themeSelector
    property alias themePreviews: themePreviews

    implicitHeight: 56
    background: Rectangle {
        color: root.appWindow.activeSurface
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: root.appWindow.activeBorder
        }
    }
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 18
        anchors.rightMargin: 18
        spacing: 16
        RowLayout {
            spacing: 10
            Layout.alignment: Qt.AlignVCenter
            Image {
                source: Qt.resolvedUrl("AppHeader.qml").toString().indexOf("qrc:") === 0
                    ? "qrc:/icons/beatglass.svg"
                    : Qt.resolvedUrl("../icons/beatglass.svg")
                sourceSize.width: 28
                sourceSize.height: 28
                Layout.preferredWidth: 26
                Layout.preferredHeight: 26
                smooth: true
                Accessible.ignored: true
            }
            Label {
                text: "Beatglass"
                color: root.appWindow.activeFg
                font.pixelSize: 19
                font.bold: true
                Accessible.name: "Beatglass"
                Accessible.role: Accessible.Heading
                ToolTip.text: "Beatglass desktop audio workspace"
            }
        }
        TabBar {
            id: navigation
            objectName: "navigation"
            property string shellStyle: "v2-rail"
            Layout.preferredWidth: 312
            Layout.minimumWidth: 240
            Layout.alignment: Qt.AlignVCenter
            spacing: 4
            background: Rectangle {
                color: root.appWindow.activeBg
                border.color: root.appWindow.activeBorder
                border.width: 1
                radius: 8
            }
            Accessible.name: "Primary navigation"
            Accessible.role: Accessible.ToolBar
            Accessible.description: "Switch between Library, DJ, and Settings pages. Use Ctrl+Shift+1 for Library, Ctrl+Shift+2 for DJ, or Ctrl+Shift+3 for Settings."
            ToolTip.text: "Primary workspace navigation; current page: " + (currentIndex === 0 ? "Library" : (currentIndex === 1 ? "DJ" : (currentIndex === 2 ? "Settings" : "none")))
            TabButton {
                id: libraryTab
                text: "Library"
                objectName: "libraryTab"
                activeFocusOnTab: true
                implicitHeight: 34
                Accessible.role: Accessible.PageTab
                ToolTip.text: checked ? "Library is selected; browse local audio files" : "Browse local audio files"
                Accessible.name: "Library"
                Accessible.description: "Browse local audio files. Shortcut Ctrl+Shift+1; focus returns to this tab."
                contentItem: Text {
                    text: libraryTab.text
                    color: libraryTab.checked ? root.appWindow.activeAccent : root.appWindow.activeFg
                    font.pixelSize: 13
                    font.weight: libraryTab.checked ? Font.DemiBold : Font.Normal
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    anchors.fill: parent
                    anchors.margins: 3
                    color: libraryTab.checked ? root.appWindow.activeSurfaceRaised : (libraryTab.hovered ? Qt.rgba(1, 1, 1, 0.05) : "transparent")
                    border.width: libraryTab.activeFocus ? 2 : (libraryTab.checked ? 1 : 0)
                    border.color: libraryTab.activeFocus ? root.appWindow.activeAccent : root.appWindow.activeBorder
                    radius: 6
                }
            }
            TabButton {
                id: djTab
                text: "DJ"
                objectName: "djTab"
                activeFocusOnTab: true
                implicitHeight: 34
                Accessible.name: "DJ"
                Accessible.description: "View live DJ controls and overlay settings. Live workspace entry in the v2 workspace rail. Shortcut Ctrl+Shift+2; focus returns to this tab."
                Accessible.role: Accessible.PageTab
                ToolTip.text: checked ? "DJ is selected; open live controls and overlay settings" : "Open live DJ controls and overlay settings"
                contentItem: Text {
                    text: djTab.text
                    color: djTab.checked ? root.appWindow.activeAccent : root.appWindow.activeFg
                    font.pixelSize: 13
                    font.weight: djTab.checked ? Font.DemiBold : Font.Normal
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    anchors.fill: parent
                    anchors.margins: 3
                    color: djTab.checked ? root.appWindow.activeSurfaceRaised : (djTab.hovered ? Qt.rgba(1, 1, 1, 0.05) : "transparent")
                    border.width: djTab.activeFocus ? 2 : (djTab.checked ? 1 : 0)
                    border.color: djTab.activeFocus ? root.appWindow.activeAccent : root.appWindow.activeBorder
                    radius: 6
                }
            }
            TabButton {
                id: settingsTab
                text: "Settings"
                objectName: "settingsTab"
                activeFocusOnTab: true
                implicitHeight: 34
                Accessible.name: "Settings"
                Accessible.description: "Configure appearance, audio and overlay settings. Shortcut Ctrl+Shift+3; focus returns to this tab."
                Accessible.role: Accessible.PageTab
                ToolTip.text: checked ? "Settings is selected; configure audio, appearance, and overlay" : "Open audio, appearance, and overlay settings"
                contentItem: Text {
                    text: settingsTab.text
                    color: settingsTab.checked ? root.appWindow.activeAccent : root.appWindow.activeFg
                    font.pixelSize: 13
                    font.weight: settingsTab.checked ? Font.DemiBold : Font.Normal
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    anchors.fill: parent
                    anchors.margins: 3
                    color: settingsTab.checked ? root.appWindow.activeSurfaceRaised : (settingsTab.hovered ? Qt.rgba(1, 1, 1, 0.05) : "transparent")
                    border.width: settingsTab.activeFocus ? 2 : (settingsTab.checked ? 1 : 0)
                    border.color: settingsTab.activeFocus ? root.appWindow.activeAccent : root.appWindow.activeBorder
                    radius: 6
                }
            }
        }
        Item { Layout.fillWidth: true }
        ComboBox {
            id: themeSelector
            objectName: "themeSelector"
            model: root.appWindow.themeNames
            currentIndex: root.appWindow.selectedThemeIndex
            Layout.preferredWidth: 138
            Layout.alignment: Qt.AlignVCenter
            activeFocusOnTab: true
            Accessible.role: Accessible.ComboBox
            Accessible.name: "Color theme"
            Accessible.description: "Choose one of six color themes for the Beatglass desktop; current theme " + currentText
            ToolTip.text: "Choose a color theme; current theme: " + currentText
            onActivated: {
                root.appWindow.selectThemeIndex(currentIndex)
            }
        }
        Row {
            id: themePreviews
            objectName: "themePreviews"
            visible: !root.appWindow.compactHeader
            Layout.alignment: Qt.AlignVCenter
            spacing: 5
            Accessible.name: "Theme previews"
            Accessible.role: Accessible.Grouping
            Accessible.description: "Choose a color theme preview; the selected swatch is marked as selected. Current theme: " + root.appWindow.selectedTheme + "."
            ToolTip.text: "Theme preview choices; current theme: " + root.appWindow.selectedTheme
            Repeater {
                model: root.appWindow.themeNames.length
                delegate: Button {
                    id: themePreviewButton
                    required property int index
                    objectName: "themePreview" + index
                    width: 20
                    height: 20
                    padding: 0
                    checkable: true
                    activeFocusOnTab: true
                    checked: root.appWindow.selectedThemeIndex === index
                    Accessible.name: root.appWindow.themeNames[index] + " theme preview"
                    Accessible.description: "Select " + root.appWindow.themeNames[index] + " theme; "
                                          + (checked ? "selected" : "not selected")
                                          + ". Palette background " + root.appWindow.themeBackgrounds[index]
                                          + ", accent " + root.appWindow.themeAccentColors[index]
                                          + ", foreground " + root.appWindow.themeForegrounds[index]
                                          + ". Motion is " + (root.appWindow.themePreferencesBridge && root.appWindow.themePreferencesBridge.reduceMotion ? "reduced" : "full") + ". Use Left and Right to move, Home and End to jump, or Escape to return to the theme selector."
                    Accessible.role: Accessible.RadioButton
                    ToolTip.text: checked ? root.appWindow.themeNames[index] + " theme is selected" : "Select " + root.appWindow.themeNames[index] + " theme"
                    background: Rectangle {
                        objectName: "themePreviewSurface" + index
                        radius: 4
                        color: root.appWindow.themeBackgrounds[index]
                        border.width: root.appWindow.selectedThemeIndex === index ? 2 : 1
                        border.color: root.appWindow.themeAccentColors[index]
                        // Keep keyboard focus visible even when a theme's
                        // palette is dark or low contrast.  The ring is
                        // deliberately outside the swatch so it cannot be
                        // mistaken for the selected-state border.
                        Rectangle {
                            objectName: "themePreviewFocusRing" + index
                            anchors.fill: parent
                            anchors.margins: -3
                            radius: parent.radius + 2
                            color: "transparent"
                            border.width: 3
                            border.color: root.appWindow.themeAccentColors[index]
                            opacity: themePreviewButton.activeFocus ? 1 : 0
                            visible: opacity > 0
                            Behavior on opacity { enabled: !root.appWindow.themePreferencesBridge || !root.appWindow.themePreferencesBridge.reduceMotion; NumberAnimation { duration: 120 } }
                        }
                        Rectangle {
                            objectName: "themePreviewAccent" + index
                            anchors.left: parent.left
                            anchors.bottom: parent.bottom
                            anchors.leftMargin: 3
                            anchors.bottomMargin: 3
                            width: parent.width - 6
                            height: 3
                            radius: 1
                            color: root.appWindow.themeAccentColors[index]
                        }
                        Rectangle {
                            objectName: "themePreviewForeground" + index
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.rightMargin: 3
                            anchors.topMargin: 3
                            width: 5
                            height: 5
                            radius: 2
                            color: root.appWindow.themeForegrounds[index]
                        }
                    }
                    Keys.onLeftPressed: function(event) {
                        const nextIndex = (index - 1 + root.appWindow.themeNames.length) % root.appWindow.themeNames.length
                        root.appWindow.selectThemeIndex(nextIndex)
                        themeSelector.currentIndex = nextIndex
                        themePreviews.children[nextIndex].forceActiveFocus()
                        event.accepted = true
                    }
                    Keys.onRightPressed: function(event) {
                        const nextIndex = (index + 1) % root.appWindow.themeNames.length
                        root.appWindow.selectThemeIndex(nextIndex)
                        themeSelector.currentIndex = nextIndex
                        themePreviews.children[nextIndex].forceActiveFocus()
                        event.accepted = true
                    }
                    Keys.onPressed: function(event) {
                        if (event.key === Qt.Key_Home || event.key === Qt.Key_End) {
                            const targetIndex = event.key === Qt.Key_Home ? 0 : root.appWindow.themeNames.length - 1
                            root.appWindow.selectThemeIndex(targetIndex)
                            themeSelector.currentIndex = targetIndex
                            themePreviews.children[targetIndex].forceActiveFocus()
                            event.accepted = true
                        }
                    }
                    Keys.onEscapePressed: function(event) {
                        themeSelector.forceActiveFocus()
                        event.accepted = true
                    }
                    onClicked: {
                        root.appWindow.selectThemeIndex(index)
                        themeSelector.currentIndex = index
                    }
                }
            }
        }
    }
}
