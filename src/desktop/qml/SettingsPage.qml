import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    required property var window
    objectName: "settingsPage"

    property alias addLibraryDirectory: addLibraryDirectory
    property alias captureSourceMode: captureSourceMode
    property alias endpointSelector: endpointSelector
    property alias openOutputPicker: openOutputPicker
    property alias outputDevice: outputDevice
    property alias permissionGuidance: permissionGuidance
    property alias openCapturePermissionRecovery: openCapturePermissionRecovery
    property alias visualizationColorControls: visualizationColorControls
    property alias reduceMotion: reduceMotion
    property alias resetAppearance: resetAppearance
    property alias closeToTrayToggle: closeToTrayToggle
    property alias trayStatusLabel: trayStatusLabel

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true
        ColumnLayout {
            width: parent.width - 48
            x: 24
            y: 20
            spacing: 14
            Label {
                text: "Settings"
                font.pixelSize: 26
                font.bold: true
                color: window.activeFg
                Accessible.name: "Settings"
                Accessible.role: Accessible.Heading
                ToolTip.text: "Audio capture, appearance, and overlay settings"
            }
            GroupBox {
                title: "Library directories"
                objectName: "libraryDirectoriesSettings"
                Layout.fillWidth: true
                Accessible.name: "Library directories settings"
                Accessible.role: Accessible.Grouping
                Accessible.description: "Add folders to the local Library scan list or remove them without changing source audio."
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 6
                    Label {
                        objectName: "libraryDirectoriesSummary"
                        text: typeof libraryPreferences !== "undefined" && libraryPreferences.folders.length > 0
                            ? libraryPreferences.folders.length + " configured Library director" + (libraryPreferences.folders.length === 1 ? "y" : "ies")
                            : "No Library directories configured"
                        Accessible.name: "Library directories summary"
                        Accessible.role: Accessible.StaticText
                        Accessible.description: text
                        Layout.fillWidth: true
                    }
                    Repeater {
                        model: typeof libraryPreferences !== "undefined" ? libraryPreferences.roots : []
                        delegate: RowLayout {
                            objectName: "libraryDirectoryRow"
                            Layout.fillWidth: true
                            required property int index
                            required property var modelData
                            readonly property string sourceId: modelData.sourceId
                            readonly property string directoryPath: modelData.path
                            Label {
                                text: directoryPath
                                elide: Text.ElideMiddle
                                Layout.fillWidth: true
                                Accessible.name: "Library directory " + text
                                Accessible.role: Accessible.StaticText
                            }
                            Label {
                                objectName: "libraryDirectoryStatus"
                                text: modelData.scanState === "error" ? "Error: " + modelData.lastError : modelData.scanState === "scanning" ? "Scanning…" : modelData.scanState === "ready" ? "Ready" : "Not scanned"
                                Accessible.name: "Directory status: " + text
                                Accessible.role: Accessible.StaticText
                            }
                            Button {
                                objectName: "moveLibraryDirectoryUp"
                                text: "Up"
                                enabled: index > 0
                                Accessible.name: "Move directory up"
                                onClicked: libraryPreferences.moveFolder(sourceId, -1)
                            }
                            Button {
                                objectName: "moveLibraryDirectoryDown"
                                text: "Down"
                                enabled: index < libraryPreferences.roots.length - 1
                                Accessible.name: "Move directory down"
                                onClicked: libraryPreferences.moveFolder(sourceId, 1)
                            }
                            Button {
                                objectName: "rescanLibraryDirectory"
                                text: "Rescan"
                                Accessible.name: "Rescan Library directory"
                                Accessible.description: "Refresh this directory's catalog and report access errors."
                                onClicked: {
                                    if (window.browseFolder.toString() === directoryPath) window.refreshCatalog()
                                    libraryPreferences.setFolderScanState(sourceId, "scanning", "")
                                    rescanDirectoryTimer.restart()
                                }
                            }
                            Button {
                                objectName: "revealLibraryDirectory"
                                text: "Reveal"
                                Accessible.name: "Reveal Library directory"
                                Accessible.description: "Open this directory in the Beatglass folder browser."
                                onClicked: {
                                    window.browseFolder = directoryPath
                                    window.refreshCatalog()
                                    window.announceVisualizationRecovery("Library directory opened: " + directoryPath)
                                    forceActiveFocus()
                                }
                            }
                            Button {
                                objectName: "removeLibraryDirectory"
                                text: "Remove"
                                activeFocusOnTab: true
                                Accessible.name: "Remove Library directory " + modelData
                                Accessible.description: "Remove this directory from the Library scan list; source audio is not changed."
                                onClicked: {
                                    window.pendingRemoveFolder = directoryPath
                                    window.dialogs.removeFolderDialog.open()
                                }
                            }
                        }
                    }
                    Button {
                        id: addLibraryDirectory
                        objectName: "addLibraryDirectory"
                        text: "Add directory…"
                        activeFocusOnTab: true
                        Accessible.name: "Add Library directory"
                        Accessible.description: "Choose another local directory to add to the Library scan list."
                        onClicked: { window.openLibraryFolderChooser(); forceActiveFocus() }
                    }
                    Timer {
                        id: rescanDirectoryTimer
                        interval: 250
                        repeat: false
                        onTriggered: {
                            if (typeof libraryPreferences !== "undefined") {
                                for (const root of libraryPreferences.roots)
                                    if (root.path === window.browseFolder.toString())
                                        libraryPreferences.setFolderScanState(root.sourceId, "ready", "")
                            }
                            window.refreshCatalog()
                        }
                    }
                }
            }
            GroupBox {
                title: "Audio capture"
                Accessible.name: "Audio capture settings"
                Accessible.role: Accessible.Grouping
                Accessible.description: "Choose the output endpoint and device used for live monitoring. " + (window.overlayDisplayRecoveryPending ? "Overlay recovery is pending." : "Overlay is ready.")
                ToolTip.text: "Configure live audio capture sources; " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
                Layout.fillWidth: true
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    ComboBox {
                        id: captureSourceMode
                        objectName: "captureSourceMode"
                        model: ["Microphone", "Room audio", "System output"]
                        currentIndex: 2
                        activeFocusOnTab: true
                        Accessible.name: "Capture source mode"
                        Accessible.description: "Choose microphone, room audio, or system output. Changing source starts a new capture epoch and discontinuity, marking prior evidence stale."
                        onActivated: {
                            window.overlayCaptureEvidenceStale = true
                            window.announceVisualizationRecovery("Capture source changed to " + currentText + "; prior waveform evidence is stale until fresh capture arrives.")
                            if (window.captureMonitorBridge && window.captureMonitorBridge.start)
                                window.captureMonitorBridge.start()
                        }
                    }
                    Label {
                        objectName: "captureSourceAttribution"
                        text: "Source: " + captureSourceMode.currentText + " · " + (window.captureMonitorBridge ? window.captureMonitorBridge.status : "Unavailable") + (window.overlayCaptureEvidenceStale ? " · stale until fresh capture" : "")
                        Accessible.name: "Capture source attribution: " + text
                        Accessible.role: Accessible.StaticText
                        Layout.fillWidth: true
                    }
                    Label {
                        text: "Output device"
                        font.bold: true
                        Accessible.name: "Output device settings, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
                        Accessible.role: Accessible.Heading
                        ToolTip.text: "Choose the system output device used for monitoring; " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
                    }
                    RowLayout {
                        ComboBox {
                            id: endpointSelector
                            objectName: "endpointSelector"
                            activeFocusOnTab: true
                            model: window.endpointSelectionBridge ? window.endpointSelectionBridge.endpoints : []
                            textRole: "name"
                            enabled: count > 0
                            Layout.fillWidth: true
                            Accessible.name: "Output capture endpoint"
                            Accessible.role: Accessible.ComboBox
                            Accessible.description: (currentText !== "" ? "Current capture endpoint: " + currentText + ". Choose the output endpoint used for live capture." : "No capture endpoint selected. Choose the output endpoint used for live capture.") + (window.overlayDisplayRecoveryPending ? " Overlay recovery is pending." : " Overlay is ready.") + (window.captureMonitorBridge && (window.captureMonitorBridge.status === "Error" || window.captureMonitorBridge.status === "Reacquiring") ? " Live overlay evidence is stale until fresh capture arrives." : "")
                            ToolTip.text: "Choose the output endpoint used for live capture; " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
                            onActivated: {
                                window.overlayCaptureEvidenceStale = true
                                if (window.endpointSelectionBridge) window.endpointSelectionBridge.select(currentValue.id)
                                if (window.captureMonitorBridge && window.captureMonitorBridge.start) window.captureMonitorBridge.start()
                                window.announceVisualizationRecovery("Output endpoint selected; monitoring restarted and prior evidence is stale until the new endpoint provides a fresh accepted snapshot.")
                                endpointSelector.forceActiveFocus()
                            }
                        }
                        Button {
                            text: "Refresh"
                            objectName: "refreshEndpoints"
                            activeFocusOnTab: true
                            enabled: window.endpointSelectionBridge !== null
                            Accessible.name: "Refresh capture endpoints"
                            Accessible.role: Accessible.Button
                            Accessible.description: "Refresh the available output capture endpoints." + (window.overlayDisplayRecoveryPending ? " Overlay recovery is pending." : " Overlay is ready.")
                            ToolTip.text: "Refresh available output capture endpoints; " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
                            onClicked: {
                                window.endpointSelectionBridge.refresh()
                                window.announceVisualizationRecovery("Output endpoint refresh requested; focus remains on endpoint recovery controls.")
                                endpointSelector.forceActiveFocus()
                            }
                        }
                        Button {
                            id: openOutputPicker
                            text: "Choose device…"
                            objectName: "openOutputPicker"
                            activeFocusOnTab: true
                            enabled: window.endpointSelectionBridge !== null
                            Accessible.name: "Open output device picker"
                            Accessible.description: "Open the searchable output device picker with default, selected, unavailable, and permission states."
                            ToolTip.text: Accessible.description
                            onClicked: window.dialogs.outputPickerDialog.open()
                        }
                    }
                    Label {
                        objectName: "endpointEmptyState"
                        visible: window.endpointSelectionBridge && window.endpointSelectionBridge.endpoints.length === 0
                        text: "No output endpoints detected. Refresh after connecting an output device."
                        Accessible.name: "Output endpoint empty state"
                        Accessible.role: Accessible.StaticText
                        Accessible.description: text
                        ToolTip.text: "No output endpoint is available; refresh after connecting a device"
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                    Label {
                        objectName: "endpointUnavailableState"
                        visible: window.endpointSelectionBridge === null
                        text: "Output endpoint discovery is unavailable in this build."
                        Accessible.name: "Output endpoint discovery availability"
                        Accessible.role: Accessible.StaticText
                        Accessible.description: text
                        ToolTip.text: "Output endpoint discovery is unavailable in this build"
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                    Label {
                        objectName: "endpointRecoveryGuidance"
                        visible: window.endpointSelectionBridge && window.endpointSelectionBridge.status.indexOf("Error") >= 0
                        text: "Output endpoint recovery is available: connect an output device and refresh the endpoint list."
                        Accessible.name: "Output endpoint recovery guidance"
                        Accessible.role: Accessible.StaticText
                        Accessible.description: text
                        ToolTip.text: "Connect an output device and refresh endpoint discovery"
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                    Label {
                        objectName: "endpointRecoveryAnnouncement"
                        text: window.endpointSelectionBridge && window.endpointSelectionBridge.status.indexOf("Error") >= 0
                            ? "Endpoint retry failed; check device permission and connect an output device before refreshing."
                            : ""
                        visible: text !== ""
                        Accessible.name: "Endpoint recovery announcement: " + text
                        Accessible.role: Accessible.StaticText
                        Accessible.description: "Live output-device permission and retry status."
                        ToolTip.text: "Output endpoint retry and permission status"
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                    ComboBox {
                        id: outputDevice
                        objectName: "outputDevice"
                        activeFocusOnTab: true
                        model: ["Default system output"]
                        currentIndex: 0
                        enabled: window.endpointSelectionBridge !== null && count > 0
                        Accessible.name: "Output device"
                        Accessible.role: Accessible.ComboBox
                        Accessible.description: enabled ? "Current output device: " + currentText + ". Monitoring follows the operating system default output device." : "No output device is currently available for monitoring."
                        ToolTip.text: "Current system output device used for monitoring"
                        Layout.fillWidth: true
                    }
                    Label {
                        id: permissionGuidance
                        objectName: "permissionGuidance"
                        text: Qt.platform.os === "osx"
                              ? "On macOS 14.2 or later, allow Beatglass in System Settings → Privacy & Security → Screen & System Audio Recording, then relaunch Beatglass before monitoring."
                              : "System audio capture permission is not available yet; monitoring will remain stopped until a device is detected."
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                        Accessible.name: "Audio capture permission guidance"
                        Accessible.role: Accessible.StaticText
                        Accessible.description: text
                        ToolTip.text: "Audio capture permission and recovery guidance"
                    }
                    Button {
                        id: openCapturePermissionRecovery
                        objectName: "openCapturePermissionRecovery"
                        text: "Review capture access…"
                        activeFocusOnTab: true
                        Accessible.name: "Review audio capture access"
                        Accessible.description: "Review permission guidance and retry capture without changing the selected output device."
                        onClicked: window.dialogs.capturePermissionDialog.open()
                    }
                }
            }
            GroupBox {
                title: "Appearance"
                Accessible.name: "Appearance settings"
                Accessible.role: Accessible.Grouping
                Accessible.description: "Choose the color theme and motion preference for the desktop. Current settings: " + window.selectedTheme + ", " + (window.themePreferencesBridge && window.themePreferencesBridge.reduceMotion ? "reduced motion" : "full motion") + "."
                ToolTip.text: "Configure theme and motion preferences; current: " + window.selectedTheme + ", " + (window.themePreferencesBridge && window.themePreferencesBridge.reduceMotion ? "reduced motion" : "full motion")
                Layout.fillWidth: true
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 10
                    Label {
                        objectName: "appearanceState"
                        text: "Theme: " + window.selectedTheme + " · Motion: " + (window.themePreferencesBridge && window.themePreferencesBridge.reduceMotion ? "reduced" : "full")
                        Accessible.name: "Current appearance settings: " + text
                        Accessible.role: Accessible.StaticText
                        Accessible.description: text
                        ToolTip.text: "Current theme: " + window.selectedTheme + "; motion: " + (window.themePreferencesBridge && window.themePreferencesBridge.reduceMotion ? "reduced" : "full")
                        Layout.fillWidth: true
                    }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 12
                        Label {
                            text: "Visualization colors"
                            objectName: "visualizationColorsLabel"
                            color: window.activeFg
                            font.weight: Font.DemiBold
                            Accessible.role: Accessible.Heading
                            Accessible.name: "Visualization colors"
                            Accessible.description: "Choose the low, mid, and high frequency colors used by waveform and FFT views."
                        }
                        Row {
                            id: visualizationColorControls
                            objectName: "visualizationColorControls"
                            spacing: 6
                            Button {
                                id: lowColorButton
                                objectName: "lowVisualizationColor"
                                text: "Low"
                                activeFocusOnTab: true
                                implicitHeight: 28
                                leftPadding: 12
                                rightPadding: 12
                                Accessible.name: "Low frequency visualization color"
                                ToolTip.text: "Choose the low-frequency color"
                                contentItem: Text { text: lowColorButton.text; color: "#0b1118"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                background: Rectangle { color: window.visualizationLowColor; radius: 5; border.color: window.activeBorder; border.width: 1 }
                                onClicked: window.dialogs.lowColorDialog.open()
                            }
                            Button {
                                id: midColorButton
                                objectName: "midVisualizationColor"
                                text: "Mid"
                                activeFocusOnTab: true
                                implicitHeight: 28
                                leftPadding: 12
                                rightPadding: 12
                                Accessible.name: "Mid frequency visualization color"
                                ToolTip.text: "Choose the mid-frequency color"
                                contentItem: Text { text: midColorButton.text; color: "#0b1118"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                background: Rectangle { color: window.visualizationMidColor; radius: 5; border.color: window.activeBorder; border.width: 1 }
                                onClicked: window.dialogs.midColorDialog.open()
                            }
                            Button {
                                id: highColorButton
                                objectName: "highVisualizationColor"
                                text: "High"
                                activeFocusOnTab: true
                                implicitHeight: 28
                                leftPadding: 12
                                rightPadding: 12
                                Accessible.name: "High frequency visualization color"
                                ToolTip.text: "Choose the high-frequency color"
                                contentItem: Text { text: highColorButton.text; color: "#0b1118"; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                background: Rectangle { color: window.visualizationHighColor; radius: 5; border.color: window.activeBorder; border.width: 1 }
                                onClicked: window.dialogs.highColorDialog.open()
                            }
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        Switch {
                            id: reduceMotion
                            objectName: "reduceMotion"
                            text: "Reduce motion"
                            checked: window.themePreferencesBridge ? window.themePreferencesBridge.reduceMotion : false
                            activeFocusOnTab: true
                            Accessible.name: "Reduce motion"
                            Accessible.role: Accessible.CheckBox
                            Accessible.description: "Reduce animation and transition effects in the desktop presentation; currently " + (checked ? "enabled" : "disabled")
                            ToolTip.text: checked ? "Reduced motion is enabled; disable to restore transitions" : "Enable reduced motion to minimize animation and transitions"
                            onClicked: window.setReduceMotionPreference(checked)
                        }
                        Item { Layout.fillWidth: true }
                        Button {
                            id: resetAppearance
                            objectName: "resetAppearance"
                            text: "Reset appearance"
                            visible: !window.compactHeader
                            activeFocusOnTab: true
                            Accessible.name: "Reset appearance settings"
                            Accessible.role: Accessible.Button
                            Accessible.description: "Restore the default theme and turn off reduced motion. Current settings: " + window.selectedTheme + ", " + (window.themePreferencesBridge && window.themePreferencesBridge.reduceMotion ? "reduced motion" : "full motion") + "."
                            ToolTip.text: "Reset " + window.selectedTheme + " and " + (window.themePreferencesBridge && window.themePreferencesBridge.reduceMotion ? "reduced" : "full") + " motion to defaults"
                            onClicked: {
                                window.resetAppearancePreferences()
                                window.appHeader.themeSelector.currentIndex = window.selectedThemeIndex
                                resetAppearance.forceActiveFocus()
                            }
                        }
                    }
                    Label {
                        objectName: "themePreferenceAnnouncement"
                        text: window.themePreferenceAnnouncement
                        visible: text !== ""
                        color: window.activeMuted
                        font.pixelSize: 12
                        Accessible.name: "Theme preference announcement: " + text
                        Accessible.role: Accessible.StaticText
                        Accessible.description: "Live appearance and reduced-motion preference state."
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                    }
                }
            }
            GroupBox {
                title: "System tray"
                objectName: "systemTraySettings"
                Accessible.name: "System tray settings"
                Accessible.role: Accessible.Grouping
                Accessible.description: "Configure whether closing the Beatglass window keeps the application running in the taskbar or system tray."
                ToolTip.text: "Configure taskbar and system tray close behavior"
                Layout.fillWidth: true
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    CheckBox {
                        id: closeToTrayToggle
                        objectName: "closeToTrayToggle"
                        text: "Close window to taskbar / system tray"
                        checked: window.trayBridge ? window.trayBridge.closeToTray : false
                        enabled: window.trayBridge !== null && window.trayBridge.trayAvailable
                        activeFocusOnTab: true
                        Accessible.name: "Close window to taskbar or system tray"
                        Accessible.role: Accessible.CheckBox
                        Accessible.description: "Keep Beatglass running in the taskbar or system tray when closing the window; currently " + (checked ? "enabled" : "disabled") + "."
                        ToolTip.text: "Keep Beatglass running in the taskbar / system tray when closing the window"
                        onToggled: {
                            if (window.trayBridge)
                                window.trayBridge.closeToTray = checked
                        }
                        Connections {
                            target: window.trayBridge
                            function onCloseToTrayChanged() {
                                closeToTrayToggle.checked = window.trayBridge.closeToTray
                            }
                        }
                    }
                    Label {
                        text: "Keep Beatglass running in the taskbar / system tray when closing the window. Use the tray icon menu to reopen Beatglass, toggle the overlay, or quit."
                        color: window.activeMuted
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                        Accessible.name: "Close to tray description"
                        Accessible.role: Accessible.StaticText
                        Accessible.description: text
                    }
                    Label {
                        id: trayStatusLabel
                        objectName: "trayStatusLabel"
                        text: !window.trayBridge || !window.trayBridge.trayAvailable
                            ? "System tray unavailable on this desktop session. Closing the window will quit Beatglass."
                            : (window.trayBridge.trayVisible
                                ? (window.trayBridge.closeToTray
                                    ? "System tray icon active · closing the window minimizes Beatglass to the tray."
                                    : "System tray icon active · closing the window quits Beatglass.")
                                : "System tray available · icon is currently hidden.")
                        color: window.trayBridge && window.trayBridge.trayVisible ? window.activeAccent : window.activeMuted
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                        Accessible.name: "System tray status: " + text
                        Accessible.role: Accessible.StaticText
                        Accessible.description: text
                    }
                }
            }
            Label {
                objectName: "settingsStatus"
                color: window.activeMuted
                text: "Settings are saved for this desktop profile. User audio files are never modified."
                Accessible.name: "Settings status: " + text
                Accessible.role: Accessible.StaticText
                Accessible.description: "Settings persistence status and user-audio safety guarantee."
                ToolTip.text: "Settings persistence and source-file safety"
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Item { Layout.preferredHeight: 24 }
        }
    }
}
