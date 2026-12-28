import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qt.labs.folderlistmodel

Item {
    id: root
    required property var window
    required property var files
    readonly property var navigation: window ? window.navigation : null
    objectName: "libraryPage"
    property bool splitViewEnabled: window.librarySplitView
    Accessible.description: "Library workspace with browse and selected-source detail panes. Layout mode: " + window.v2LayoutMode

    property alias librarySelectionStatus: librarySelectionStatus
    property alias libraryShortcutHelp: libraryShortcutHelp
    property alias chooseFolder: chooseFolder
    property alias addFolder: addFolder
    property alias addFolderRecursively: addFolderRecursively
    property alias parentFolder: parentFolder
    property alias refreshFolder: refreshFolder
    property alias clearSavedFolder: clearSavedFolder
    property alias folderPath: folderPath
    property alias search: search
    property alias sortOrder: sortOrder
    property alias catalogResultCount: catalogResultCount
    property alias browser: browser
    property alias playbackCard: playbackCard
    property alias returnToFolderBrowser: returnToFolderBrowser
    property alias analyzeRecursiveResults: analyzeRecursiveResults
    property alias recursiveResultsView: recursiveResultsView
    property alias clearSelectedAudio: clearSelectedAudio
    property alias analyzeSelectedAudio: analyzeSelectedAudio
    property alias metadataStatusLabel: metadataStatusLabel
    property alias retryMetadata: retryMetadata
    property alias metadataErrorGuidance: metadataErrorGuidance
    property alias analysisUncertainty: analysisUncertainty
    property alias analysisFreshness: analysisFreshness
    property alias analysisProvenance: analysisProvenance
    property alias analysisProgress: analysisProgress
    property alias analysisSourcePath: analysisSourcePath
    property alias analysisFailureReason: analysisFailureReason
    property alias analysisRecoveryStatus: analysisRecoveryStatus
    property alias reopenStorage: reopenStorage
    property alias analysisBatchStatus: analysisBatchStatus
    property alias analysisQueueProgress: analysisQueueProgress
    property alias analysisBatchProgressBar: analysisBatchProgressBar
    property alias analysisBatchLastResult: analysisBatchLastResult
    property alias analysisBatchPublicationSummary: analysisBatchPublicationSummary
    property alias analysisBatchLastSource: analysisBatchLastSource
    property alias selectLatestPublishedSource: selectLatestPublishedSource
    property alias analysisRecoveryNextAction: analysisRecoveryNextAction
    property alias analysisAdmissionStatus: analysisAdmissionStatus
    property alias cacheContent: cacheContent
    property alias cacheEngine: cacheEngine
    property alias cacheConfig: cacheConfig
    property alias cacheMode: cacheMode
    property alias persistedRecoveryRuns: persistedRecoveryRuns
    property alias discardPersistedRecoveryButton: discardPersistedRecoveryButton
    property alias retryPersistedRecovery: retryPersistedRecovery
    property alias retryAnalysis: retryAnalysis
    property alias retryAdmittedAnalysis: retryAdmittedAnalysis

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true
        ColumnLayout {
            width: parent.width - 48
            x: 24
            y: 20
            spacing: 12
            Label {
                text: "Library"
                color: window.activeFg
                font.pixelSize: 26
                font.bold: true
                Accessible.name: "Library"
                Accessible.role: Accessible.Heading
                ToolTip.text: "Browse local audio files and folders"
            }
            Label {
                objectName: "catalogStatus"
                color: window.activeMuted
                font.pixelSize: 13
                text: window.browseFolder.toString() !== "" && root.files.count > 0 ? (root.files.count + " catalog entries shown. Use the search field or open a folder to browse.") : "Choose a folder to browse local audio files."
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
                Accessible.name: "Library catalog status"
                Accessible.role: Accessible.StaticText
                ToolTip.text: "Current catalog result count"
                Accessible.description: text
            }
            Label {
                id: librarySelectionStatus
                objectName: "librarySelectionStatus"
                color: window.activeFg
                font.pixelSize: 13
                font.weight: Font.Medium
                activeFocusOnTab: true
                text: window.selectedAudioUrl.toString() === "" ? "No Library source selected." : "Selected source: " + window.selectedName
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                Accessible.name: "Library selection status: " + text
                Accessible.role: Accessible.StaticText
                Accessible.description: window.selectedAudioUrl.toString() === "" ? "No audio source is selected. Choose an audio file from the browser." : text + ". Playback and analysis actions apply to this source."
                ToolTip.text: Accessible.description
            }
            Label {
                id: libraryShortcutHelp
                objectName: "libraryShortcutHelp"
                activeFocusOnTab: true
                color: window.activeMuted
                font.pixelSize: 11
                maximumLineCount: 2
                elide: Text.ElideRight
                text: "Shortcuts: Ctrl+Alt+Shift+H help · Ctrl+F filter · Ctrl+Alt+Shift+Backspace clear filter · Ctrl+Alt+Shift+I folder path · Ctrl+Alt+Shift+W parent action · Ctrl+Alt+Shift+Z recursive action · Ctrl+Alt+Shift+J return action · Ctrl+Alt+Shift+B return now · Ctrl+Alt+Shift+K recursive analysis · Ctrl+Alt+Shift+U batch status · Ctrl+Alt+Shift+V recovery status · Ctrl+Alt+Shift+X admission status · Ctrl+Alt+Shift+G analysis progress · Ctrl+Alt+Shift+T analysis source · Ctrl+Alt+Shift+0 analysis freshness · Ctrl+Alt+Shift+9 analysis provenance · Ctrl+Alt+Shift+8 analysis uncertainty · Ctrl+Alt+Shift+7 analysis failure · Ctrl+Alt+Shift+6 queue progress · Ctrl+Alt+Shift+5 batch progress · Ctrl+Alt+Shift+4 batch result · Ctrl+Alt+Shift+3 publication summary · Ctrl+Alt+Shift+2 batch source · Ctrl+Alt+Shift+1 recovery action · Ctrl+Alt+Shift+F metadata error · Ctrl+Alt+L browser · Ctrl+Alt+Shift+L results · Ctrl+Alt+Shift+O sort control · Ctrl+Alt+Shift+M metadata status · Ctrl+Alt+Shift+N analysis action · Ctrl+Alt+Shift+Y playback action · Ctrl+Alt+Shift+Q refresh action · Ctrl+Alt+Shift+D folder chooser · Ctrl+Alt+Shift+C catalog status · Ctrl+Alt+Shift+E selection status · Ctrl+Alt+R recursive catalog · Ctrl+Alt+Up parent folder · Ctrl+R refresh folder · Ctrl+Alt+S reverse name order · Ctrl+Alt+Backspace clear selection"
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                Accessible.name: "Library keyboard shortcut help"
                Accessible.role: Accessible.StaticText
                Accessible.description: "Keyboard shortcuts for filtering, focusing results, reversing sort order, and clearing the current selection."
                ToolTip.text: Accessible.description
            }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                Button {
                    id: chooseFolder
                    text: "Choose folder…"
                    objectName: "chooseFolder"
                    leftPadding: 12
                    rightPadding: 12
                    activeFocusOnTab: true
                    Accessible.name: "Choose audio folder"
                    Accessible.role: Accessible.Button
                    Accessible.description: "Choose a local folder to browse"
                    ToolTip.text: "Choose a local folder to browse"
                    onClicked: window.openLibraryFolderChooser()
                }
                Button {
                    id: addFolder
                    objectName: "addFolder"
                    text: "Add folder…"
                    leftPadding: 12
                    rightPadding: 12
                    activeFocusOnTab: true
                    Accessible.name: "Add music folder"
                    Accessible.description: "Choose a local music folder, validate it, and scan supported audio without changing your files."
                    onClicked: window.dialogs.addFolderPicker.open()
                }
                Button {
                    id: addFolderRecursively
                    text: "Add folder recursively"
                    objectName: "addFolderRecursively"
                    leftPadding: 12
                    rightPadding: 12
                    activeFocusOnTab: true
                    enabled: window.libraryCatalogBridge !== null && window.browseFolder.toString() !== ""
                    Accessible.name: "Add folder recursively"
                    Accessible.role: Accessible.Button
                    Accessible.description: "Enumerate supported audio files in this folder and all descendant folders without following links."
                    ToolTip.text: "Enumerate supported audio files in this folder and all descendant folders"
                    onClicked: {
                            navigation.currentIndex = 0
                            window.clearSelectedAudio()
                            browser.currentIndex = -1
                        window.recursiveCatalogRows = window.configuredLibraryFolders().length > 0
                            ? window.scanConfiguredLibraryFolders()
                            : window.libraryCatalogBridge.browseRecursive(window.browseFolder, search.text)
                        window.recursiveCatalogActive = true
                        window.catalogDiagnostic = window.libraryCatalogBridge.lastDiagnostic
                        window.announceVisualizationRecovery(window.recursiveCatalogRows.length + " recursive catalog entries found; use the folder browser to inspect or select a source.")
                        recursiveResultsView.forceActiveFocus()
                    }
                }
                Button {
                    id: parentFolder
                    text: "Up"
                    objectName: "parentFolder"
                    activeFocusOnTab: true
                    enabled: window.browseFolder.toString() !== "" && root.files.parentFolder.toString() !== ""
                    onClicked: window.navigateLibraryParentFolder()
                    Accessible.name: "Go to parent folder"
                    Accessible.role: Accessible.Button
                    Accessible.description: "Go to the parent folder"
                    ToolTip.text: "Go to the parent folder"
                }
                Button {
                    id: refreshFolder
                    text: "Refresh"
                    objectName: "refreshFolder"
                    activeFocusOnTab: true
                    enabled: window.browseFolder.toString() !== ""
                    Accessible.name: "Refresh folder contents"
                    Accessible.role: Accessible.Button
                    Accessible.description: "Re-read the current folder so newly added, removed, or changed audio files are reflected."
                    ToolTip.text: "Refresh the current folder contents"
                    onClicked: {
                        root.files.refresh()
                        window.refreshCatalog()
                        window.resetLibraryBrowserSelection("Folder contents refreshed; entry selection cleared.")
                    }
                }
                Button {
                    id: clearSavedFolder
                    objectName: "clearSavedFolder"
                    text: "Forget folder"
                    enabled: typeof libraryPreferences !== "undefined" && libraryPreferences.folder !== ""
                    Accessible.name: "Forget saved Library folder"
                    Accessible.description: "Clear the persisted Library folder without modifying audio files."
                    onClicked: {
                        libraryPreferences.clearFolder()
                        window.clearSelectedAudio()
                        window.browseFolder = ""
                        window.announceVisualizationRecovery("Saved Library folder cleared; choose a folder to browse.")
                        clearSavedFolder.forceActiveFocus()
                    }
                }
            }
            Label {
                id: folderPath
                objectName: "folderPath"
                activeFocusOnTab: true
                color: window.activeMuted
                font.pixelSize: 12
                text: window.browseFolder.toString() || "No folder selected"
                elide: Text.ElideMiddle
                Layout.fillWidth: true
                Accessible.name: "Current folder: " + text
                Accessible.role: Accessible.StaticText
                ToolTip.text: "Current folder path"
            }
            RowLayout {
                Layout.fillWidth: true
                TextField {
                    id: search
                    objectName: "search"
                    placeholderText: "Filter file names"
                    Accessible.name: "Filter file names"
                    Accessible.role: Accessible.EditableText
                    Accessible.description: "Filter the current folder by audio or folder name"
                    ToolTip.text: "Filter the current folder by audio or folder name"
                    Layout.fillWidth: true
                    onTextChanged: { window.refreshCatalog(); browser.currentIndex = -1 }
                    onAccepted: { navigation.currentIndex = 0; window.announceVisualizationRecovery(root.files.count + " Library entries match the filter."); browser.forceActiveFocus() }
                    Keys.onEscapePressed: function(event) { window.clearLibraryFilter(browser); event.accepted = true }
                }
                Button {
                    id: sortOrder
                    objectName: "sortOrder"
                    text: window.sortDescending ? "Name ↓" : "Name ↑"
                    activeFocusOnTab: true
                    Accessible.name: "Reverse name sort order"
                    Accessible.role: Accessible.Button
                    Accessible.description: "Current order: " + (window.sortDescending ? "descending" : "ascending") + ". Activate to reverse file-name order."
                    ToolTip.text: "Reverse file-name sort order"
                    onClicked: window.toggleLibrarySort(sortOrder)
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Label { text: "Name"; font.bold: true; Layout.fillWidth: true; Accessible.name: "File name column"; Accessible.role: Accessible.ColumnHeader; ToolTip.text: "Audio file or folder name" }
                Label { text: "Type"; font.bold: true; Layout.preferredWidth: 100; Accessible.name: "File type column"; Accessible.role: Accessible.ColumnHeader; ToolTip.text: "Audio format or folder type" }
            }
            Label {
                id: catalogResultCount
                objectName: "catalogResultCount"
                activeFocusOnTab: true
                text: window.browseFolder.toString() === "" ? "Catalog: choose a folder" : window.recursiveCatalogActive ? "Recursive catalog: " + window.recursiveCatalogRows.length + " entries" : "Catalog: " + window.catalogRows.length + " matching entries"
                Accessible.name: "Catalog results: " + text
                Accessible.role: Accessible.StaticText
                Accessible.description: text
                ToolTip.text: "Current filtered catalog result count"
            }
            Label {
                objectName: "libraryBatchRecoveryBanner"
                visible: window.analysisJobBridge !== null && window.analysisJobBridge.batchAcceptedCount > 0
                text: visible ? ("Analysis batch: " + window.analysisJobBridge.status
                      + " · accepted " + window.analysisJobBridge.batchAcceptedCount
                      + " · complete " + window.analysisJobBridge.batchCompletedCount
                      + " · failed " + window.analysisJobBridge.batchFailedCount
                      + " · cancelled " + window.analysisJobBridge.batchCancelledCount
                      + ((window.analysisJobBridge.status === "Failed" || window.analysisJobBridge.status === "Cancelled") ? " · recovery actions available below" : "")) : ""
                Accessible.name: "Library analysis batch recovery: " + text
                Accessible.role: Accessible.StaticText
                Accessible.description: visible && (window.analysisJobBridge.status === "Failed" || window.analysisJobBridge.status === "Cancelled") ? text + ". Retry or discard the retained batch in the selected source panel; the prior result is cleared before retry." : visible ? text + ". Progress updates as worker outcomes are published." : "No analysis batch is active."
                ToolTip.text: visible ? Accessible.description : "Library analysis batch status"
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
            }
            Label {
                objectName: "libraryStorageRecoveryHealth"
                visible: typeof storageRecovery !== "undefined"
                text: visible ? ("Library storage: " + storageRecovery.status
                      + (storageRecovery.retryableRunIds.length > 0 ? " · " + storageRecovery.retryableRunIds.length + " saved run(s)" : " · no saved runs")) : ""
                Accessible.name: "Library storage recovery health"
                Accessible.role: Accessible.StaticText
                Accessible.description: visible && (storageRecovery.status === "Storage closed" || storageRecovery.status.indexOf("Storage error:") === 0)
                    ? text + ". Reopen storage before retrying or discarding saved analysis runs."
                    : visible ? text + ". Saved recovery state is synchronized with the Library controls." : "Storage recovery health is unavailable."
                ToolTip.text: visible ? Accessible.description : "Library storage recovery health"
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
            }
            Label {
                objectName: "libraryPlaybackRecoveryStatus"
                visible: window.playbackBridge !== null && window.selectedAudioUrl.toString() !== ""
                text: visible ? ("Library playback: " + window.playbackBridge.state + (window.playbackMatchesSelection ? " · selected source" : " · another source is open")) : ""
                Accessible.name: "Library playback recovery status"
                Accessible.role: Accessible.StaticText
                Accessible.description: visible && !window.playbackMatchesSelection ? text + ". Reopen selected playback to align the source before seeking." : visible ? text + ". Playback controls operate on the selected source." : "Playback status is unavailable."
                ToolTip.text: visible ? Accessible.description : "Library playback recovery status"
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
            }
            Frame {
                objectName: "browserFrame"
                Layout.fillWidth: true
                Layout.preferredHeight: 220
                Layout.minimumHeight: 160
                visible: !window.recursiveCatalogActive
                background: Rectangle {
                    color: window.activeSurface
                    border.color: window.activeBorder
                    border.width: 1
                    radius: window.v2Tokens.radiusLg
                }
                Accessible.name: "Library folder browser"
                Accessible.role: Accessible.Grouping
                Accessible.description: "Browse folders and audio files in the current location."
                ToolTip.text: "Library folder and audio-file browser"
                ListView {
                    id: browser
                    objectName: "browser"
                    anchors.fill: parent
                    clip: true
                    model: window.browseFolder.toString() === "" ? null : root.files
                    currentIndex: -1
                    keyNavigationEnabled: true
                    activeFocusOnTab: true
                    Accessible.name: "Folder contents"
                    Accessible.role: Accessible.List
                    Accessible.description: "Use Up and Down to select an entry, then Enter or Space to open a folder or select an audio file."
                    ToolTip.text: "Folder contents; use arrow keys to navigate"
                    Keys.onReturnPressed: function(event) { if (currentIndex >= 0) window.activateEntry(currentIndex); else window.announceVisualizationRecovery("Choose a Library entry before activating."); event.accepted = true }
                    Keys.onEnterPressed: function(event) { if (currentIndex >= 0) window.activateEntry(currentIndex); else window.announceVisualizationRecovery("Choose a Library entry before activating."); event.accepted = true }
                    Keys.onSpacePressed: function(event) { if (currentIndex >= 0) window.activateEntry(currentIndex); else window.announceVisualizationRecovery("Choose a Library entry before activating."); event.accepted = true }
                    Keys.onPressed: function(event) {
                        if (event.key === Qt.Key_Backspace && root.files.parentFolder.toString() !== "") {
                            window.clearSelectedAudio()
                            window.browseFolder = root.files.parentFolder
                            search.text = ""
                            window.recursiveCatalogActive = false
                            window.recursiveCatalogRows = []
                            window.announceVisualizationRecovery("Moved to the parent Library folder; choose an audio source to inspect.")
                            browser.currentIndex = -1
                            event.accepted = true
                        } else if (event.key === Qt.Key_Backspace) {
                            window.announceVisualizationRecovery("Already at the top Library folder; parent navigation is unavailable.")
                            event.accepted = true
                        }
                    }
                    Keys.onEscapePressed: function(event) { window.clearLibrarySelectionAndFilter(search); event.accepted = true }
                    ScrollBar.vertical: ScrollBar {}
                    delegate: ItemDelegate {
                        required property int index
                        required property string fileName
                        required property bool fileIsDir
                        width: ListView.view.width
                        highlighted: ListView.isCurrentItem
                        activeFocusOnTab: true
                        Accessible.name: fileName + (fileIsDir ? ", folder" : ", audio file")
                        Accessible.role: Accessible.ListItem
                        Accessible.description: fileIsDir ? "Open this folder" : "Select this audio file for metadata, analysis and playback"
                        ToolTip.text: fileIsDir ? "Open folder " + fileName : "Select audio file " + fileName
                        onClicked: { browser.currentIndex = index; window.activateEntry(index); event.accepted = true }
                        onDoubleClicked: { browser.currentIndex = index; window.activateEntry(index); if (!fileIsDir) playbackCard.playSelectedTrack.click() }
                        contentItem: RowLayout {
                            Label { text: fileName; elide: Text.ElideMiddle; Layout.fillWidth: true; Accessible.ignored: true }
                            Label { text: fileIsDir ? "Folder" : "Audio file"; color: window.activeMuted; Layout.preferredWidth: 100; Accessible.ignored: true }
                        }
                    }
                    Column {
                        anchors.centerIn: parent
                        objectName: "browserEmptyState"
                        visible: !window.browseFolder.toString() || (root.files.status === FolderListModel.Ready && root.files.count === 0)
                        spacing: 10
                        Accessible.name: "Library browser empty state"
                        Accessible.role: Accessible.Grouping
                        Accessible.description: "No folder entries are available; choose a folder to recover browsing."
                        ToolTip.text: "Library browser empty or unavailable state"
                        Label {
                            objectName: "browserEmptyMessage"
                            anchors.horizontalCenter: parent.horizontalCenter
                            color: window.activeMuted
                            text: window.browserEmptyMessage()
                            Accessible.name: "Library browser empty state: " + text
                            Accessible.role: Accessible.StaticText
                            Accessible.description: text + " Use Choose folder to recover from an empty or unreadable location."
                            ToolTip.text: "Library browser recovery state"
                        }
                        Button {
                            id: chooseFolderEmptyButton
                            objectName: "chooseFolderEmpty"
                            anchors.horizontalCenter: parent.horizontalCenter
                            implicitHeight: 34
                            leftPadding: 18
                            rightPadding: 18
                            text: "Choose folder…"
                            Accessible.name: "Choose a folder"
                            Accessible.role: Accessible.Button
                            Accessible.description: "Choose a local folder to populate the Library. Current state: " + window.browserEmptyMessage()
                            ToolTip.text: "Choose a local folder to recover the library"
                            contentItem: Text {
                                text: chooseFolderEmptyButton.text
                                color: window.activeAccentText
                                font.pixelSize: 13
                                font.bold: true
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                radius: 7
                                color: chooseFolderEmptyButton.hovered ? Qt.lighter(window.activeAccent, 1.08) : window.activeAccent
                                border.width: chooseFolderEmptyButton.activeFocus ? 2 : 0
                                border.color: window.activeFg
                            }
                            onClicked: { navigation.currentIndex = 0; window.announceVisualizationRecovery("Choose a Library folder dialog opened from the empty state."); window.dialogs.folderPicker.open(); chooseFolderEmptyButton.forceActiveFocus() }
                        }
                    }
                }
            }
            PlaybackControlsCard {
                id: playbackCard
                window: root.window
            }
            RowLayout {
                visible: window.recursiveCatalogActive
                Layout.fillWidth: true
                spacing: 8
                Button {
                    id: returnToFolderBrowser
                    objectName: "returnToFolderBrowser"
                    visible: window.recursiveCatalogActive
                    text: "Return to folder browser"
                    activeFocusOnTab: true
                    Accessible.name: "Return to folder browser"
                    Accessible.role: Accessible.Button
                    Accessible.description: "Close recursive results and return to the current folder browser."
                    ToolTip.text: "Return to the current folder browser"
                    onClicked: window.returnFromRecursiveResults()
                }
                Button {
                    id: analyzeRecursiveResults
                    objectName: "analyzeRecursiveResults"
                    visible: window.recursiveCatalogActive
                    text: "Analyze first files (up to 2 of " + window.recursiveAudioResultCount + ")"
                    enabled: window.analysisJobBridge !== null && window.analysisJobBridge.submitSelectedFiles !== undefined && window.recursiveAudioResultCount > 0 && window.analysisJobBridge.status !== "Queued" && window.analysisJobBridge.status !== "Running"
                    Accessible.name: "Analyze recursive audio results"
                    Accessible.role: Accessible.Button
                    Accessible.description: enabled ? "Fingerprint and queue up to two of the first available recursive audio results; the bounded queue reports accepted and rejected items." : "An analysis batch is already active; wait for completion or cancel before submitting another batch."
                    ToolTip.text: "Queue the first recursive audio results for offline analysis"
                    onClicked: {
                        window.navigation.currentIndex = 0
                        window.clearSelectedAudio()
                        const paths = []
                        for (let i = 0; i < window.recursiveCatalogRows.length && paths.length < 2; ++i) {
                            const row = window.recursiveCatalogRows[i]
                            if (row.audio) paths.push(row.path)
                        }
                        const accepted = window.analysisJobBridge.submitSelectedFiles(paths)
                        if (accepted > 0)
                            window.clearVisualizationForCaptureState("Recursive analysis queued; previous visualization evidence is stale until fresh accepted analysis.")
                        window.announceVisualizationRecovery(accepted + " recursive audio files accepted for analysis; " + window.analysisJobBridge.batchRejectedCount + " rejected; queue capacity " + window.analysisJobBridge.batchCapacity + "; status " + window.analysisJobBridge.status + ".")
                        analysisBatchStatus.forceActiveFocus()
                        recursiveResultsView.forceActiveFocus()
                    }
                }
            }
            Frame {
                objectName: "recursiveResultsFrame"
                visible: window.recursiveCatalogActive
                Layout.fillWidth: true
                Layout.preferredHeight: 220
                Accessible.name: "Recursive library results"
                Accessible.role: Accessible.Grouping
                Accessible.description: "Supported audio files found below the selected folder. Select an audio file to inspect its metadata and queue analysis."
                ListView {
                    id: recursiveResultsView
                    anchors.fill: parent
                    clip: true
                    model: window.recursiveCatalogRows
                    activeFocusOnTab: true
                    keyNavigationEnabled: true
                    Keys.onEscapePressed: function(event) { window.returnFromRecursiveResults(); event.accepted = true }
                    Keys.onReturnPressed: function(event) { if (currentIndex >= 0) currentItem.click(); else window.announceVisualizationRecovery("Choose a recursive Library result before activating."); event.accepted = true }
                    Keys.onEnterPressed: function(event) { if (currentIndex >= 0) currentItem.click(); else window.announceVisualizationRecovery("Choose a recursive Library result before activating."); event.accepted = true }
                    Keys.onSpacePressed: function(event) { if (currentIndex >= 0) currentItem.click(); else window.announceVisualizationRecovery("Choose a recursive Library result before activating."); event.accepted = true }
                    Accessible.name: "Recursive audio results"
                    Accessible.role: Accessible.List
                    delegate: ItemDelegate {
                        required property int index
                        required property string name
                        required property string path
                        required property bool folder
                        width: ListView.view.width
                        enabled: !folder
                        activeFocusOnTab: true
                        Accessible.name: name + (folder ? ", folder" : ", audio file")
                        ToolTip.text: path
                        Accessible.role: Accessible.ListItem
                        Accessible.description: folder ? "Folder discovered recursively" : "Select this audio file for metadata and analysis"
                        text: name + (folder ? "  (folder)" : "")
                        onClicked: {
                            recursiveResultsView.currentIndex = index
                                navigation.currentIndex = 0
                            window.clearVisualizationForCaptureState("Selection cleared because the audio source changed; the overlay awaits fresh accepted evidence.")
                            window.selectedName = name
                            window.selectedAudioUrl = Qt.resolvedUrl(path)
                            if (window.metadataBridge) window.metadataBridge.inspect(window.selectedAudioUrl)
                            window.announceVisualizationRecovery("Selected recursive audio source " + name + "; prior analysis presentation is stale until this source is analyzed.")
                            analyzeSelectedAudio.forceActiveFocus()
                        }
                        onDoubleClicked: { if (!folder) { click(); playbackCard.playSelectedTrack.click() } }
                    }
                }
            }
            Frame {
                objectName: "selectedAudioPanel"
                Layout.fillWidth: true
                padding: 14
                background: Rectangle {
                    color: window.activeSurface
                    border.color: window.activeBorder
                    border.width: 1
                    radius: window.v2Tokens.radiusLg
                }
                Accessible.name: "Selected audio panel"
                Accessible.role: Accessible.Grouping
                Accessible.description: "Read-only details and recovery actions for the selected audio source."
                ToolTip.text: "Selected audio source details"
                ColumnLayout {
                    anchors.fill: parent
                    objectName: "selectedAudioDetails"
                    Accessible.name: "Selected audio details"
                    Accessible.role: Accessible.Grouping
                    Accessible.description: "Selected audio source, metadata, analysis, and recovery details."
                    ToolTip.text: "Selected audio details and recovery state"
                    Label {
                        objectName: "selectedAudioName"
                        text: window.selectedName || "No file selected"
                        font.bold: true
                        elide: Text.ElideMiddle
                        Layout.fillWidth: true
                        Accessible.name: "Selected audio file: " + text
                        Accessible.role: Accessible.StaticText
                        Accessible.description: window.metadataStatus.indexOf("Error:") === 0 ? text + ". Retry metadata to attempt decoding again." : text
                        ToolTip.text: "Currently selected audio file"
                    }
                    Label {
                        objectName: "selectedAudioSource"
                        text: window.selectedAudioUrl.toString() !== "" ? "Source: " + window.selectedAudioUrl : "Source unavailable"
                        elide: Text.ElideMiddle
                        Layout.fillWidth: true
                        Accessible.name: "Selected audio source: " + text
                        ToolTip.text: "Selected source path"
                        Accessible.role: Accessible.StaticText
                        Accessible.description: text + ". This path is read-only; Beatglass never writes tags or source audio here."
                    }
                    Label {
                        objectName: "selectedAudioDuration"
                        text: window.selectedAudioUrl.toString() === "" ? "Duration unavailable" : (window.metadataStatus.indexOf(" | ") >= 0 ? "Metadata: " + window.metadataStatus : "Duration: unknown until decoded metadata is available")
                        Accessible.name: "Selected audio duration: " + text
                        ToolTip.text: "Selected source duration"
                        Accessible.role: Accessible.StaticText
                        Accessible.description: window.metadataStatus.indexOf("Error:") === 0 ? text + ". Retry metadata to attempt decoding again." : text
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                    Button {
                        id: clearSelectedAudio
                        objectName: "clearSelectedAudio"
                        text: "Clear selection"
                        activeFocusOnTab: true
                        enabled: window.selectedName !== ""
                        Accessible.name: "Clear selected audio"
                        Accessible.role: Accessible.Button
                        Accessible.description: window.selectedName !== "" ? "Clear the selected audio source and return analysis details to the empty state: " + window.selectedName : "No audio source is selected."
                        ToolTip.text: window.selectedName !== "" ? "Clear " + window.selectedName : "No audio source selected"
                        onClicked: { window.clearSelectedAudio(); clearSelectedAudio.forceActiveFocus() }
                    }
                    Button {
                        id: analyzeSelectedAudio
                        objectName: "analyzeSelectedAudio"
                        text: "Analyze selected file"
                        activeFocusOnTab: true
                        enabled: window.selectedAudioUrl.toString() !== "" && window.analysisJobBridge !== null && window.analysisJobBridge.submitSelectedFile !== undefined && window.analysisJobBridge.status !== "Queued" && window.analysisJobBridge.status !== "Running"
                        Accessible.name: "Analyze selected audio file"
                        Accessible.role: Accessible.Button
                        Accessible.description: enabled ? "Fingerprint the selected local file and queue real offline analysis." : (window.analysisJobBridge && (window.analysisJobBridge.status === "Queued" || window.analysisJobBridge.status === "Running") ? "Analysis is already active for the selected source; wait for completion or cancel before submitting again." : "Select a local audio file before queueing analysis.")
                        ToolTip.text: "Fingerprint and queue analysis for the selected audio file"
                        onClicked: {
                            const accepted = window.analysisJobBridge.submitSelectedFile(window.urlToLocalPath(window.selectedAudioUrl))
                            if (accepted)
                                window.clearVisualizationForCaptureState("Fresh Library analysis queued; previous visualization evidence is stale until completion.")
                            window.announceVisualizationRecovery(accepted ? "Selected audio analysis queued." : "Selected audio analysis could not be queued; check the source and retry.")
                            analyzeSelectedAudio.forceActiveFocus()
                        }
                    }
                    Label {
                        id: metadataStatusLabel
                        objectName: "metadataStatus"
                        text: window.metadataStatus
                        activeFocusOnTab: true
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                        Accessible.name: "Audio metadata status: " + text
                        ToolTip.text: "Current metadata status"
                        Accessible.role: Accessible.StaticText
                        Accessible.description: window.metadataStatus.indexOf("Error:") === 0 ? text + ". Retry metadata is available for this selected source." : text
                    }
                    Button {
                        id: retryMetadata
                        objectName: "retryMetadata"
                        text: "Retry metadata"
                        visible: window.selectedAudioUrl.toString() !== "" && window.metadataStatus.indexOf("Error:") === 0
                        activeFocusOnTab: true
                        enabled: visible && !window.metadataRetryPending
                        Accessible.name: "Retry metadata"
                        Accessible.role: Accessible.Button
                        Accessible.description: "Retry reading metadata for the selected audio source after an error. Current status: " + window.metadataStatus
                        ToolTip.text: "Retry metadata for the selected source"
                        onClicked: {
                            window.metadataRetryPending = true
                            window.dialogs.metadataRetryCooldown.restart()
                            window.metadataBridge.inspect(window.selectedAudioUrl)
                            window.announceVisualizationRecovery("Metadata retry requested for " + window.selectedName + ".")
                            retryMetadata.forceActiveFocus()
                        }
                    }
                    Label {
                        id: metadataErrorGuidance
                        objectName: "metadataErrorGuidance"
                        activeFocusOnTab: true
                        text: "Metadata could not be read. Retry this file or clear the selection and choose another source."
                        visible: window.metadataStatus.indexOf("Error:") === 0
                        Accessible.name: "Metadata error recovery guidance: " + text
                        Accessible.role: Accessible.StaticText
                        Accessible.description: text + " Use Retry metadata to try the selected source again, or Clear selection to choose another source."
                        ToolTip.text: "Metadata error recovery guidance"
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                    Label {
                        objectName: "detailsAvailability"
                        ToolTip.text: "Current analysis and playback detail status"
                        text: window.selectedName && window.analysisPresentationBridge ? ("BPM " + window.analysisPresentationBridge.bpm + " · Key " + window.analysisPresentationBridge.key + " · Beats " + window.analysisPresentationBridge.beatCount + " · Observed frames " + window.analysisPresentationBridge.observedFrames) : "Select an audio file to inspect its read-only details."
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        Accessible.name: "Analysis and playback status: " + text
                        Accessible.role: Accessible.StaticText
                        Accessible.description: text + (window.libraryAnalysisResultReady ? " Analysis is source-linked and ready." : " Analysis is provisional until an accepted source-linked result is available.")
                    }
                    Label {
                        id: analysisUncertainty
                        objectName: "analysisUncertainty"
                        activeFocusOnTab: true
                        ToolTip.text: "Analysis uncertainty and evidence limitations"
                        text: window.selectedName
                              ? "Track key: Unknown · No validated track-level key. Window evidence is provisional and source-attributed."
                              : "Track key: Unknown until a source is selected."
                        Accessible.name: "Analysis uncertainty: " + text
                        Accessible.role: Accessible.StaticText
                        Accessible.description: text + " Treat this as provisional evidence until source-linked analysis is accepted."
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                    Label {
                        id: analysisFreshness
                        objectName: "analysisFreshness"
                        activeFocusOnTab: true
                        ToolTip.text: "Analysis freshness and source-link status"
                        text: window.selectedName && window.analysisJobBridge && window.analysisJobBridge.status === "Complete" ? "Analysis freshness: source-linked analysis complete." : "Analysis freshness: waiting for source-linked analysis evidence."
                        Accessible.name: "Analysis freshness: " + text
                        Accessible.role: Accessible.StaticText
                        Accessible.description: text + (window.selectedName && window.analysisJobBridge && window.analysisJobBridge.status === "Complete" ? " This result is ready for source-linked presentation." : " Wait for accepted source-linked analysis before treating details as current.")
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                    Label {
                        id: analysisProvenance
                        objectName: "analysisProvenance"
                        activeFocusOnTab: true
                        visible: window.analysisJobBridge !== null && window.analysisJobBridge.engineVersion !== ""
                        text: visible ? ("Analysis provenance: " + window.analysisJobBridge.engineVersion + " · " + window.analysisJobBridge.configurationId + " · " + window.analysisJobBridge.analysisMode) : ""
                        Accessible.name: "Analysis provenance: " + text
                        Accessible.role: Accessible.StaticText
                        Accessible.description: visible ? "Engine, configuration, and mode used for the selected analysis; this identifies the evidence provenance." : "Analysis provenance is unavailable until analysis is queued."
                        ToolTip.text: "Engine, configuration, and mode for the selected analysis"
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                    }
                    Label {
                        objectName: "sourceWorkflowStatus"
                        ToolTip.text: "Selected source playback and metadata workflow status"
                        text: window.selectedAudioUrl.toString() === ""
                              ? "Select an audio source to inspect and play it."
                              : "Source workflow · playback: " + (window.playbackBridge ? window.playbackBridge.state : "unavailable") + " · analysis: " + (window.analysisJobBridge === null ? "unavailable" : ((window.analysisJobBridge.status === "Queued" || window.analysisJobBridge.status === "Running") ? "in progress" : (window.analysisJobBridge.status === "Complete" ? "ready" : "retry available"))) + " · " + window.metadataStatus
                        Accessible.name: "Selected source workflow status"
                        Accessible.role: Accessible.StaticText
                        Accessible.description: text
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: !window.selectedName ? "Queued · select an audio source to begin analysis." : (window.analysisJobBridge ? (window.analysisJobBridge.status + " · " + (window.analysisJobBridge.progressKnown ? Math.round(window.analysisJobBridge.progressFraction * 100) + "% · " : "") + "observed " + window.analysisJobBridge.frames + (window.analysisJobBridge.progressKnown ? " of " + window.analysisJobBridge.totalFrames : "") + " frames.") : "Analysis progress unavailable")
                            id: analysisProgress
                            objectName: "analysisProgress"
                            activeFocusOnTab: true
                            Accessible.name: "Analysis progress: " + text
                            ToolTip.text: "Current analysis progress and observed frame count"
                            Accessible.role: Accessible.StaticText
                            Accessible.description: text
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            id: analysisSourcePath
                            objectName: "analysisSourcePath"
                            activeFocusOnTab: true
                            visible: window.analysisJobBridge !== null && window.analysisJobBridge.sourcePath !== ""
                            text: visible ? ("Analysis source: " + window.analysisJobBridge.sourcePath) : ""
                            Accessible.name: "Analysis source"
                            Accessible.description: visible ? text : "No analysis source is selected."
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            elide: Text.ElideMiddle
                        }
                        Label {
                            id: analysisFailureReason
                            objectName: "analysisFailureReason"
                            activeFocusOnTab: true
                            visible: window.analysisJobBridge !== null && window.analysisJobBridge.failureReason !== ""
                            text: visible ? ("Analysis issue: " + window.analysisJobBridge.failureReason) : ""
                            Accessible.name: "Analysis failure reason"
                            Accessible.description: visible ? text + ". Use Retry analysis or discard recovery when the status permits." : "No analysis failure has been reported."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            id: analysisRecoveryStatus
                            objectName: "analysisRecoveryStatus"
                            activeFocusOnTab: true
                            visible: window.analysisJobBridge !== null && window.analysisJobBridge.recoveryStatus !== ""
                            text: visible ? ("Recovery status: " + window.analysisJobBridge.recoveryStatus) : ""
                            Accessible.name: "Analysis recovery status"
                            Accessible.description: visible ? text + ". Review admission and queue status before choosing Retry or discard recovery." : "No recovery reset has been performed."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Button {
                            id: reopenStorage
                            objectName: "reopenStorage"
                            visible: typeof storageRecovery !== "undefined" && storageRecovery.open !== undefined
                            enabled: visible && (storageRecovery.status === "Storage closed" || storageRecovery.status.indexOf("Storage error:") === 0)
                            text: "Reopen storage"
                            Accessible.name: "Reopen analysis storage"
                            Accessible.description: "Retry opening the configured storage database and refresh persisted recovery runs."
                            ToolTip.text: Accessible.description
                            onClicked: {
                                storageRecovery.open()
                                window.announceVisualizationRecovery("Storage reopen requested; persisted recovery will refresh when the database is available.")
                                forceActiveFocus()
                            }
                        }
                        Label {
                            objectName: "persistedRecoveryResetStatus"
                            visible: typeof storageRecovery !== "undefined" && storageRecovery.resetStatus !== undefined && storageRecovery.resetStatus !== ""
                            text: visible ? ("Persisted recovery status: " + storageRecovery.resetStatus) : ""
                            Accessible.name: "Persisted recovery reset status"
                            Accessible.description: visible ? text : "No persisted recovery reset has been performed."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            id: analysisBatchStatus
                            objectName: "analysisBatchStatus"
                            activeFocusOnTab: true
                            visible: window.analysisJobBridge !== null && window.analysisJobBridge.batchAcceptedCount !== undefined
                            text: visible ? ("Batch queue · accepted " + window.analysisJobBridge.batchAcceptedCount
                                  + " · rejected " + window.analysisJobBridge.batchRejectedCount
                                  + " · published " + window.analysisJobBridge.batchResultsPublished
                                  + " · failed " + window.analysisJobBridge.batchFailedCount
                                  + " · cancelled " + window.analysisJobBridge.batchCancelledCount
                                  + " · complete " + window.analysisJobBridge.batchCompletedCount
                                  + " · queued " + window.analysisJobBridge.batchQueuedCount
                                  + (window.analysisJobBridge.batchCapacity !== undefined ? (" · capacity " + window.analysisJobBridge.batchCapacity) : "")
                                  + (typeof storageRecovery !== "undefined" && storageRecovery.analysisError !== "" ? (" · recovery: " + storageRecovery.analysisError) : "")) : ""
                            Accessible.name: "Batch analysis queue status: " + text
                            ToolTip.text: "Accepted, rejected, and capacity limits for the analysis queue"
                            Accessible.role: Accessible.StaticText
                            Accessible.description: visible ? "Live batch lifecycle and result counts: " + text + ". Rejected work indicates admission limits; terminal failures use Retry or discard recovery." : "Batch queue status is unavailable until the analysis bridge reports it."
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            id: analysisQueueProgress
                            objectName: "analysisQueueProgress"
                            activeFocusOnTab: true
                            visible: window.analysisJobBridge !== null
                            text: visible ? ("Queue state: " + window.analysisJobBridge.status + " · frames " + window.analysisJobBridge.frames
                                  + (window.analysisJobBridge.canRetry ? " · retry available" : "")
                                  + (typeof storageRecovery !== "undefined" && storageRecovery.analysisError !== "" ? (" · recovery: " + storageRecovery.analysisError) : "")) : ""
                            Accessible.name: "Analysis queue progress"
                            Accessible.description: visible ? "Live worker progress and retry state: " + text + ". Use Cancel, Retry, or discard recovery according to the reported state." : "Analysis queue progress is unavailable."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        ProgressBar {
                            id: analysisBatchProgressBar
                            objectName: "analysisBatchProgressBar"
                            activeFocusOnTab: true
                            visible: window.analysisJobBridge !== null && window.analysisJobBridge.batchAcceptedCount > 0
                            Layout.fillWidth: true
                            from: 0
                            to: 1
                            value: visible && window.analysisJobBridge.batchProgressKnown
                                   ? Math.min(1, Math.max(0, window.analysisJobBridge.batchProgressFraction))
                                   : visible && window.analysisJobBridge.batchAcceptedCount > 0
                                     ? Math.min(1, (window.analysisJobBridge.batchCompletedCount + window.analysisJobBridge.batchFailedCount + window.analysisJobBridge.batchCancelledCount) / window.analysisJobBridge.batchAcceptedCount)
                                   : 0
                            indeterminate: visible && !window.analysisJobBridge.batchProgressKnown && (window.analysisJobBridge.status === "Queued" || window.analysisJobBridge.status === "Running") && value === 0
                            Accessible.name: "Analysis batch completion"
                            Accessible.role: Accessible.ProgressBar
                            Accessible.description: visible ? (window.analysisJobBridge.batchProgressKnown ? "Determinate source-frame progress for the accepted analysis batch." : "Completed, failed, or cancelled items out of the accepted analysis batch; source-frame total is not available yet.") + " Cancel is available while running; retry or discard recovery is available after terminal failure." : "Batch progress is unavailable."
                            ToolTip.text: visible ? "Batch completion: " + Math.round(value * 100) + "%" : "Batch progress unavailable"
                        }
                        Label {
                            id: analysisBatchLastResult
                            objectName: "analysisBatchLastResult"
                            activeFocusOnTab: true
                            visible: window.analysisJobBridge !== null && window.analysisJobBridge.batchLastResult !== ""
                            text: visible ? ("Latest batch result: " + window.analysisJobBridge.batchLastResult) : ""
                            Accessible.name: "Latest batch analysis result"
                            Accessible.description: visible ? text + ". This result is source-linked; review batch status for retry or discard recovery." : "No batch analysis result is available."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            elide: Text.ElideRight
                        }
                        Label {
                            id: analysisBatchPublicationSummary
                            objectName: "analysisBatchPublicationSummary"
                            activeFocusOnTab: true
                            visible: window.analysisJobBridge !== null && window.analysisJobBridge.batchAcceptedCount > 0
                            text: visible ? ("Verified batch publication: " + window.analysisJobBridge.batchResultsPublished + " result(s) published · " + window.analysisJobBridge.batchQueuedCount + " queued · " + window.analysisJobBridge.batchFailedCount + " failed · " + window.analysisJobBridge.batchCancelledCount + " cancelled") : ""
                            Accessible.name: "Analysis batch publication summary: " + text
                            Accessible.role: Accessible.StaticText
                            Accessible.description: visible ? "Counts distinguish results published after verification from work still queued or terminal without publication. Retry or discard recovery applies only to terminal failures." : "No analysis batch is active; no accepted items are available for publication."
                            ToolTip.text: "Verified publication and terminal batch counts"
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            id: analysisBatchLastSource
                            objectName: "analysisBatchLastSource"
                            activeFocusOnTab: true
                            visible: window.analysisJobBridge !== null && window.analysisJobBridge.batchLastSource !== ""
                            text: visible ? "Latest published source: " + window.analysisJobBridge.batchLastSource : ""
                            Accessible.name: "Latest published analysis source: " + text
                            Accessible.role: Accessible.StaticText
                            Accessible.description: visible ? "Source path associated with the most recently verified published batch result. The source remains read-only and tags are never written." : "No verified batch source has been published."
                            ToolTip.text: "Source path for the latest verified batch result"
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            elide: Text.ElideMiddle
                        }
                        Button {
                            id: selectLatestPublishedSource
                            objectName: "selectLatestPublishedSource"
                            activeFocusOnTab: true
                            visible: window.analysisJobBridge !== null && window.analysisJobBridge.batchLastSource !== ""
                            text: "Select latest published source"
                            enabled: visible
                            Accessible.name: "Select latest published analysis source"
                            Accessible.role: Accessible.Button
                            Accessible.description: "Select the source associated with the latest verified batch result and refresh its metadata details."
                            ToolTip.text: "Select the source associated with the latest verified batch result"
                            onClicked: {
                                window.selectedAudioUrl = Qt.resolvedUrl(window.analysisJobBridge.batchLastSource)
                                window.selectedName = window.selectedAudioUrl.fileName
                                if (window.metadataBridge) window.metadataBridge.inspect(window.selectedAudioUrl)
                                window.latestPublishedSourceSelectionStatus = "Selected latest published source: " + window.selectedName
                                window.announceVisualizationRecovery("Latest published analysis source selected.")
                                selectLatestPublishedSource.forceActiveFocus()
                            }
                        }
                        Label {
                            objectName: "latestPublishedSourceSelectionStatus"
                            visible: window.latestPublishedSourceSelectionStatus !== ""
                            text: visible ? window.latestPublishedSourceSelectionStatus : ""
                            Accessible.name: "Latest published source selection status"
                            Accessible.role: Accessible.StaticText
                            Accessible.description: visible ? text + ". Metadata refresh was requested for the selected source." : "No latest published source selection has been made."
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            objectName: "persistedRecoveryStatus"
                            visible: typeof storageRecovery !== "undefined"
                            text: visible ? (storageRecovery.status + (storageRecovery.retryableRunIds.length > 0 ? (" · retryable runs " + storageRecovery.retryableRunIds.length) : "")) : ""
                            + (visible && storageRecovery.status.indexOf("retryable recovery runs discarded") >= 0 ? " · " + storageRecovery.status : "")
                            Accessible.name: "Persisted analysis recovery status: " + text
                            ToolTip.text: "Saved analysis recovery status and retryable runs"
                            Accessible.role: Accessible.StaticText
                            Accessible.description: visible ? text : "Persisted recovery status is unavailable."
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            id: analysisRecoveryNextAction
                            objectName: "analysisRecoveryNextAction"
                            activeFocusOnTab: true
                            visible: window.analysisJobBridge !== null && (window.analysisJobBridge.status === "Cancelled" || window.analysisJobBridge.status === "Failed")
                            text: visible ? (window.analysisJobBridge.status + " analysis retained for recovery. Use Retry batch to resume accepted work or Discard batch to clear the terminal state.") : ""
                            Accessible.name: "Analysis recovery next action: " + text
                            Accessible.role: Accessible.StaticText
                            Accessible.description: visible ? "The terminal analysis state remains actionable; " + window.analysisJobBridge.batchAcceptedCount + " accepted item(s) can be retried, or discard can clear recovery metadata without changing source audio." : "No terminal analysis recovery action is pending."
                            ToolTip.text: "Retry or discard the retained analysis recovery state"
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            objectName: "persistedRecoveryRejectionReason"
                            visible: typeof storageRecovery !== "undefined" && storageRecovery.status.indexOf("Retry rejected:") >= 0
                            text: visible ? ("Persisted retry decision: " + storageRecovery.status) : ""
                            Accessible.name: "Persisted retry rejection reason"
                            Accessible.description: visible ? text : "No persisted retry rejection has been reported."
                            Accessible.role: Accessible.StaticText
                            ToolTip.text: "Why persisted analysis was kept retryable instead of being started"
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            id: analysisAdmissionStatus
                            objectName: "analysisAdmissionStatus"
                            activeFocusOnTab: true
                            visible: typeof storageRecovery !== "undefined" && storageRecovery.analysisStatus !== undefined
                            text: visible ? ("Analysis admission: " + storageRecovery.analysisStatus) : ""
                            Accessible.name: "Analysis admission status"
                            Accessible.description: visible ? text + ". Queued or running work can be cancelled; terminal failures can be retried or discarded." : "Analysis admission status is unavailable."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            objectName: "analysisQueueError"
                            visible: typeof storageRecovery !== "undefined" && storageRecovery.analysisError !== ""
                            text: visible ? storageRecovery.analysisError : ""
                            Accessible.name: "Analysis queue error"
                            Accessible.description: visible ? text : "No analysis queue error is present."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            objectName: "persistedAnalysisProgress"
                            visible: typeof storageRecovery !== "undefined" && storageRecovery.analysisFrames !== undefined
                            text: visible ? ("Persisted analysis progress: " + storageRecovery.analysisFrames + " frames") : ""
                            Accessible.name: "Persisted analysis progress"
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            objectName: "analysisCacheStatus"
                            visible: typeof storageRecovery !== "undefined" && storageRecovery.cachedResult !== undefined
                            text: visible ? (storageRecovery.cacheHit ? "Cached analysis ready" : "No cached analysis for the requested identity") : ""
                            Accessible.name: "Analysis cache status"
                            Accessible.description: visible ? text : "Analysis cache status is unavailable."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            objectName: "analysisCacheResult"
                            visible: typeof storageRecovery !== "undefined" && storageRecovery.cacheHit
                            text: visible ? ("Cached result: " + storageRecovery.cachedResult) : ""
                            Accessible.name: "Cached analysis result"
                            Accessible.description: visible ? text : "No completed cached analysis result is selected."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            elide: Text.ElideRight
                        }
                        Label {
                            objectName: "analysisWorkerResult"
                            visible: window.analysisResultMatchesSelection && window.analysisJobBridge.result !== ""
                            text: visible ? ("Worker result: " + window.analysisJobBridge.result) : ""
                            Accessible.name: "Worker analysis result"
                            Accessible.description: visible ? text : "No worker analysis result is available."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            elide: Text.ElideRight
                        }
                        Label {
                            objectName: "analysisQueueOutcome"
                            visible: window.analysisJobBridge !== null && window.analysisJobBridge.status !== undefined
                            text: visible ? ("Analysis queue: " + window.analysisJobBridge.status
                                  + (window.analysisJobBridge.canRetry ? " · retry available" : "")) : ""
                            Accessible.name: "Analysis queue outcome"
                            Accessible.description: visible ? text : "Analysis queue outcome is unavailable."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            objectName: "analysisRecoveryGuidance"
                            visible: typeof storageRecovery !== "undefined"
                            text: visible && storageRecovery.status.indexOf("error") >= 0 ? "Analysis recovery unavailable: check storage configuration." : visible && storageRecovery.recoveryAvailable ? "Analysis recovery available: retryable persisted work is waiting." : "Analysis recovery is clear."
                            Accessible.name: "Analysis recovery guidance"
                            Accessible.description: text
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            objectName: "storageTransitionStatus"
                            visible: typeof storageRecovery !== "undefined" && (storageRecovery.status === "Opening storage" || storageRecovery.status === "Storage closed" || storageRecovery.status.indexOf("Storage error:") === 0)
                            text: visible ? ("Storage transition: " + storageRecovery.status + ". Persisted recovery controls were refreshed for this database state.") : ""
                            Accessible.name: "Storage transition status"
                            Accessible.description: visible ? text : "No storage transition is active."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            objectName: "analysisRetryOutcome"
                            visible: typeof storageRecovery !== "undefined" && storageRecovery.recoveryAvailable
                            text: visible ? ("Persisted retry outcome: " + storageRecovery.retryableRunIds.length + " retryable run(s)") : ""
                            Accessible.name: "Persisted retry outcome"
                            Accessible.description: visible ? text : "No persisted retryable analysis runs are available."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            objectName: "analysisStaleState"
                            visible: typeof storageRecovery !== "undefined" && storageRecovery.analysisStatus !== undefined && (!window.analysisResultMatchesSelection || storageRecovery.analysisStatus === "Analysis cancelled" || storageRecovery.analysisStatus === "Analysis failed")
                            text: visible && !window.analysisResultMatchesSelection ? "Prior analysis result hidden because the selected source changed; analyze this source to publish fresh evidence." : visible && (storageRecovery.analysisStatus === "Analysis cancelled" || storageRecovery.analysisStatus === "Analysis failed") ? "Prior analysis result cleared; retry requires fresh source evidence." : ""
                            Accessible.name: "Analysis stale-result status"
                            Accessible.description: visible ? text : "No stale analysis result is present."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            objectName: "analysisRecoveryTransition"
                            visible: typeof storageRecovery !== "undefined" && storageRecovery.analysisStatus !== undefined
                            text: visible && (storageRecovery.analysisStatus === "Analysis queued" || storageRecovery.analysisStatus === "Analysis running") ? "Recovery transition active; previous source labels are not current." : ""
                            Accessible.name: "Analysis recovery transition"
                            Accessible.description: visible ? text : "No source or endpoint recovery transition is active."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            objectName: "analysisCompletionResult"
                            visible: window.analysisResultMatchesSelection && typeof storageRecovery !== "undefined" && storageRecovery.analysisResult !== ""
                            text: visible ? ("Completed analysis result: " + storageRecovery.analysisResult) : ""
                            Accessible.name: "Completed analysis result"
                            Accessible.description: visible ? text : "No completed analysis result is available."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            elide: Text.ElideRight
                        }
                        RowLayout {
                            objectName: "analysisLifecycleControls"
                            visible: typeof storageRecovery !== "undefined" && storageRecovery.analysisStatus !== undefined
                            Label { text: visible ? storageRecovery.analysisStatus : ""; Accessible.name: "Analysis lifecycle status"; Layout.fillWidth: true }
                        }
                        RowLayout {
                            objectName: "analysisCacheLookupControls"
                            visible: typeof storageRecovery !== "undefined" && storageRecovery.findCached !== undefined
                            Layout.fillWidth: true
                            spacing: 6
                            TextField { id: cacheContent; objectName: "analysisCacheContent"; placeholderText: "content identity"; onTextChanged: window.analysisCacheIdentityDirty = true; Accessible.name: "Analysis cache content identity"; Accessible.description: "Content identity used to look up or invalidate a completed analysis cache entry."; Layout.fillWidth: true }
                            TextField { id: cacheEngine; objectName: "analysisCacheEngine"; placeholderText: "engine"; onTextChanged: window.analysisCacheIdentityDirty = true; Accessible.name: "Analysis cache engine"; Accessible.description: "Analysis engine identity used for the cache lookup."; Layout.fillWidth: true }
                            TextField { id: cacheConfig; objectName: "analysisCacheConfig"; placeholderText: "configuration"; onTextChanged: window.analysisCacheIdentityDirty = true; Accessible.name: "Analysis cache configuration"; Accessible.description: "Analysis configuration identity used for the cache lookup."; Layout.fillWidth: true }
                            ComboBox { id: cacheMode; readonly property string text: currentText; objectName: "analysisCacheMode"; model: ["offline", "live"]; currentIndex: 0; Accessible.name: "Analysis cache mode"; Accessible.description: "Choose whether the cache identity applies to offline or live analysis."; Layout.preferredWidth: 120 }
                            Button {
                                id: lookupAnalysisCache
                                objectName: "lookupAnalysisCache"
                                text: "Check cache"
                                enabled: window.analysisCacheIdentityReady && typeof storageRecovery !== "undefined" && storageRecovery.storageOpen === true
                                Accessible.name: "Check analysis cache"
                                Accessible.description: "Look up a completed result without starting decoder or analysis work."
                                onClicked: {
                                    storageRecovery.findCached(cacheContent.text, cacheEngine.text, cacheConfig.text, cacheMode.text)
                                    window.analysisCacheIdentityDirty = false
                                    window.announceVisualizationRecovery("Cache lookup requested for the selected analysis identity.")
                                    lookupAnalysisCache.forceActiveFocus()
                                }
                            }
                            Button {
                                id: invalidateAnalysisCache
                                objectName: "invalidateAnalysisCache"
                                text: "Forget cached result"
                                enabled: window.analysisCacheIdentityReady && !window.analysisCacheIdentityDirty && typeof storageRecovery !== "undefined" && storageRecovery.storageOpen === true && storageRecovery.cacheHit === true
                                Accessible.name: "Forget cached analysis"
                                Accessible.description: enabled ? "Remove this completed cache identity so the next analysis runs again. Source files are not changed." : "Run Check cache and confirm a completed cache hit before forgetting an identity."
                                onClicked: {
                                    invalidateCacheDialog.open()
                                    window.announceVisualizationRecovery("Confirm forgetting the cached result; source audio remains unchanged.")
                                }
                            }
                            Button {
                                id: reanalyzeInvalidatedCache
                                objectName: "reanalyzeInvalidatedCache"
                                text: "Run reanalysis"
                                visible: window.storageRecoveryBridge && window.storageRecoveryBridge.analysisStatus === "Analysis idle · reanalysis required"
                                enabled: visible && window.analysisCacheIdentityReady && typeof storageRecovery !== "undefined" && storageRecovery.storageOpen === true && window.urlToLocalPath(window.selectedAudioUrl) !== ""
                                Accessible.name: "Run fresh analysis"
                                Accessible.description: "Invalidate this identity and admit fresh analysis work to the queue."
                                onClicked: {
                                    reanalyzeCacheDialog.open()
                                    window.announceVisualizationRecovery("Confirm fresh analysis for the selected cache identity; source audio remains unchanged.")
                                }
                            }
                        }
                        Dialog {
                            id: reanalyzeCacheDialog
                            objectName: "reanalyzeCacheDialog"
                            title: "Run fresh analysis?"
                            modal: true
                            width: Math.min(window.width - 48, 460)
                            standardButtons: Dialog.Cancel | Dialog.Ok
                            contentItem: Label {
                                text: "This invalidates the selected cached identity and queues fresh analysis. The source audio file is not changed."
                                wrapMode: Text.WordWrap
                                Accessible.name: "Run fresh analysis confirmation"
                                Accessible.description: "Confirm invalidating this cache identity and queueing fresh analysis. Source audio is not changed."
                                Accessible.role: Accessible.StaticText
                            }
                            onOpened: {
                                window.announceVisualizationRecovery("Confirm fresh analysis; source audio remains unchanged.")
                                standardButton(Dialog.Cancel).forceActiveFocus()
                            }
                            onAccepted: {
                                storageRecovery.reanalyze("reanalyze-" + cacheContent.text, window.urlToLocalPath(window.selectedAudioUrl), cacheContent.text, cacheEngine.text, cacheConfig.text, cacheMode.text)
                                window.announceVisualizationRecovery("Fresh analysis queued; source audio was not changed.")
                                reanalyzeCacheDialog.close()
                                reanalyzeInvalidatedCache.forceActiveFocus()
                            }
                            onRejected: reanalyzeInvalidatedCache.forceActiveFocus()
                        }
                        Dialog {
                            id: invalidateCacheDialog
                            objectName: "invalidateCacheDialog"
                            title: "Forget cached analysis?"
                            modal: true
                            width: Math.min(window.width - 48, 460)
                            standardButtons: Dialog.Cancel | Dialog.Ok
                            contentItem: Label {
                                text: "This removes only the completed cached result for the entered identity. The source audio file is not changed."
                                wrapMode: Text.WordWrap
                                Accessible.name: "Forget cached analysis confirmation"
                                Accessible.description: "Confirm removal of the selected completed cache identity. Source audio is not modified."
                                Accessible.role: Accessible.StaticText
                            }
                            onOpened: {
                                window.announceVisualizationRecovery("Confirm forgetting the cached result; source audio remains unchanged.")
                                standardButton(Dialog.Cancel).forceActiveFocus()
                            }
                            onAccepted: {
                                storageRecovery.invalidateCached(cacheContent.text, cacheEngine.text, cacheConfig.text, cacheMode.text)
                                window.announceVisualizationRecovery("Cached analysis identity forgotten; source audio was not changed.")
                                invalidateCacheDialog.close()
                                invalidateAnalysisCache.forceActiveFocus()
                            }
                            onRejected: invalidateAnalysisCache.forceActiveFocus()
                        }
                        ComboBox {
                            objectName: "persistedRecoveryRuns"
                            id: persistedRecoveryRuns
                            activeFocusOnTab: true
                            visible: typeof storageRecovery !== "undefined"
                            model: visible ? storageRecovery.retryableRunIds : []
                            enabled: visible && count > 0 && !window.storageReopenPending
                            Accessible.name: "Persisted retryable analysis runs (" + count + ")"
                            Accessible.role: Accessible.ComboBox
                            Accessible.description: typeof storageRecovery !== "undefined" && storageRecovery.selectedRunId !== ""
                                ? "Selected persisted recovery run " + storageRecovery.selectedRunId + ". " + (storageRecovery.resetStatus !== undefined && storageRecovery.resetStatus !== "" ? "Recovery status: " + storageRecovery.resetStatus + ". " : "") + "Retry and discard controls are available when the run is retryable. Press Tab to reach them."
                                : (count > 0 ? "Choose one of " + count + " saved analysis runs to recover. Press Tab to reach retry and discard actions after selection." : "No saved analysis runs available.")
                            ToolTip.text: count > 0
                                ? "Choose a saved analysis run to recover" + (typeof storageRecovery !== "undefined" && storageRecovery.selectedRunId !== "" ? ". Selected: " + storageRecovery.selectedRunId : "")
                                : "No saved analysis runs available"
                            onActivated: {
                                storageRecovery.selectRun(currentText)
                                window.persistedRecoverySelectionActivated = true
                                window.announceVisualizationRecovery("Selected persisted recovery run " + currentText + ". Press Tab to reach retry and discard controls when the run is retryable.")
                                persistedRecoveryRuns.forceActiveFocus()
                            }
                        }
                        Label {
                            objectName: "persistedRecoverySelectionStatus"
                            visible: typeof storageRecovery !== "undefined"
                            text: visible && storageRecovery.selectedRunId !== "" ? ("Recovery selection: " + storageRecovery.selectedRunId + (storageRecovery.analysisRetryable ? " · retry available" : " · waiting for terminal recovery state")) : "No persisted recovery run selected"
                            Accessible.name: "Persisted recovery selection status"
                            Accessible.role: Accessible.StaticText
                            Accessible.description: visible && storageRecovery.selectedRunId !== "" ? text + ". Retry and discard actions follow this status; source audio is never modified." : "Select a saved run to expose its recovery actions."
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            objectName: "persistedRecoveryRunDetails"
                            visible: typeof storageRecovery !== "undefined" && storageRecovery.retryableRunDetails !== undefined && storageRecovery.retryableRunDetails.length > 0
                            text: visible ? storageRecovery.retryableRunDetails.join("\n") : ""
                            Accessible.name: "Persisted retryable analysis identities"
                            Accessible.description: visible && typeof storageRecovery !== "undefined" && storageRecovery.selectedRunId !== ""
                                ? "Diagnostic details for selected persisted recovery run " + storageRecovery.selectedRunId + ". Includes content identity, source path, and decoder snapshot."
                                : "Run ID, content identity, source path, and decoder snapshot for each saved retryable analysis."
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            elide: Text.ElideRight
                        }
                        Label {
                            objectName: "persistedRecoveryActionStatus"
                            visible: typeof storageRecovery !== "undefined"
                            text: visible && storageRecovery.selectedRunId !== ""
                                ? ("Recovery actions: " + (storageRecovery.analysisRetryable ? "retry available" : "retry unavailable")
                                   + (storageRecovery.status === "Storage closed" || storageRecovery.status.indexOf("Storage error:") === 0 ? " · reopen storage" : "")
                                   + (storageRecovery.analysisStatus === "Analysis queued" || storageRecovery.analysisStatus === "Analysis running" ? " · active work" : ""))
                                : "Select a saved run to expose recovery actions"
                            Accessible.name: "Persisted recovery action status"
                            Accessible.role: Accessible.StaticText
                            Accessible.description: visible ? text + ". Retry and discard never modify source audio." : "No persisted recovery action is selected."
                            ToolTip.text: "Current persisted recovery action availability"
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Button {
                            objectName: "discardPersistedRecovery"
                            id: discardPersistedRecoveryButton
                            activeFocusOnTab: true
                            visible: typeof storageRecovery !== "undefined"
                            enabled: visible && !window.storageReopenPending && storageRecovery.selectedRunId !== "" && storageRecovery.status !== "Storage closed" && storageRecovery.status.indexOf("Storage error:") !== 0 && storageRecovery.analysisStatus !== "Analysis complete" && storageRecovery.analysisStatus !== "Analysis queued" && storageRecovery.analysisStatus !== "Analysis running"
                            text: "Discard saved run"
                            Accessible.name: typeof storageRecovery !== "undefined" && storageRecovery.selectedRunId !== ""
                                ? "Discard saved retryable analysis run " + storageRecovery.selectedRunId
                                : "Discard saved retryable analysis run"
                            ToolTip.text: "Discard the selected saved analysis run"
                            Accessible.description: typeof storageRecovery !== "undefined" && (storageRecovery.analysisStatus === "Analysis queued" || storageRecovery.analysisStatus === "Analysis running") ? "The selected run is active; discard is unavailable until terminal resolution." : typeof storageRecovery !== "undefined" && storageRecovery.analysisStatus === "Analysis complete" ? "The selected analysis is complete; no persisted retry record can be discarded." : typeof storageRecovery !== "undefined" && storageRecovery.selectedRunId !== ""
                                ? "Open confirmation to remove retry record " + storageRecovery.selectedRunId + ". The source audio file is never changed."
                                : "Open confirmation to remove the selected retryable run record. The source audio file is never changed."
                            onClicked: {
                                discardRecoveryDialog.open()
                                window.announceVisualizationRecovery("Confirm discarding the selected saved recovery run; source audio remains unchanged.")
                            }
                        }
                        Button {
                            id: retryPersistedRecovery
                            objectName: "retryPersistedRecovery"
                            activeFocusOnTab: true
                            visible: typeof storageRecovery !== "undefined"
                            enabled: visible && !window.storageReopenPending && storageRecovery.selectedRunId !== "" && storageRecovery.status !== "Storage closed" && storageRecovery.status.indexOf("Storage error:") !== 0 && storageRecovery.analysisRetryable && storageRecovery.analysisStatus !== "Analysis queued" && storageRecovery.analysisStatus !== "Analysis running"
                            text: "Retry selected run"
                            onClicked: {
                                const runId = storageRecovery.selectedRunId
                                if (window.storageReopenPending || storageRecovery.status === "Storage closed" || storageRecovery.status.indexOf("Storage error:") === 0) {
                                    window.announceVisualizationRecovery("Storage became unavailable; retry of " + runId + " was canceled. Reopen storage to refresh recovery runs.")
                                    reopenStorage.forceActiveFocus()
                                } else {
                                    window.overlayPersistedDiagnosticDismissed = true
                                    storageRecovery.retrySelectedRun()
                                    window.clearVisualizationForCaptureState("Persisted recovery retry admitted; previous visualization evidence is stale until completion.")
                                    window.announceVisualizationRecovery("Persisted recovery retry admitted for " + runId + "; reset status cleared.")
                                    retryPersistedRecovery.forceActiveFocus()
                                }
                            }
                            Accessible.name: typeof storageRecovery !== "undefined" && storageRecovery.selectedRunId !== ""
                                ? "Retry selected persisted analysis run " + storageRecovery.selectedRunId
                                : "Retry selected persisted analysis run"
                            Accessible.description: typeof storageRecovery !== "undefined" && (storageRecovery.analysisStatus === "Analysis queued" || storageRecovery.analysisStatus === "Analysis running") ? "The selected run is active; retry is unavailable until it reaches a terminal state." : typeof storageRecovery !== "undefined" && storageRecovery.selectedRunId !== ""
                                ? "Retry persisted run " + storageRecovery.selectedRunId + " when recovery state confirms retryable work. A persisted discard status clears when retry is admitted."
                                : "Retry the selected persisted run only when recovery state confirms retryable work. A persisted discard status clears when retry is admitted."
                        }
                        Button {
                            id: discardAllPersistedRecovery
                            objectName: "discardAllPersistedRecovery"
                            activeFocusOnTab: true
                            visible: typeof storageRecovery !== "undefined" && storageRecovery.discardRuns !== undefined
                            enabled: visible && !window.storageReopenPending && storageRecovery.recoveryAvailable
                            text: "Discard all saved runs"
                            Accessible.name: "Discard all saved retryable analysis runs"
                            Accessible.description: "Remove every persisted retry record currently shown. Source audio files are never changed."
                            onClicked: {
                                discardAllRecoveryDialog.open()
                                window.announceVisualizationRecovery("Confirm discarding all saved recovery runs; source audio remains unchanged.")
                            }
                        }
                        Dialog {
                            id: discardAllRecoveryDialog
                            objectName: "discardAllRecoveryDialog"
                            title: "Discard all saved analysis runs?"
                            modal: true
                            width: Math.min(window.width - 48, 460)
                            standardButtons: Dialog.Ok | Dialog.Cancel
                            contentItem: Label {
                                text: "This removes " + (typeof storageRecovery !== "undefined" ? storageRecovery.retryableRunIds.length : 0) + " saved retry record(s). Source audio files are not changed."
                                wrapMode: Text.WordWrap
                                Accessible.name: "Discard all saved recovery runs confirmation"
                                Accessible.description: "Confirm removing every persisted retry record currently shown. Source audio files are never changed. Cancel is safe."
                                Accessible.role: Accessible.StaticText
                            }
                            onAccepted: {
                                if (window.storageReopenPending || storageRecovery.status === "Storage closed" || storageRecovery.status.indexOf("Storage error:") === 0) {
                                    window.announceVisualizationRecovery("Storage became unavailable; bulk discard was canceled. Reopen storage to refresh recovery runs.")
                                    reopenStorage.forceActiveFocus()
                                } else {
                                    storageRecovery.discardRuns(storageRecovery.retryableRunIds)
                                    window.announceVisualizationRecovery("All saved recovery runs discarded.")
                                    discardAllPersistedRecovery.forceActiveFocus()
                                }
                            }
                            onRejected: discardAllPersistedRecovery.forceActiveFocus()
                        }
                        Label {
                            objectName: "selectedPersistedRecoveryResetStatus"
                            visible: typeof storageRecovery !== "undefined" && storageRecovery.resetStatus !== undefined && storageRecovery.resetStatus !== ""
                            text: visible ? ("Selected recovery: " + storageRecovery.resetStatus) : ""
                            Accessible.name: "Selected persisted recovery status"
                            Accessible.description: visible ? text : "No selected persisted recovery reset has been performed."
                            Accessible.role: Accessible.StaticText
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Dialog {
                            id: discardRecoveryDialog
                            objectName: "discardRecoveryDialog"
                            title: typeof storageRecovery !== "undefined" && storageRecovery.selectedRunId !== ""
                                ? "Discard saved analysis run " + storageRecovery.selectedRunId + "?"
                                : "Discard saved analysis run?"
                            modal: true
                            width: Math.min(window.width - 48, 460)
                            standardButtons: Dialog.Ok | Dialog.Cancel
                            contentItem: Label {
                                text: typeof storageRecovery !== "undefined" && storageRecovery.selectedRunId !== ""
                                    ? "This removes only retry record " + storageRecovery.selectedRunId + ". The source audio file is not changed."
                                    : "This removes only the retry record. The source audio file is not changed."
                                wrapMode: Text.WordWrap
                                Accessible.name: typeof storageRecovery !== "undefined" && storageRecovery.selectedRunId !== ""
                                    ? "Discard retryable run " + storageRecovery.selectedRunId + " confirmation"
                                    : "Discard retryable run confirmation"
                                Accessible.description: "The selected retry record will be removed; source audio remains unchanged."
                                Accessible.role: Accessible.StaticText
                            }
                            onOpened: {
                                window.announceVisualizationRecovery("Confirm discard for persisted recovery run " + storageRecovery.selectedRunId + ". Source audio will remain unchanged.")
                                standardButton(Dialog.Cancel).forceActiveFocus()
                            }
                            onAccepted: {
                                const runId = storageRecovery.selectedRunId
                                if (window.storageReopenPending || storageRecovery.status === "Storage closed" || storageRecovery.status.indexOf("Storage error:") === 0) {
                                    window.announceVisualizationRecovery("Storage became unavailable; discard of " + runId + " was canceled. Reopen storage to refresh recovery runs.")
                                    reopenStorage.forceActiveFocus()
                                } else {
                                    window.overlayPersistedDiagnosticDismissed = true
                                    storageRecovery.discardSelectedRun()
                                    window.clearVisualizationForCaptureState("Persisted recovery discard requested; previous visualization evidence is stale until a new accepted result.")
                                    window.announceVisualizationRecovery("Persisted recovery discard requested for " + runId + "; the status will report if active work prevents removal.")
                                    discardPersistedRecoveryButton.forceActiveFocus()
                                }
                            }
                            onRejected: {
                                const runId = storageRecovery.selectedRunId
                                window.announceVisualizationRecovery("Persisted recovery discard canceled for " + runId + "; selected run was kept.")
                                discardPersistedRecoveryButton.forceActiveFocus()
                            }
                        }
                        Label {
                            objectName: "visualizationLayoutState"
                            text: window.compactHeader ? "Compact visualization layout" : "Expanded visualization layout"
                            color: window.activeMuted
                            font.pixelSize: 12
                            Accessible.name: "Visualization layout: " + text
                            Accessible.role: Accessible.StaticText
                            Accessible.description: "Responsive visualization layout selected from the current control-window width."
                            ToolTip.text: text
                        }
                        Label {
                            objectName: "analysisBatchActionStatus"
                            visible: window.analysisJobBridge !== null && window.analysisJobBridge.batchAcceptedCount > 0
                            text: visible ? ("Batch actions: "
                                  + ((window.analysisJobBridge.status === "Queued" || window.analysisJobBridge.status === "Running") ? "cancel available" : "cancel unavailable")
                                  + ((window.analysisJobBridge.status === "Failed" || window.analysisJobBridge.status === "Cancelled") ? " · retry or discard available" : "")) : ""
                            Accessible.name: "Analysis batch action status: " + text
                            Accessible.role: Accessible.StaticText
                            Accessible.description: visible ? text + ". " + window.analysisJobBridge.batchAcceptedCount + " accepted item(s) are represented; actions retain source audio and return focus after completion." : "No analysis batch actions are available."
                            ToolTip.text: "Current analysis batch action availability"
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                        Button {
                            objectName: "retryAnalysisBatch"
                            id: retryAnalysisBatchButton
                            activeFocusOnTab: true
                            text: "Retry batch"
                            visible: window.analysisJobBridge !== null && window.analysisJobBridge.retryBatch !== undefined && window.analysisJobBridge.batchAcceptedCount > 0
                            enabled: visible && (window.analysisJobBridge.status === "Failed" || window.analysisJobBridge.status === "Cancelled")
                            Accessible.name: "Retry analysis batch"
                            Accessible.description: visible ? "Retry cancelled or failed analysis items retained in the current batch. Current state: " + window.analysisJobBridge.status + "; accepted items: " + window.analysisJobBridge.batchAcceptedCount + "." : "Retry batch is unavailable."
                            ToolTip.text: Accessible.description
                            onClicked: {
                                if (!window.analysisJobBridge || (window.analysisJobBridge.status !== "Failed" && window.analysisJobBridge.status !== "Cancelled")) {
                                    window.announceVisualizationRecovery("Analysis batch is no longer retryable; no batch retry was dispatched.")
                                    retryAnalysisBatchButton.forceActiveFocus()
                                } else { const accepted = window.analysisJobBridge.retryBatch(); if (accepted) window.clearVisualizationForCaptureState("Analysis batch retry queued; previous visualization evidence is stale until completion."); window.announceVisualizationRecovery(accepted ? "Analysis batch retry queued; focus will return after a fresh accepted result." : "Analysis batch retry was rejected; the retained operations are no longer retryable."); retryAnalysisBatchButton.forceActiveFocus() } analysisBatchStatus.forceActiveFocus()
                            }
                        }
                        Button {
                            objectName: "discardAnalysisBatch"
                            id: discardAnalysisBatchButton
                            activeFocusOnTab: true
                            text: "Discard batch"
                            visible: window.analysisJobBridge !== null && window.analysisJobBridge.discardBatch !== undefined && window.analysisJobBridge.batchAcceptedCount > 0
                            enabled: visible && (window.analysisJobBridge.status === "Failed" || window.analysisJobBridge.status === "Cancelled")
                            Accessible.name: "Discard analysis batch"
                            Accessible.description: visible ? "Clear the terminal batch recovery state without changing source audio. Current state: " + window.analysisJobBridge.status + "; accepted items: " + window.analysisJobBridge.batchAcceptedCount + ". Confirmation is required; focus returns here after the dialog." : "Discard batch is unavailable."
                            ToolTip.text: Accessible.description
                            onClicked: discardAnalysisBatchDialog.open()
                        }
                        Dialog {
                            id: discardAnalysisBatchDialog; objectName: "discardAnalysisBatchDialog"; modal: true; width: Math.min(window.width - 48, 460); title: "Discard analysis batch?"; standardButtons: Dialog.Ok | Dialog.Cancel
                            contentItem: Label { text: "This clears the retained batch recovery state. Source audio is not changed."; wrapMode: Text.WordWrap; Accessible.name: "Discard analysis batch confirmation"; Accessible.description: "Clear the retained batch recovery state without changing source audio. Cancel is focused first; Tab reaches the destructive OK action."; Accessible.role: Accessible.StaticText }
                            onOpened: { window.announceVisualizationRecovery("Confirm discard of the analysis batch; source audio will remain unchanged."); standardButton(Dialog.Cancel).forceActiveFocus() }
                            onAccepted: {
                                if (!window.analysisJobBridge || (window.analysisJobBridge.status !== "Failed" && window.analysisJobBridge.status !== "Cancelled")) { window.announceVisualizationRecovery("Analysis batch is no longer discardable; no batch recovery was discarded."); retryAnalysisBatchButton.forceActiveFocus() }
                                else { window.analysisJobBridge.discardBatch(); window.clearVisualizationForCaptureState("Analysis batch recovery discarded; previous visualization evidence is stale until a new accepted result."); window.announceVisualizationRecovery("Analysis batch recovery discarded; focus remains on the recovery controls."); discardAnalysisBatchButton.forceActiveFocus() } analysisBatchStatus.forceActiveFocus()
                            }
                            onRejected: discardAnalysisBatchButton.forceActiveFocus()
                        }
                        Button {
                            id: cancelAnalysisBatch
                            objectName: "cancelAnalysisBatch"
                            activeFocusOnTab: true
                            text: "Cancel batch"
                            visible: window.analysisJobBridge !== null && window.analysisJobBridge.cancelBatch !== undefined && window.analysisJobBridge.batchAcceptedCount > 0
                            enabled: visible && (window.analysisJobBridge.status === "Queued" || window.analysisJobBridge.status === "Running")
                            Accessible.name: "Cancel analysis batch"
                            Accessible.description: visible && (window.analysisJobBridge.status === "Queued" || window.analysisJobBridge.status === "Running") ? "Cancel all queued or running analysis items retained in the current batch. Current state: " + window.analysisJobBridge.status + "; accepted items: " + window.analysisJobBridge.batchAcceptedCount + "." : "Batch cancel is unavailable because the current batch is no longer active."
                            ToolTip.text: Accessible.description
                            onClicked: {
                                if (!window.analysisJobBridge || (window.analysisJobBridge.status !== "Queued" && window.analysisJobBridge.status !== "Running")) {
                                    window.announceVisualizationRecovery("Analysis batch is no longer active; no batch cancel was dispatched.")
                                    retryAnalysisBatchButton.forceActiveFocus()
                                } else { window.analysisJobBridge.cancelBatch(); window.clearVisualizationForCaptureState("Analysis batch cancelled; previous visualization evidence is stale until replacement analysis completes."); window.announceVisualizationRecovery("Analysis batch cancelled; waiting for a replacement accepted snapshot."); cancelAnalysisBatch.forceActiveFocus() } analysisBatchStatus.forceActiveFocus()
                            }
                        }
                        Button {
                            id: retryAnalysis
                            text: "Retry analysis"
                            objectName: "retryAnalysis"
                            activeFocusOnTab: true
                            visible: window.analysisJobBridge !== null
                            enabled: window.analysisJobBridge !== null && window.analysisJobBridge.canRetry === true
                            Accessible.name: "Retry analysis"
                            Accessible.description: "Retry the last source-attributed analysis operation after cancellation or failure."
                            onClicked: { window.retryVisualizationAnalysis(); retryAnalysis.forceActiveFocus() }
                            ToolTip.text: Accessible.description
                        }
                        QtObject {
                            id: retryAdmittedAnalysis
                            objectName: "retryAdmittedAnalysis"
                            readonly property bool visible: retryAnalysis.visible
                            readonly property bool enabled: retryAnalysis.enabled
                            function clicked() { retryAnalysis.clicked() }
                            function forceActiveFocus() { retryAnalysis.forceActiveFocus() }
                        }
                        Button {
                            id: discardAnalysisButton
                            objectName: "discardAnalysis"
                            activeFocusOnTab: true
                            text: "Discard recovery"
                            visible: window.analysisJobBridge !== null && window.analysisJobBridge.discard !== undefined
                            enabled: visible && window.analysisJobBridge.canRetry
                            Accessible.name: "Discard analysis recovery"
                            Accessible.description: "Clear the failed or cancelled analysis recovery state without changing source audio. Confirmation is required."
                            ToolTip.text: Accessible.description
                            onClicked: {
                                window.announceVisualizationRecovery("Confirm discard of analysis recovery; source audio will remain unchanged.")
                                discardAnalysisDialog.open()
                            }
                        }
                        Dialog {
                            id: discardAnalysisDialog
                            modal: true
                            width: Math.min(window.width - 48, 460)
                            title: "Discard analysis recovery?"
                            standardButtons: Dialog.Ok | Dialog.Cancel
                            contentItem: Label {
                                text: "This clears the retained analysis recovery state. Source audio is not changed."
                                wrapMode: Text.WordWrap
                                Accessible.name: "Discard analysis recovery confirmation"
                                Accessible.role: Accessible.StaticText
                            }
                            onOpened: standardButton(Dialog.Cancel).forceActiveFocus()
                            onRejected: discardAnalysisButton.forceActiveFocus()
                            onAccepted: {
                                if (!window.analysisJobBridge || !window.analysisJobBridge.canRetry) {
                                    window.announceVisualizationRecovery("Analysis recovery changed before discard; no recovery was discarded. Retry remains available when the worker reaches a terminal state.")
                                    retryAnalysis.forceActiveFocus()
                                } else { window.analysisJobBridge.discard(); window.clearVisualizationForCaptureState("Analysis recovery discarded; previous visualization evidence is stale until a new accepted result."); window.announceVisualizationRecovery("Analysis recovery discarded; focus remains on the recovery controls."); retryAnalysis.forceActiveFocus() }
                            }
                        }
                        Button {
                            id: cancelAnalysisButton
                            objectName: "cancelAdmittedAnalysis"
                            text: "Cancel analysis"
                            activeFocusOnTab: true
                            visible: window.analysisJobBridge !== null
                            enabled: visible && window.analysisJobBridge.canCancel
                            Accessible.name: "Cancel analysis"
                            Accessible.description: "Cancel the active source-attributed analysis operation."
                            ToolTip.text: Accessible.description
                            onClicked: {
                                if (!window.analysisJobBridge || !window.analysisJobBridge.canCancel) {
                                    window.announceVisualizationRecovery("Analysis is no longer active; cancel was not dispatched.")
                                    retryAnalysis.forceActiveFocus()
                                } else {
                                    window.analysisJobBridge.cancel()
                                    window.announceVisualizationRecovery("Analysis cancelled; waiting for a replacement accepted snapshot.")
                                    cancelAnalysis.forceActiveFocus()
                                }
                            }
                        }
                        QtObject {
                            id: cancelAnalysis
                            objectName: "cancelAnalysis"
                            readonly property bool visible: true
                            readonly property bool enabled: window.analysisJobBridge !== null && window.analysisJobBridge.canCancel === true
                            function clicked() { cancelAnalysisButton.clicked() }
                            function forceActiveFocus() { cancelAnalysisButton.forceActiveFocus() }
                        }
                        BusyIndicator {
                            objectName: "analysisWaitingIndicator"
                            running: window.selectedName !== "" && window.analysisJobBridge && (window.analysisJobBridge.status === "Queued" || window.analysisJobBridge.status === "Running")
                            visible: running
                            Accessible.name: "Analysis waiting indicator"
                            Accessible.description: "Analysis is waiting for the first observed frame; progress percentage is not available yet."
                            ToolTip.text: "Analysis is waiting for the first observed frame"
                        }
                    }
                }
            }
            Item { Layout.preferredHeight: 24 }
        }
    }
}
