import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

Item {
    id: root
    required property var appWindow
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
        width: Math.min(root.appWindow.width - 48, 620)
        onOpened: {
            outputPickerSearch.forceActiveFocus()
            if (root.appWindow.endpointSelectionBridge) root.appWindow.endpointSelectionBridge.refresh()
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
                text: !root.appWindow.endpointSelectionBridge ? "Output discovery unavailable." : root.appWindow.endpointSelectionBridge.error !== "" ? "Permission or discovery error: " + root.appWindow.endpointSelectionBridge.error : root.appWindow.endpointSelectionBridge.endpoints.length === 0 ? "No output devices available. Check permissions, then refresh." : "Select an output device for monitor-only capture."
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
                model: root.appWindow.endpointSelectionBridge ? root.appWindow.endpointSelectionBridge.endpoints : []
                delegate: ItemDelegate {
                    required property var modelData
                    width: outputPickerList.width
                    visible: outputPickerSearch.text === "" || String(modelData.name).toLowerCase().indexOf(outputPickerSearch.text.toLowerCase()) >= 0
                    height: visible ? implicitHeight : 0
                    text: String(modelData.name) + (modelData.default ? " · default" : "") + (root.appWindow.endpointSelectionBridge && root.appWindow.endpointSelectionBridge.selectedEndpoint === modelData.id ? " · selected" : "")
                    activeFocusOnTab: visible
                    Accessible.name: text
                    onClicked: {
                        const accepted = root.appWindow.endpointSelectionBridge && root.appWindow.endpointSelectionBridge.select(modelData.id)
                        root.appWindow.overlayCaptureEvidenceStale = true
                        if (accepted && root.appWindow.captureMonitorBridge) root.appWindow.captureMonitorBridge.start()
                        if (accepted) outputPickerDialog.close()
                    }
                }
                Keys.onEscapePressed: outputPickerDialog.reject()
            }
            Button {
                objectName: "refreshOutputPicker"
                text: "Refresh devices"
                activeFocusOnTab: true
                enabled: root.appWindow.endpointSelectionBridge !== null
                Accessible.name: "Refresh output devices"
                Accessible.description: "Re-enumerate output devices after a permission change or device connection."
                onClicked: root.appWindow.endpointSelectionBridge.refresh()
            }
        }
    }

    ColorDialog {
        id: lowColorDialog
        title: "Choose low-frequency visualization color"
        selectedColor: root.appWindow.visualizationLowColor
        onAccepted: if (root.appWindow.themePreferencesBridge) root.appWindow.themePreferencesBridge.lowColor = selectedColor
    }
    ColorDialog {
        id: midColorDialog
        title: "Choose mid-frequency visualization color"
        selectedColor: root.appWindow.visualizationMidColor
        onAccepted: if (root.appWindow.themePreferencesBridge) root.appWindow.themePreferencesBridge.midColor = selectedColor
    }
    ColorDialog {
        id: highColorDialog
        title: "Choose high-frequency visualization color"
        selectedColor: root.appWindow.visualizationHighColor
        onAccepted: if (root.appWindow.themePreferencesBridge) root.appWindow.themePreferencesBridge.highColor = selectedColor
    }

    Timer {
        id: metadataRetryCooldown
        interval: 750
        repeat: false
        onTriggered: root.appWindow.metadataRetryPending = false
    }

    Timer {
        id: addFolderScanTimer
        interval: 80
        repeat: true
        onTriggered: {
            root.appWindow.addFolderScanProgress = Math.min(100, root.appWindow.addFolderScanProgress + 10)
            if (root.appWindow.addFolderScanProgress >= 100) {
                stop()
                root.appWindow.finishAddFolderScan()
            }
        }
    }

    FolderDialog {
        id: addFolderPicker
        title: "Choose a music folder to add"
        currentFolder: root.appWindow.browseFolder
        onAccepted: {
            root.appWindow.pendingAddFolder = selectedFolder
            root.appWindow.addFolderState = "ready"
            addFolderDialog.open()
        }
        onRejected: root.appWindow.libraryPage.addFolder.forceActiveFocus()
    }

    Dialog {
        id: addFolderDialog
        objectName: "addFolderDialog"
        title: "Add a music folder"
        modal: true
        width: Math.min(root.appWindow.width - 48, 620)
        contentItem: ColumnLayout {
            spacing: 12
            Label { text: "Choose a folder to index. Your files stay where they are."; wrapMode: Text.WordWrap; Layout.fillWidth: true }
            Label { objectName: "addFolderPath"; text: root.appWindow.urlToLocalPath(root.appWindow.pendingAddFolder); elide: Text.ElideMiddle; Layout.fillWidth: true; Accessible.name: "Selected folder: " + text }
            Label {
                objectName: "addFolderStatus"
                text: root.appWindow.addFolderState === "scanning" ? "Scanning supported audio… " + root.appWindow.addFolderScanProgress + "%" : root.appWindow.addFolderState === "duplicate" ? "This folder is already in your Library." : root.appWindow.addFolderState === "error" ? "The folder could not be scanned. Check access and retry." : root.appWindow.addFolderState === "success" ? "Folder added successfully." : "Ready to scan"
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
                Accessible.role: Accessible.StaticText
                Accessible.name: "Add folder status: " + text
            }
            ProgressBar { objectName: "addFolderProgress"; from: 0; to: 100; value: root.appWindow.addFolderScanProgress; visible: root.appWindow.addFolderState === "scanning"; Layout.fillWidth: true }
            Label { text: "Beatglass indexes supported audio and builds local waveform/FFT metadata. It never moves, tags, or overwrites your files."; wrapMode: Text.WordWrap; Layout.fillWidth: true }
            RowLayout {
                Layout.fillWidth: true
                Button {
                    id: addFolderConfirm
                    objectName: "addFolderConfirm"
                    text: root.appWindow.addFolderState === "duplicate" ? "Choose another" : "Add folder"
                    enabled: root.appWindow.addFolderState === "ready" || root.appWindow.addFolderState === "duplicate" || root.appWindow.addFolderState === "error"
                    onClicked: root.appWindow.addFolderState === "duplicate" ? addFolderPicker.open() : root.appWindow.startAddFolderScan()
                }
                Button {
                    id: addFolderRetry
                    objectName: "addFolderRetry"
                    text: "Retry"
                    visible: root.appWindow.addFolderState === "error"
                    onClicked: { root.appWindow.addFolderState = "ready"; root.appWindow.startAddFolderScan() }
                }
                Button {
                    id: addFolderCancel
                    objectName: "addFolderCancel"
                    text: root.appWindow.addFolderState === "scanning" ? "Cancel scan" : "Cancel"
                    onClicked: {
                        addFolderScanTimer.stop()
                        root.appWindow.addFolderState = "ready"
                        addFolderDialog.close()
                        root.appWindow.libraryPage.addFolder.forceActiveFocus()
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
        width: Math.min(root.appWindow.width - 48, 560)
        contentItem: ColumnLayout {
            spacing: 12
            Label { objectName: "removeFolderPath"; text: root.appWindow.pendingRemoveFolder; elide: Text.ElideMiddle; Layout.fillWidth: true; Accessible.name: "Directory to remove: " + text }
            Label { text: "This removes the directory from Beatglass's scan list. Source audio and files are not changed."; wrapMode: Text.WordWrap; Layout.fillWidth: true }
            RowLayout {
                Layout.fillWidth: true
                Button {
                    id: removeFolderConfirm
                    objectName: "removeFolderConfirm"
                    text: "Remove directory"
                    onClicked: {
                        if (typeof libraryPreferences !== "undefined") {
                            for (const entry of libraryPreferences.roots)
                                if (entry.path === root.appWindow.pendingRemoveFolder)
                                    libraryPreferences.removeFolder(entry.sourceId)
                        }
                        root.appWindow.announceVisualizationRecovery("Library directory removed; remaining directories stay configured.")
                        removeFolderDialog.close()
                        root.appWindow.settingsPage.addLibraryDirectory.forceActiveFocus()
                    }
                }
                Button {
                    id: removeFolderCancel
                    objectName: "removeFolderCancel"
                    text: "Cancel"
                    onClicked: {
                        removeFolderDialog.close()
                        root.appWindow.settingsPage.addLibraryDirectory.forceActiveFocus()
                    }
                }
            }
        }
        onOpened: removeFolderCancel.forceActiveFocus()
        onRejected: {
            removeFolderDialog.close()
            root.appWindow.settingsPage.addLibraryDirectory.forceActiveFocus()
        }
    }

    Dialog {
        id: capturePermissionDialog
        objectName: "capturePermissionDialog"
        title: "Capture access and recovery"
        modal: true
        width: Math.min(root.appWindow.width - 48, 620)
        contentItem: ColumnLayout {
            spacing: 12
            Label {
                objectName: "capturePermissionStatus"
                text: root.appWindow.endpointSelectionBridge && root.appWindow.endpointSelectionBridge.status.indexOf("Error") >= 0 ? "Capture access or endpoint discovery needs attention." : "Capture access is required for live monitoring."
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
                Accessible.role: Accessible.StaticText
            }
            Label {
                text: root.appWindow.settingsPage ? root.appWindow.settingsPage.permissionGuidance.text : ""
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
                        if (root.appWindow.endpointSelectionBridge) root.appWindow.endpointSelectionBridge.refresh()
                        if (root.appWindow.captureMonitorBridge && root.appWindow.captureMonitorBridge.start) root.appWindow.captureMonitorBridge.start()
                        capturePermissionDialog.close()
                        root.appWindow.settingsPage.openOutputPicker.forceActiveFocus()
                    }
                }
                Button {
                    id: capturePermissionCancel
                    objectName: "capturePermissionCancel"
                    text: "Cancel"
                    onClicked: {
                        capturePermissionDialog.close()
                        root.appWindow.settingsPage.openCapturePermissionRecovery.forceActiveFocus()
                    }
                }
            }
        }
        onOpened: capturePermissionCancel.forceActiveFocus()
        onRejected: {
            capturePermissionDialog.close()
            root.appWindow.settingsPage.openCapturePermissionRecovery.forceActiveFocus()
        }
    }

    FolderDialog {
        id: folderPicker
        title: "Choose a folder to browse"
        currentFolder: root.appWindow.browseFolder
        onAccepted: {
            root.appWindow.browseFolder = selectedFolder
            if (typeof libraryPreferences !== "undefined") libraryPreferences.addFolder(root.appWindow.urlToLocalPath(selectedFolder))
            root.appWindow.catalogDiagnostic = ""
            root.appWindow.libraryPage.search.text = ""
            root.appWindow.recursiveCatalogActive = false
            root.appWindow.recursiveCatalogRows = []
            root.appWindow.resetLibraryBrowserSelection("Library folder selected; choose an audio file to inspect or analyze.")
        }
        onRejected: root.appWindow.handleLibraryFolderChooserRejected()
    }
}
