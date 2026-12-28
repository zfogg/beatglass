import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

Item {
    id: root
    required property var window
    readonly property var addFolder: window && window.libraryPage ? window.libraryPage.addFolder : null
    readonly property var addLibraryDirectory: window && window.settingsPage ? window.settingsPage.addLibraryDirectory : null
    readonly property var openCapturePermissionRecovery: window && window.settingsPage ? window.settingsPage.openCapturePermissionRecovery : null
    visible: false

    property alias outputPickerDialog: outputPickerDialog
    property alias lowColorDialog: lowColorDialog
    property alias midColorDialog: midColorDialog
    property alias highColorDialog: highColorDialog
    property alias metadataRetryCooldown: metadataRetryCooldown
    property alias addFolderScanTimer: addFolderScanTimer
    property alias addFolderPicker: addFolderPicker
    property alias addFolderDialog: addFolderDialog
    property alias removeFolderDialog: removeFolderDialog
    property alias capturePermissionDialog: capturePermissionDialog
    property alias folderPicker: folderPicker

    Dialog {
        id: outputPickerDialog
        objectName: "outputPickerDialog"
        title: "Choose output device"
        modal: true
        standardButtons: Dialog.Cancel
        width: Math.min(window.width - 48, 620)
        onOpened: {
            outputPickerSearch.forceActiveFocus()
            if (window.endpointSelectionBridge) window.endpointSelectionBridge.refresh()
        }
        contentItem: ColumnLayout {
            spacing: 8
            TextField {
                id: outputPickerSearch
                objectName: "outputPickerSearch"
                placeholderText: "Search output devices"
                activeFocusOnTab: true
                Layout.fillWidth: true
                Accessible.name: "Search output devices"
                Accessible.description: "Filter enumerated output devices by name."
            }
            Label {
                objectName: "outputPickerState"
                text: !window.endpointSelectionBridge ? "Output discovery unavailable." : window.endpointSelectionBridge.error !== "" ? "Permission or discovery error: " + window.endpointSelectionBridge.error : window.endpointSelectionBridge.endpoints.length === 0 ? "No output devices available. Check permissions, then refresh." : "Select an output device for monitor-only capture."
                Accessible.name: "Output picker state"
                Accessible.role: Accessible.StaticText
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
            }
            ListView {
                id: outputPickerList
                objectName: "outputPickerList"
                Layout.fillWidth: true
                Layout.preferredHeight: 220
                clip: true
                model: window.endpointSelectionBridge ? window.endpointSelectionBridge.endpoints : []
                delegate: ItemDelegate {
                    required property var modelData
                    width: outputPickerList.width
                    visible: outputPickerSearch.text === "" || String(modelData.name).toLowerCase().indexOf(outputPickerSearch.text.toLowerCase()) >= 0
                    height: visible ? implicitHeight : 0
                    text: String(modelData.name) + (modelData.default ? " · default" : "") + (window.endpointSelectionBridge && window.endpointSelectionBridge.selectedEndpoint === modelData.id ? " · selected" : "")
                    activeFocusOnTab: visible
                    Accessible.name: text
                    onClicked: {
                        const accepted = window.endpointSelectionBridge && window.endpointSelectionBridge.select(modelData.id)
                        window.overlayCaptureEvidenceStale = true
                        if (accepted && window.captureMonitorBridge) window.captureMonitorBridge.start()
                        if (accepted) outputPickerDialog.close()
                    }
                }
                Keys.onEscapePressed: outputPickerDialog.reject()
            }
            Button {
                objectName: "refreshOutputPicker"
                text: "Refresh devices"
                activeFocusOnTab: true
                enabled: window.endpointSelectionBridge !== null
                Accessible.name: "Refresh output devices"
                Accessible.description: "Re-enumerate output devices after a permission change or device connection."
                onClicked: window.endpointSelectionBridge.refresh()
            }
        }
    }

    ColorDialog {
        id: lowColorDialog
        title: "Choose low-frequency visualization color"
        selectedColor: window.visualizationLowColor
        onAccepted: if (window.themePreferencesBridge) window.themePreferencesBridge.lowColor = selectedColor
    }
    ColorDialog {
        id: midColorDialog
        title: "Choose mid-frequency visualization color"
        selectedColor: window.visualizationMidColor
        onAccepted: if (window.themePreferencesBridge) window.themePreferencesBridge.midColor = selectedColor
    }
    ColorDialog {
        id: highColorDialog
        title: "Choose high-frequency visualization color"
        selectedColor: window.visualizationHighColor
        onAccepted: if (window.themePreferencesBridge) window.themePreferencesBridge.highColor = selectedColor
    }

    Timer {
        id: metadataRetryCooldown
        interval: 750
        repeat: false
        onTriggered: window.metadataRetryPending = false
    }

    Timer {
        id: addFolderScanTimer
        interval: 80
        repeat: true
        onTriggered: {
            window.addFolderScanProgress = Math.min(100, window.addFolderScanProgress + 10)
            if (window.addFolderScanProgress >= 100) {
                stop()
                window.finishAddFolderScan()
            }
        }
    }

    FolderDialog {
        id: addFolderPicker
        title: "Choose a music folder to add"
        currentFolder: window.browseFolder
        onAccepted: {
            window.pendingAddFolder = selectedFolder
            window.addFolderState = "ready"
            addFolderDialog.open()
        }
        onRejected: addFolder.forceActiveFocus()
    }

    Dialog {
        id: addFolderDialog
        objectName: "addFolderDialog"
        title: "Add a music folder"
        modal: true
        width: Math.min(window.width - 48, 620)
        contentItem: ColumnLayout {
            spacing: 12
            Label { text: "Choose a folder to index. Your files stay where they are."; wrapMode: Text.WordWrap; Layout.fillWidth: true }
            Label { objectName: "addFolderPath"; text: window.urlToLocalPath(window.pendingAddFolder); elide: Text.ElideMiddle; Layout.fillWidth: true; Accessible.name: "Selected folder: " + text }
            Label {
                objectName: "addFolderStatus"
                text: window.addFolderState === "scanning" ? "Scanning supported audio… " + window.addFolderScanProgress + "%" : window.addFolderState === "duplicate" ? "This folder is already in your Library." : window.addFolderState === "error" ? "The folder could not be scanned. Check access and retry." : window.addFolderState === "success" ? "Folder added successfully." : "Ready to scan"
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
                Accessible.role: Accessible.StaticText
                Accessible.name: "Add folder status: " + text
            }
            ProgressBar { objectName: "addFolderProgress"; from: 0; to: 100; value: window.addFolderScanProgress; visible: window.addFolderState === "scanning"; Layout.fillWidth: true }
            Label { text: "Beatglass indexes supported audio and builds local waveform/FFT metadata. It never moves, tags, or overwrites your files."; wrapMode: Text.WordWrap; Layout.fillWidth: true }
            RowLayout {
                Layout.fillWidth: true
                Button {
                    id: addFolderConfirm
                    objectName: "addFolderConfirm"
                    text: window.addFolderState === "duplicate" ? "Choose another" : "Add folder"
                    enabled: window.addFolderState === "ready" || window.addFolderState === "duplicate" || window.addFolderState === "error"
                    onClicked: window.addFolderState === "duplicate" ? addFolderPicker.open() : window.startAddFolderScan()
                }
                Button {
                    id: addFolderRetry
                    objectName: "addFolderRetry"
                    text: "Retry"
                    visible: window.addFolderState === "error"
                    onClicked: { window.addFolderState = "ready"; window.startAddFolderScan() }
                }
                Button {
                    id: addFolderCancel
                    objectName: "addFolderCancel"
                    text: window.addFolderState === "scanning" ? "Cancel scan" : "Cancel"
                    onClicked: {
                        addFolderScanTimer.stop()
                        window.addFolderState = "ready"
                        addFolderDialog.close()
                        window.libraryPage.addFolder.forceActiveFocus()
                    }
                }
            }
        }
        onOpened: addFolderConfirm.forceActiveFocus()
    }

    Dialog {
        id: removeFolderDialog
        objectName: "removeFolderDialog"
        title: "Remove Library directory?"
        modal: true
        width: Math.min(window.width - 48, 560)
        contentItem: ColumnLayout {
            spacing: 12
            Label { objectName: "removeFolderPath"; text: window.pendingRemoveFolder; elide: Text.ElideMiddle; Layout.fillWidth: true; Accessible.name: "Directory to remove: " + text }
            Label { text: "This removes the directory from Beatglass's scan list. Source audio and files are not changed."; wrapMode: Text.WordWrap; Layout.fillWidth: true }
            RowLayout {
                Layout.fillWidth: true
                Button {
                    id: removeFolderConfirm
                    objectName: "removeFolderConfirm"
                    text: "Remove directory"
                    onClicked: {
                        if (typeof libraryPreferences !== "undefined") {
                            for (const root of libraryPreferences.roots)
                                if (root.path === window.pendingRemoveFolder)
                                    libraryPreferences.removeFolder(root.sourceId)
                        }
                        window.announceVisualizationRecovery("Library directory removed; remaining directories stay configured.")
                        removeFolderDialog.close()
                        window.settingsPage.addLibraryDirectory.forceActiveFocus()
                    }
                }
                Button {
                    id: removeFolderCancel
                    objectName: "removeFolderCancel"
                    text: "Cancel"
                    onClicked: {
                        removeFolderDialog.close()
                        window.settingsPage.addLibraryDirectory.forceActiveFocus()
                    }
                }
            }
        }
        onOpened: removeFolderCancel.forceActiveFocus()
        onRejected: { removeFolderDialog.close(); addLibraryDirectory.forceActiveFocus() }
    }

    Dialog {
        id: capturePermissionDialog
        objectName: "capturePermissionDialog"
        title: "Capture access and recovery"
        modal: true
        width: Math.min(window.width - 48, 620)
        contentItem: ColumnLayout {
            spacing: 12
            Label {
                objectName: "capturePermissionStatus"
                text: window.endpointSelectionBridge && window.endpointSelectionBridge.status.indexOf("Error") >= 0 ? "Capture access or endpoint discovery needs attention." : "Capture access is required for live monitoring."
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
                Accessible.role: Accessible.StaticText
            }
            Label {
                text: window.settingsPage ? window.settingsPage.permissionGuidance.text : ""
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            RowLayout {
                Layout.fillWidth: true
                Button {
                    id: capturePermissionRetry
                    objectName: "capturePermissionRetry"
                    text: "Retry capture"
                    onClicked: {
                        if (window.endpointSelectionBridge) window.endpointSelectionBridge.refresh()
                        if (window.captureMonitorBridge && window.captureMonitorBridge.start) window.captureMonitorBridge.start()
                        capturePermissionDialog.close()
                        window.settingsPage.openOutputPicker.forceActiveFocus()
                    }
                }
                Button {
                    id: capturePermissionCancel
                    objectName: "capturePermissionCancel"
                    text: "Cancel"
                    onClicked: {
                        capturePermissionDialog.close()
                        window.settingsPage.openCapturePermissionRecovery.forceActiveFocus()
                    }
                }
            }
        }
        onOpened: capturePermissionCancel.forceActiveFocus()
        onRejected: { capturePermissionDialog.close(); openCapturePermissionRecovery.forceActiveFocus() }
    }

    FolderDialog {
        id: folderPicker
        title: "Choose a folder to browse"
        currentFolder: window.browseFolder
        onAccepted: {
            window.browseFolder = selectedFolder
            if (typeof libraryPreferences !== "undefined") libraryPreferences.addFolder(window.urlToLocalPath(selectedFolder))
            window.catalogDiagnostic = ""
            window.libraryPage.search.text = ""
            window.recursiveCatalogActive = false
            window.recursiveCatalogRows = []
            window.resetLibraryBrowserSelection("Library folder selected; choose an audio file to inspect or analyze.")
        }
        onRejected: window.handleLibraryFolderChooserRejected()
    }
}
