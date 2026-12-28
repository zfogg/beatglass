import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    required property var window
    property alias navigation: navigation
    property alias libraryTab: libraryTab
    property alias djTab: djTab
    property alias settingsTab: settingsTab
    property alias themeSelector: themeSelector
    property alias themePreviews: themePreviews

    readonly property bool compact: window ? window.compactWindow : false

    color: window ? window.activeRail : "#131b25"
    implicitWidth: compact ? 62 : 210

    // Right hairline border matching design/v1/style.css
    Rectangle {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        width: 1
        color: window ? window.activeBorder : "#354651"
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.topMargin: 22
        anchors.bottomMargin: 16
        anchors.leftMargin: root.compact ? 8 : 14
        anchors.rightMargin: root.compact ? 8 : 14
        spacing: 14

        // Brand header
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: root.compact ? 6 : 6
            Layout.bottomMargin: 12
            spacing: 10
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
                visible: !root.compact
                text: "beatglass"
                color: window.activeAccent
                font.pixelSize: 20
                font.bold: true
                font.letterSpacing: -0.5
                Accessible.name: "Beatglass"
                Accessible.role: Accessible.Heading
                ToolTip.text: "Beatglass desktop audio workspace"
            }
        }

        Label {
            visible: !root.compact
            text: "WORKSPACE"
            color: window.activeMuted
            font.pixelSize: 10
            font.bold: true
            font.letterSpacing: 1.4
            Layout.leftMargin: 8
        }

        // Primary vertical navigation TabBar keeping exact objectNames and tab contracts.
        TabBar {
            id: navigation
            objectName: "navigation"
            property string shellStyle: "v2-rail"
            Layout.fillWidth: true
            implicitWidth: root.compact ? 42 : 186
            background: Item {}
            contentItem: Column {
                width: navigation.width
                spacing: 6
                Repeater {
                    model: navigation.contentModel
                }
            }
            Accessible.name: "Primary navigation"
            Accessible.role: Accessible.ToolBar
            Accessible.description: "Switch between Library, DJ, and Settings pages. Use Ctrl+Shift+1 for Library, Ctrl+Shift+2 for DJ, or Ctrl+Shift+3 for Settings."
            ToolTip.text: "Primary workspace navigation; current page: " + (currentIndex === 0 ? "Library" : (currentIndex === 1 ? "DJ" : (currentIndex === 2 ? "Settings" : "none")))

            TabButton {
                id: libraryTab
                text: "Library"
                objectName: "libraryTab"
                width: navigation.width
                implicitHeight: 40
                activeFocusOnTab: true
                Accessible.role: Accessible.PageTab
                ToolTip.text: checked ? "Library is selected; browse local audio files" : "Browse local audio files"
                Accessible.name: "Library"
                Accessible.description: "Browse local audio files. Shortcut Ctrl+Shift+1; focus returns to this tab."
                contentItem: RowLayout {
                    spacing: 10
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    Label {
                        text: "\u25a6"
                        color: libraryTab.checked ? window.activeAccent : window.activeMuted
                        font.pixelSize: 14
                        Layout.alignment: Qt.AlignVCenter | (root.compact ? Qt.AlignHCenter : Qt.AlignLeft)
                        Layout.fillWidth: root.compact
                        horizontalAlignment: Text.AlignHCenter
                    }
                    Label {
                        visible: !root.compact
                        text: libraryTab.text
                        color: libraryTab.checked ? window.activeFg : window.activeMuted
                        font.pixelSize: 13
                        font.weight: libraryTab.checked ? Font.Bold : Font.Normal
                        Layout.fillWidth: true
                    }
                }
                background: Rectangle {
                    radius: 6
                    color: libraryTab.checked ? window.activeSelected : (libraryTab.hovered ? window.activeSurfaceRaised : "transparent")
                    border.width: libraryTab.activeFocus ? 2 : (libraryTab.checked ? 1 : 0)
                    border.color: window.activeAccent
                }
            }

            TabButton {
                id: djTab
                text: "DJ monitor"
                objectName: "djTab"
                width: navigation.width
                implicitHeight: 40
                activeFocusOnTab: true
                Accessible.name: "DJ"
                Accessible.description: "View live DJ controls and overlay settings. Live workspace entry in the v2 workspace rail. Shortcut Ctrl+Shift+2; focus returns to this tab."
                Accessible.role: Accessible.PageTab
                ToolTip.text: checked ? "DJ is selected; open live controls and overlay settings" : "Open live DJ controls and overlay settings"
                contentItem: RowLayout {
                    spacing: 10
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    Label {
                        text: "\u25ce"
                        color: djTab.checked ? window.activeAccent : window.activeMuted
                        font.pixelSize: 14
                        Layout.alignment: Qt.AlignVCenter | (root.compact ? Qt.AlignHCenter : Qt.AlignLeft)
                        Layout.fillWidth: root.compact
                        horizontalAlignment: Text.AlignHCenter
                    }
                    Label {
                        visible: !root.compact
                        text: djTab.text
                        color: djTab.checked ? window.activeFg : window.activeMuted
                        font.pixelSize: 13
                        font.weight: djTab.checked ? Font.Bold : Font.Normal
                        Layout.fillWidth: true
                    }
                }
                background: Rectangle {
                    radius: 6
                    color: djTab.checked ? window.activeSelected : (djTab.hovered ? window.activeSurfaceRaised : "transparent")
                    border.width: djTab.activeFocus ? 2 : (djTab.checked ? 1 : 0)
                    border.color: window.activeAccent
                }
            }

            TabButton {
                id: settingsTab
                text: "Settings"
                objectName: "settingsTab"
                width: navigation.width
                implicitHeight: 40
                activeFocusOnTab: true
                Accessible.name: "Settings"
                Accessible.description: "Configure appearance, audio and overlay settings. Shortcut Ctrl+Shift+3; focus returns to this tab."
                Accessible.role: Accessible.PageTab
                ToolTip.text: checked ? "Settings is selected; configure audio, appearance, and overlay" : "Open audio, appearance, and overlay settings"
                contentItem: RowLayout {
                    spacing: 10
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    Label {
                        text: "\u2699"
                        color: settingsTab.checked ? window.activeAccent : window.activeMuted
                        font.pixelSize: 14
                        Layout.alignment: Qt.AlignVCenter | (root.compact ? Qt.AlignHCenter : Qt.AlignLeft)
                        Layout.fillWidth: root.compact
                        horizontalAlignment: Text.AlignHCenter
                    }
                    Label {
                        visible: !root.compact
                        text: settingsTab.text
                        color: settingsTab.checked ? window.activeFg : window.activeMuted
                        font.pixelSize: 13
                        font.weight: settingsTab.checked ? Font.Bold : Font.Normal
                        Layout.fillWidth: true
                    }
                }
                background: Rectangle {
                    radius: 6
                    color: settingsTab.checked ? window.activeSelected : (settingsTab.hovered ? window.activeSurfaceRaised : "transparent")
                    border.width: settingsTab.activeFocus ? 2 : (settingsTab.checked ? 1 : 0)
                    border.color: window.activeAccent
                }
            }
        }

        Item { Layout.fillHeight: true }

        // Compact theme switcher in rail footer
        ColumnLayout {
            visible: !root.compact
            Layout.fillWidth: true
            spacing: 8
            Layout.bottomMargin: 8

            Label {
                text: "THEME"
                color: window.activeMuted
                font.pixelSize: 10
                font.bold: true
                font.letterSpacing: 1.3
                Layout.leftMargin: 4
            }

            ComboBox {
                id: themeSelector
                objectName: "themeSelector"
                model: window.themeNames
                currentIndex: window.selectedThemeIndex
                Layout.fillWidth: true
                implicitHeight: 32
                activeFocusOnTab: true
                Accessible.role: Accessible.ComboBox
                Accessible.name: "Color theme"
                Accessible.description: "Choose one of six color themes for the Beatglass desktop; current theme " + currentText
                ToolTip.text: "Choose a color theme; current theme: " + currentText
                onActivated: window.selectThemeIndex(currentIndex)
            }

            Row {
                id: themePreviews
                objectName: "themePreviews"
                visible: !window.compactHeader
                spacing: 6
                Layout.leftMargin: 2
                Accessible.name: "Theme previews"
                Accessible.role: Accessible.Grouping
                Accessible.description: "Choose a color theme preview; the selected swatch is marked as selected. Current theme: " + window.selectedTheme + "."
                ToolTip.text: "Theme preview choices; current theme: " + window.selectedTheme
                Repeater {
                    model: window.themeNames.length
                    delegate: Button {
                        id: themePreviewButton
                        required property int index
                        objectName: "themePreview" + index
                        width: 22
                        height: 22
                        padding: 0
                        checkable: true
                        activeFocusOnTab: true
                        checked: window.selectedThemeIndex === index
                        Accessible.name: window.themeNames[index] + " theme preview"
                        Accessible.description: "Select " + window.themeNames[index] + " theme; "
                                              + (checked ? "selected" : "not selected")
                                              + ". Palette background " + window.themeBackgrounds[index]
                                              + ", accent " + window.themeAccentColors[index]
                                              + ", foreground " + window.themeForegrounds[index]
                                              + ". Motion is " + (window.themePreferencesBridge && window.themePreferencesBridge.reduceMotion ? "reduced" : "full") + ". Use Left and Right to move, Home and End to jump, or Escape to return to the theme selector."
                        Accessible.role: Accessible.RadioButton
                        ToolTip.text: checked ? window.themeNames[index] + " theme is selected" : "Select " + window.themeNames[index] + " theme"
                        background: Rectangle {
                            objectName: "themePreviewSurface" + index
                            radius: 5
                            color: window.themeBackgrounds[index]
                            border.width: window.selectedThemeIndex === index ? 2 : 1
                            border.color: window.themeAccentColors[index]
                            Rectangle {
                                objectName: "themePreviewFocusRing" + index
                                anchors.fill: parent
                                anchors.margins: -3
                                radius: parent.radius + 2
                                color: "transparent"
                                border.width: 3
                                border.color: window.themeAccentColors[index]
                                opacity: themePreviewButton.activeFocus ? 1 : 0
                                visible: opacity > 0
                                Behavior on opacity { enabled: !window.themePreferencesBridge || !window.themePreferencesBridge.reduceMotion; NumberAnimation { duration: 120 } }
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
                                color: window.themeAccentColors[index]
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
                                color: window.themeForegrounds[index]
                            }
                        }
                        Keys.onLeftPressed: function(event) {
                            const nextIndex = (index - 1 + window.themeNames.length) % window.themeNames.length
                            window.selectThemeIndex(nextIndex)
                            themeSelector.currentIndex = nextIndex
                            themePreviews.children[nextIndex].forceActiveFocus()
                            event.accepted = true
                        }
                        Keys.onRightPressed: function(event) {
                            const nextIndex = (index + 1) % window.themeNames.length
                            window.selectThemeIndex(nextIndex)
                            themeSelector.currentIndex = nextIndex
                            themePreviews.children[nextIndex].forceActiveFocus()
                            event.accepted = true
                        }
                        Keys.onPressed: function(event) {
                            if (event.key === Qt.Key_Home || event.key === Qt.Key_End) {
                                const targetIndex = event.key === Qt.Key_Home ? 0 : window.themeNames.length - 1
                                window.selectThemeIndex(targetIndex)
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
                            window.selectThemeIndex(index)
                            themeSelector.currentIndex = index
                        }
                    }
                }
            }
        }

        // Local workspace privacy footer matching the mockups
        Rectangle {
            visible: !root.compact
            Layout.fillWidth: true
            height: 1
            color: window.activeBorder
        }
        ColumnLayout {
            visible: !root.compact
            Layout.fillWidth: true
            Layout.leftMargin: 4
            spacing: 2
            RowLayout {
                spacing: 6
                Rectangle {
                    width: 7
                    height: 7
                    radius: 4
                    color: window.activeAccent
                }
                Label {
                    text: "Local workspace"
                    color: window.activeFg
                    font.pixelSize: 11
                    font.weight: Font.Medium
                }
            }
            Label {
                text: "Music stays on this device"
                color: window.activeMuted
                font.pixelSize: 10
                Layout.leftMargin: 13
            }
        }
    }
}
