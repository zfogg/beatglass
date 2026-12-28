import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qt.labs.folderlistmodel
import "." as BeatglassDesign
import "OverlayLogic.js" as OverlayLogic
import "LibraryLogic.js" as LibraryLogic

ApplicationWindow {
    id: window
    objectName: "mainWindow"

    property alias unlockOverlay: djPage.clickThroughToggle
    property alias overlayInteractionMode: djPage.clickThroughToggle
    property alias navigation: appHeader.navigation
    property alias appHeader: appHeader
    property alias djOverlay: djOverlay
    property alias libraryPage: libraryPage
    property alias djPage: djPage
    property alias settingsPage: settingsPage
    property alias dialogs: dialogs
    property alias files: files

    readonly property var v2Tokens: BeatglassDesign.V2Tokens
    readonly property var themeTokens: BeatglassDesign.ThemeTokens

    visible: false
    property bool startupComplete: false
    property bool overlayScreenRecoveryInFlight: false
    property string lastSelectedEndpointId: ""
    width: 1080
    height: 740
    minimumWidth: 640
    minimumHeight: 480
    title: "Beatglass"

    palette.window: window.activeBg
    palette.windowText: window.activeFg
    palette.base: window.activeSurface
    palette.alternateBase: window.activeSurfaceRaised
    palette.text: window.activeFg
    palette.button: window.activeSurfaceRaised
    palette.buttonText: window.activeFg
    palette.brightText: window.activeAccent
    palette.highlight: window.activeAccent
    palette.highlightedText: window.activeAccentText
    palette.placeholderText: window.activeMuted
    palette.mid: window.activeBorder
    palette.dark: window.activeBorder
    palette.light: window.activeSurfaceRaised
    palette.toolTipBase: window.activeSurfaceRaised
    palette.toolTipText: window.activeFg

    // v2 shell breakpoints. Resizing never changes the selected page/source.
    readonly property bool compactWindow: width < 760
    readonly property bool narrowWindow: width < 900
    readonly property bool librarySplitView: width >= 900
    readonly property int v2RailWidth: compactWindow ? 56 : 220
    readonly property string v2LayoutMode: compactWindow ? "compact" : (narrowWindow ? "narrow" : "wide")
    readonly property bool compactHeader: width < 760

    readonly property var themeNames: themeTokens.themeNames
    readonly property var themeBackgrounds: themeTokens.themeBackgrounds
    readonly property var themeSurfaces: themeTokens.themeSurfaces
    readonly property var themeSurfaceRaised: themeTokens.themeSurfaceRaised
    readonly property var themeBorders: themeTokens.themeBorders
    readonly property var themeForegrounds: themeTokens.themeForegrounds
    readonly property var themeMutedForegrounds: themeTokens.themeMutedForegrounds
    readonly property var themeAccentColors: themeTokens.themeAccentColors
    readonly property var themeAccentTexts: themeTokens.themeAccentTexts

    readonly property string visualizationLowColor: themePreferencesBridge ? themePreferencesBridge.lowColor : "#38bdf8"
    readonly property string visualizationMidColor: themePreferencesBridge ? themePreferencesBridge.midColor : "#a78bfa"
    readonly property string visualizationHighColor: themePreferencesBridge ? themePreferencesBridge.highColor : "#f472b6"
    property int selectedThemeIndex: themePreferencesBridge ? themePreferencesBridge.themeIndex : 0
    property string selectedTheme: themeNames[selectedThemeIndex]
    readonly property color activeBg: themeBackgrounds[selectedThemeIndex]
    readonly property color activeSurface: themeSurfaces[selectedThemeIndex]
    readonly property color activeSurfaceRaised: themeSurfaceRaised[selectedThemeIndex]
    readonly property color activeBorder: themeBorders[selectedThemeIndex]
    readonly property color activeFg: themeForegrounds[selectedThemeIndex]
    readonly property color activeMuted: themeMutedForegrounds[selectedThemeIndex]
    readonly property color activeAccent: themeAccentColors[selectedThemeIndex]
    readonly property color activeAccentText: themeAccentTexts[selectedThemeIndex]

    property var metadataBridge: metadata
    property var playbackBridge: typeof playbackSession !== "undefined" ? playbackSession : null
    property var liveBridge: livePresentation
    property var analysisJobBridge: typeof analysisJob !== "undefined" ? analysisJob : null
    property var analysisPresentationBridge: typeof analysisPresentation !== "undefined" ? analysisPresentation : null
    property var captureMonitorBridge: typeof captureMonitor !== "undefined" ? captureMonitor : null
    property var endpointSelectionBridge: typeof endpointSelection !== "undefined" ? endpointSelection : null
    property var themePreferencesBridge: typeof themePreferences !== "undefined" ? themePreferences : null
    property var overlayBridge: typeof overlayController !== "undefined" ? overlayController : (typeof macOverlayController !== "undefined" ? macOverlayController : null)
    property var storageRecoveryBridge: typeof storageRecovery !== "undefined" ? storageRecovery : null
    property var libraryCatalogBridge: typeof libraryCatalog !== "undefined" ? libraryCatalog : null
    property var libraryPreferencesBridge: typeof libraryPreferences !== "undefined" ? libraryPreferences : null
    property var visualizationPresentationBridge: typeof visualizationPresentation !== "undefined" ? visualizationPresentation : null

    readonly property bool analysisResultMatchesSelection: analysisJobBridge !== null
        && selectedAudioUrl.toString() !== ""
        && analysisJobBridge.sourcePath !== ""
        && analysisJobBridge.sourcePath === window.urlToLocalPath(selectedAudioUrl)

    property bool overlayDisplaySelectionRequired: false
    property bool overlayDisplayRecoveryPending: false
    property bool overlayWasVisibleBeforeAvailabilityLoss: false
    property bool overlayHiddenByUser: false
    property bool overlayLaunchFallbackActive: false
    // UI-visible count of native overlay recovery requests; the bridge performs retry work.
    property int overlayRecoveryAttemptCount: 0
    property bool overlayRecoveryPausedByUser: false
    readonly property int overlayRecoveryAttemptLimit: 3
    property int overlayGeometryRevision: 0
    property int overlaySettingsRevision: 0
    property bool overlayOpacityEditInFlight: false
    property real overlayPendingOpacity: -1
    property int overlayPreferredScreenIndex: -1
    property string overlayPreferredDisplayName: ""
    property int overlayPreferredSizeIndex: 1
    property bool overlayPersistedDiagnosticDismissed: false

    property url browseFolder: ""
    property var catalogRows: []
    property var recursiveCatalogRows: []
    property bool recursiveCatalogActive: false
    property bool sortDescending: false
    property string selectedName: ""
    property url selectedAudioUrl: ""
    property string latestPublishedSourceSelectionStatus: ""
    property string metadataStatus: "Choose an audio file to inspect its metadata."
    property bool metadataRetryPending: false
    property string visualizationSelectionResetReason: ""
    property string visualizationRecoveryAnnouncement: ""
    property string persistedRecoveryOutcomeAnnouncementKey: ""
    property bool persistedRecoverySelectionActivated: false
    property string activeAnalysisOutcomeAnnouncementKey: ""
    property string activeWorkerOutcomeAnnouncementKey: ""
    property bool storageReopenPending: false
    property string themePreferenceAnnouncement: ""
    property string catalogDiagnostic: ""
    property url pendingAddFolder: ""
    property string pendingRemoveFolder: ""
    property int addFolderScanProgress: 0
    property string addFolderState: "ready"

    readonly property bool libraryAnalysisResultReady: selectedName !== ""
        && analysisJobBridge !== null
        && (analysisJobBridge.status === "Complete" || analysisJobBridge.result !== "")
    readonly property string acceptedAnalysisIdentity: typeof visualizationPresentation === "undefined"
        || !libraryAnalysisResultReady
        || visualizationPresentation.generation < 0 || visualizationPresentation.revision < 0
        ? ""
        : (selectedName + "|generation:" + visualizationPresentation.generation + "|revision:" + visualizationPresentation.revision)

    property bool overlayVisualStateRecoveryRequired: false
    property bool overlayCaptureEvidenceStale: false
    readonly property string overlayRecoveryEvidenceLabel: overlayCaptureEvidenceStale ? "Live evidence stale until fresh capture" : "Live evidence current"
    property string overlayRecoveryAnnouncement: ""
    property bool overlayInvalidOpacityRecoveryPending: false
    property bool overlayCalibrationOpen: false
    property bool overlayCalibrationPreviewActive: false
    property int overlayCalibrationSavedScreenIndex: -1
    property int overlayCalibrationSavedSizeIndex: 1
    property real overlayCalibrationSavedOpacity: 0.9
    property bool overlayCalibrationSavedClickThrough: false
    property string overlayPulseAnnouncement: "Beat pulse is idle until fresh Monitoring capture and valid BPM are available."

    readonly property bool playbackMatchesSelection: playbackBridge && selectedAudioUrl.toString() !== ""
        && playbackBridge.source.toString() === selectedAudioUrl.toString()
    readonly property bool analysisCacheIdentityReady: libraryPage && libraryPage.cacheContent && libraryPage.cacheEngine && libraryPage.cacheConfig && libraryPage.cacheMode
        && libraryPage.cacheContent.text.trim() !== ""
        && libraryPage.cacheEngine.text.trim() !== ""
        && libraryPage.cacheConfig.text.trim() !== ""
        && libraryPage.cacheMode.acceptableInput
    property bool analysisCacheIdentityDirty: libraryPage && libraryPage.cacheEngine && libraryPage.cacheConfig && libraryPage.cacheMode
        && libraryPage.cacheEngine.text !== "" && libraryPage.cacheConfig.text !== ""
        && (libraryPage.cacheMode.currentText === "offline" || libraryPage.cacheMode.currentText === "live")
    readonly property int recursiveAudioResultCount: {
        let count = 0
        for (let i = 0; i < recursiveCatalogRows.length; ++i)
            if (recursiveCatalogRows[i].audio) ++count
        return count
    }

    onBrowseFolderChanged: refreshCatalog()
    onClosing: {
        window.overlayWasVisibleBeforeAvailabilityLoss = false
        window.overlayDisplayRecoveryPending = false
        if (overlayBridge) overlayBridge.hideOverlay()
    }

    Component.onCompleted: {
        if (overlayBridge) {
            if (!overlayBridge.attach(djOverlay, window)) {
                window.overlayLaunchFallbackActive = true
                window.overlayDisplayRecoveryPending = true
                window.overlayDisplaySelectionRequired = true
                window.overlayCaptureEvidenceStale = true
            } else {
                const synced = window.syncOverlaySettingsFromBridge()
                if (!synced) {
                    window.overlayLaunchFallbackActive = true
                    window.overlayDisplayRecoveryPending = true
                    window.overlayDisplaySelectionRequired = true
                    window.overlayCaptureEvidenceStale = true
                }
            }
        }
        if (window.endpointSelectionBridge) {
            window.lastSelectedEndpointId = window.endpointSelectionBridge.selectedEndpoint
        }
        if (window.overlayBridge && !window.captureMonitorBridge) {
            window.focusOverlayCaptureStartupFailure()
        }
        if (typeof libraryPreferences !== "undefined" && libraryPreferences.folder !== "") {
            browseFolder = libraryPreferences.folder
        } else {
            refreshCatalog()
        }
        window.startupComplete = true
        window.visible = true
    }

    // --- Theme & appearance helpers ---
    function selectThemeIndex(index) {
        const nextIndex = Math.max(0, Math.min(window.themeNames.length - 1, index))
        window.selectedThemeIndex = nextIndex
        window.selectedTheme = window.themeNames[nextIndex]
        window.themePreferenceAnnouncement = "Theme selected: " + window.selectedTheme + ". " + (window.themePreferencesBridge && window.themePreferencesBridge.reduceMotion ? "Reduced motion is enabled." : "Full motion is enabled.")
        if (window.themePreferencesBridge)
            window.themePreferencesBridge.themeIndex = nextIndex
        if (djPage && djPage.visualizationPanel && djPage.visualizationPanel.visualizationCanvas)
            djPage.visualizationPanel.visualizationCanvas.requestPaint()
        return true
    }
    function setReduceMotionPreference(enabled) {
        if (!window.themePreferencesBridge) return false
        window.themePreferencesBridge.reduceMotion = enabled
        window.themePreferenceAnnouncement = enabled
            ? "Reduced motion enabled for " + window.selectedTheme + "; beat pulse and presentation transitions are minimized."
            : "Reduced motion disabled for " + window.selectedTheme + "; standard presentation transitions restored."
        return true
    }
    function resetAppearancePreferences() {
        if (!window.themePreferencesBridge) return false
        window.themePreferencesBridge.reset()
        const defaultIndex = window.themePreferencesBridge.themeIndex
        window.selectThemeIndex(defaultIndex)
        window.setReduceMotionPreference(false)
        window.themePreferenceAnnouncement = "Appearance reset to " + window.themeNames[defaultIndex] + " theme with full motion."
        return true
    }

    // --- Library, playback & visualization helpers ---
    function urlToLocalPath(u) { return LibraryLogic.urlToLocalPath(u) }
    function localFolderUrl(path) { return LibraryLogic.localFolderUrl(path) }
    function configuredLibraryFolders() { return LibraryLogic.configuredLibraryFolders(window) }
    function refreshCatalog() { LibraryLogic.refreshCatalog(window) }
    function scanConfiguredLibraryFolders() { return LibraryLogic.scanConfiguredLibraryFolders(window) }
    function startAddFolderScan() { LibraryLogic.startAddFolderScan(window) }
    function finishAddFolderScan() { LibraryLogic.finishAddFolderScan(window) }
    function resetLibraryBrowserSelection(message) { LibraryLogic.resetLibraryBrowserSelection(window, message) }
    function returnFromRecursiveResults() { LibraryLogic.returnFromRecursiveResults(window) }
    function returnLibraryFromRecursiveShortcut() { navigation.currentIndex = 0; window.returnFromRecursiveResults() }
    function navigateLibraryParentFolder() { LibraryLogic.navigateLibraryParentFolder(window) }
    function openLibraryFolderChooser() { window.announceVisualizationRecovery("Add a Library folder dialog opened."); dialogs.folderPicker.open(); libraryPage.chooseFolder.forceActiveFocus() }
    function handleLibraryFolderChooserRejected() { window.announceVisualizationRecovery("Library folder selection canceled; the current folder remains open."); libraryPage.chooseFolder.forceActiveFocus() }
    function toggleLibrarySort(target) { navigation.currentIndex = 0; window.sortDescending = !window.sortDescending; libraryPage.browser.currentIndex = -1; window.announceVisualizationRecovery("Library sorted by file name in " + (window.sortDescending ? "descending" : "ascending") + " order."); target.forceActiveFocus() }
    function focusLibrarySortControl() { navigation.currentIndex = 0; libraryPage.sortOrder.forceActiveFocus(); window.announceVisualizationRecovery("Library sort control focused; activate to reverse name order.") }
    function clearLibraryFilter(target) { libraryPage.search.text = ""; target.forceActiveFocus(); window.announceVisualizationRecovery("Library filter cleared; " + files.count + " folder entries are visible.") }
    function clearLibrarySelectionAndFilter(target) { window.clearSelectedAudio(); libraryPage.search.text = ""; libraryPage.browser.currentIndex = -1; target.forceActiveFocus(); window.announceVisualizationRecovery("Library selection and filter cleared; all folder entries are visible.") }
    function focusLibraryFilter(message) { libraryPage.search.forceActiveFocus(); libraryPage.search.selectAll(); window.announceVisualizationRecovery(message === undefined ? "Library filter focused." : message) }
    function focusLibraryResults() { navigation.currentIndex = 0; if (window.recursiveCatalogActive) { libraryPage.recursiveResultsView.forceActiveFocus(); window.announceVisualizationRecovery("Recursive Library results focused.") } else { libraryPage.browser.forceActiveFocus(); window.announceVisualizationRecovery("Library folder results focused.") } }
    function focusLibraryFolderChooser() { navigation.currentIndex = 0; libraryPage.chooseFolder.forceActiveFocus(); window.announceVisualizationRecovery("Library folder chooser focused.") }
    function focusLibraryRecursiveAction() { navigation.currentIndex = 0; libraryPage.addFolderRecursively.forceActiveFocus(); window.announceVisualizationRecovery("Library recursive catalog action focused.") }
    function focusLibraryFolderPath() { navigation.currentIndex = 0; libraryPage.folderPath.forceActiveFocus(); window.announceVisualizationRecovery("Current Library folder path focused.") }
    function focusLibraryParentAction() { navigation.currentIndex = 0; libraryPage.parentFolder.forceActiveFocus(); window.announceVisualizationRecovery("Library parent-folder action focused.") }
    function focusLibraryCatalogStatus() { navigation.currentIndex = 0; libraryPage.catalogResultCount.forceActiveFocus(); window.announceVisualizationRecovery("Library catalog result count focused.") }
    function focusLibraryRecursiveAnalysisAction() { navigation.currentIndex = 0; libraryPage.analyzeRecursiveResults.forceActiveFocus(); window.announceVisualizationRecovery("Recursive Library analysis action focused.") }
    function focusLibraryRecursiveReturnAction() { navigation.currentIndex = 0; libraryPage.returnToFolderBrowser.forceActiveFocus(); window.announceVisualizationRecovery("Library return-to-folder action focused.") }
    function focusLibrarySelectionStatus() { navigation.currentIndex = 0; libraryPage.librarySelectionStatus.forceActiveFocus(); window.announceVisualizationRecovery("Library selection status focused.") }
    function focusLibraryPlaybackAction() { navigation.currentIndex = 0; libraryPage.playbackCard.playSelectedTrack.forceActiveFocus(); window.announceVisualizationRecovery("Selected Library playback action focused.") }
    function focusLibraryAnalysisAction() { navigation.currentIndex = 0; libraryPage.analyzeSelectedAudio.forceActiveFocus(); window.announceVisualizationRecovery("Selected Library analysis action focused.") }
    function focusLibraryMetadataErrorGuidance() { navigation.currentIndex = 0; libraryPage.metadataErrorGuidance.forceActiveFocus(); window.announceVisualizationRecovery("Library metadata error guidance focused.") }
    function focusLibraryRecoveryNextAction() { navigation.currentIndex = 0; libraryPage.analysisRecoveryNextAction.forceActiveFocus(); window.announceVisualizationRecovery("Library recovery next action focused.") }
    function focusLibraryAnalysisQueue() { navigation.currentIndex = 0; libraryPage.analysisQueueProgress.forceActiveFocus(); window.announceVisualizationRecovery("Library analysis queue progress focused.") }
    function focusLibraryAnalysisFailure() { navigation.currentIndex = 0; libraryPage.analysisFailureReason.forceActiveFocus(); window.announceVisualizationRecovery("Library analysis failure status focused.") }
    function focusLibraryShortcutHelp() { navigation.currentIndex = 0; libraryPage.libraryShortcutHelp.forceActiveFocus(); window.announceVisualizationRecovery("Library keyboard shortcut help focused.") }
    function focusLibraryRefreshAction() { navigation.currentIndex = 0; libraryPage.refreshFolder.forceActiveFocus(); window.announceVisualizationRecovery("Library refresh action focused.") }
    function focusLibraryMetadataStatus() { navigation.currentIndex = 0; libraryPage.metadataStatusLabel.forceActiveFocus(); window.announceVisualizationRecovery("Selected Library metadata status focused.") }
    function reopenLibrarySelectionFromShortcut() { const accepted = window.reopenSelectedLibraryTrack(); libraryPage.playbackCard.reopenSelectedPlayback.forceActiveFocus(); return accepted }
    function playLibrarySelectionFromShortcut() { const accepted = window.playSelectedLibraryTrack(); libraryPage.playbackCard.playSelectedTrack.forceActiveFocus(); return accepted }
    function analyzeLibrarySelectionFromShortcut() { const accepted = window.analysisJobBridge.submitSelectedFile(window.urlToLocalPath(window.selectedAudioUrl)); if (accepted) window.clearVisualizationForCaptureState("Analysis queued; previous visualization evidence is stale until fresh accepted analysis."); window.announceVisualizationRecovery(accepted ? "Selected audio analysis queued." : "Selected audio analysis could not be queued; check the source and retry."); libraryPage.analyzeSelectedAudio.forceActiveFocus(); return accepted }
    function activateLibraryFocusedEntry() { window.activateEntry(libraryPage.browser.currentIndex); window.announceVisualizationRecovery("Activated the focused Library entry."); libraryPage.browser.forceActiveFocus() }
    function requestLibraryRecursiveCatalog() { libraryPage.addFolderRecursively.click() }
    function focusLibraryBatchProgress() { navigation.currentIndex = 0; libraryPage.analysisBatchProgressBar.forceActiveFocus(); window.announceVisualizationRecovery("Library analysis batch progress focused.") }
    function focusLibraryBatchResult() { navigation.currentIndex = 0; libraryPage.analysisBatchLastResult.forceActiveFocus(); window.announceVisualizationRecovery("Library analysis batch result focused.") }
    function focusLibraryBatchPublication() { navigation.currentIndex = 0; libraryPage.analysisBatchPublicationSummary.forceActiveFocus(); window.announceVisualizationRecovery("Library analysis batch publication summary focused.") }
    function focusLibraryBatchSource() { navigation.currentIndex = 0; libraryPage.analysisBatchLastSource.forceActiveFocus(); window.announceVisualizationRecovery("Library analysis batch source focused.") }
    function focusLibraryLatestPublishedSource() { navigation.currentIndex = 0; libraryPage.selectLatestPublishedSource.forceActiveFocus(); window.announceVisualizationRecovery("Latest published analysis source action focused.") }
    function focusLibraryBatchStatus() { navigation.currentIndex = 0; libraryPage.analysisBatchStatus.forceActiveFocus(); window.announceVisualizationRecovery("Library analysis batch status focused.") }
    function browserEmptyMessage() {
        if (!window.browseFolder.toString()) return "Choose a folder to browse."
        if (files.status === FolderListModel.Error) return "This folder could not be read. Choose another folder or check its permissions."
        if (files.status === FolderListModel.Loading) return "Loading folder contents…"
        if (window.catalogDiagnostic !== "") return "This folder could not be read: " + window.catalogDiagnostic
        return "No matching audio files or folders. Try a different search or choose another folder."
    }
    function playSelectedLibraryTrack() { return LibraryLogic.playSelectedLibraryTrack(window) }
    function reopenSelectedLibraryTrack() { return LibraryLogic.reopenSelectedLibraryTrack(window) }
    function activateEntry(index) { LibraryLogic.activateEntry(window, index) }
    function clearSelectedAudio() { LibraryLogic.clearSelectedAudio(window) }
    function clearVisualizationForCaptureState(reason) { LibraryLogic.clearVisualizationForCaptureState(window, reason) }
    function announceVisualizationRecovery(message) { window.visualizationRecoveryAnnouncement = message; if (djPage && djPage.visualizationPanel && djPage.visualizationPanel.visualizationCanvas) djPage.visualizationPanel.visualizationCanvas.forceActiveFocus() }
    function announceCaptureRecoveryState(message) {
        if (window.overlayCaptureEvidenceStale && message.indexOf("native recovery completes") < 0)
            message += " Live evidence is stale until native recovery completes and fresh capture arrives."
        if (window.overlayInvalidOpacityRecoveryPending && message.indexOf("90 percent opacity") < 0)
            message += " Invalid opacity was replaced with safe 90 percent opacity."
        window.overlayRecoveryAnnouncement = message
        window.clearVisualizationForCaptureState(message)
        window.announceVisualizationRecovery(message)
    }
    function retryVisualizationAnalysis() { return LibraryLogic.retryVisualizationAnalysis(window) }
    function clearVisualizationPositionAndFocus() { const c = djPage.visualizationPanel.visualizationCanvas; c.selectedPosition = -1; c.selectedSpectrumBin = -1; c.requestPaint(); c.forceActiveFocus() }
    function visualizationPositionToFrame(position, durationFrames) { return LibraryLogic.visualizationPositionToFrame(position, durationFrames) }
    function seekPlaybackToVisualizationPosition(position, durationFrames) { return LibraryLogic.seekPlaybackToVisualizationPosition(window, position, durationFrames) }
    function stopPlaybackWithRecovery(message) { return LibraryLogic.stopPlaybackWithRecovery(window, message) }
    function togglePlaybackPause() { return LibraryLogic.togglePlaybackPause(window) }
    function refreshPlaybackOutputs() { return LibraryLogic.refreshPlaybackOutputs(window) }
    function playbackDeviceIdAt(index, label) { return LibraryLogic.playbackDeviceIdAt(index, label) }
    function startNativePlaybackOutput() { return LibraryLogic.startNativePlaybackOutput(window) }
    function reopenSelectedPlayback() { return LibraryLogic.reopenSelectedPlayback(window) }
    function retryNativePlaybackOutput() { return LibraryLogic.retryNativePlaybackOutput(window) }
    function syncVisualizationSelectionFromPlayback(frame, durationFrames) { return LibraryLogic.syncVisualizationSelectionFromPlayback(window, frame, durationFrames) }

    // --- Overlay helpers ---
    function transitionCaptureEvidence(stale, message, focusTarget) { return OverlayLogic.transitionCaptureEvidence(window, stale, message, focusTarget) }
    function focusOverlayAvailabilityRecovery(message, target) { return OverlayLogic.focusOverlayAvailabilityRecovery(window, message, target) }
    function focusOverlayBridgeSettingsFailure(message, target) { return OverlayLogic.focusOverlayBridgeSettingsFailure(window, message, target) }
    function focusOverlayRestoredState(message, target) { return OverlayLogic.focusOverlayRestoredState(window, message, target) }
    function focusOverlayHiddenState(message, target) { return OverlayLogic.focusOverlayHiddenState(window, message, target) }
    function focusOverlayRestoreFailure(message, target) { return OverlayLogic.focusOverlayRestoreFailure(window, message, target) }
    function focusOverlayUnlockState(message, target) { return OverlayLogic.focusOverlayUnlockState(window, message, target) }
    function focusOverlaySettingsRecoveryFailure(message, target) { return OverlayLogic.focusOverlaySettingsRecoveryFailure(window, message, target) }
    function focusOverlayAttachFailure(message) { return OverlayLogic.focusOverlayAttachFailure(window, message) }
    function focusOverlayCaptureStartupFailure() { return OverlayLogic.focusOverlayCaptureStartupFailure(window) }
    function focusOverlayRecoveryAction(message) { return OverlayLogic.focusOverlayRecoveryAction(window, message) }
    function restoreOverlayDisplaySelectionFromBridge() { return OverlayLogic.restoreOverlayDisplaySelectionFromBridge(window) }
    function restoreOverlayVisualStateFromBridge() { return OverlayLogic.restoreOverlayVisualStateFromBridge(window) }
    function syncOverlaySizePreferenceFromGeometry(geometry) { return OverlayLogic.syncOverlaySizePreferenceFromGeometry(window, geometry) }
    function syncOverlayGeometryStateFromBridge() { return OverlayLogic.syncOverlayGeometryStateFromBridge(window) }
    function syncOverlaySettingsStateFromBridge() { return OverlayLogic.syncOverlaySettingsStateFromBridge(window) }
    function syncOverlaySettingsFromBridge() { return OverlayLogic.syncOverlaySettingsFromBridge(window) }
    function reapplyOverlayVisualState() { return OverlayLogic.restoreOverlayVisualStateFromBridge(window) }
    function markOverlayRecoveryStale(reason) { OverlayLogic.markOverlayRecoveryStale(window, reason) }
    function restoreOverlayFallbackControls(reason) { OverlayLogic.restoreOverlayFallbackControls(window, reason) }
    function showOverlayAndHideControls() { return OverlayLogic.showOverlayAndHideControls(window) }
    function unlockOverlayAndRestoreFocus() { return OverlayLogic.unlockOverlayAndRestoreFocus(window) }
    function reapplyOverlaySettingsAndRestore() { return OverlayLogic.reapplyOverlaySettingsAndRestore(window) }
    function focusOverlayReapplyShortcut() { return OverlayLogic.focusOverlayReapplyShortcut(window) }
    function handleOverlayReapplyAction() { return OverlayLogic.handleOverlayReapplyButtonAction(window) }
    function handleOverlayReapplyButtonAction() { return OverlayLogic.handleOverlayReapplyButtonAction(window) }
    function handleOverlayUnlockAction() { return OverlayLogic.handleOverlayUnlockAction(window) }
    function focusOverlaySummaryReviewShortcut() { return OverlayLogic.focusOverlaySummaryReviewShortcut(window) }
    function focusOverlayUnlockShortcut() { return OverlayLogic.focusOverlayUnlockShortcut(window) }
    function focusOverlayShowShortcut() { return OverlayLogic.focusOverlayShowShortcut(window) }
    function focusOverlayHideShortcut() { return OverlayLogic.focusOverlayHideShortcut(window) }
    function focusOverlaySizeShortcut() { return OverlayLogic.focusOverlaySizeShortcut(window) }
    function focusOverlayClickThroughShortcut() { return OverlayLogic.focusOverlayClickThroughShortcut(window) }
    function focusOverlayOpacityShortcut() { return OverlayLogic.focusOverlayOpacityShortcut(window) }
    function handleOverlayOpacityResetResult(applied, resetOpacity) { OverlayLogic.handleOverlayOpacityResetResult(window, applied, resetOpacity) }
    function handleOverlayOpacityResetAction(resetOpacity) { return OverlayLogic.handleOverlayOpacityResetAction(window, resetOpacity) }
    function handleOverlaySizeShortcut() { return OverlayLogic.handleOverlaySizeShortcut(window) }
    function openOverlayCalibration() { return OverlayLogic.openOverlayCalibration(window) }
    function rollbackOverlayCalibration() { return OverlayLogic.rollbackOverlayCalibration(window) }
    function saveOverlayCalibration() { return OverlayLogic.saveOverlayCalibration(window) }
    function focusOverlayOpacityEditRecovery(message) { return OverlayLogic.focusOverlayOpacityEditRecovery(window, message) }
    function focusOverlayDisplaySelectionRecovery(message) { return OverlayLogic.focusOverlayDisplaySelectionRecovery(window, message) }
    function focusOverlayDisplayRecoveryFailure(message, target) { return OverlayLogic.focusOverlayDisplayRecoveryFailure(window, message, target) }
    function focusOverlaySizeRecovery(message) { return OverlayLogic.focusOverlaySizeRecovery(window, message) }
    function handleOverlayClickThroughButtonAction(requestedClickThrough) { return OverlayLogic.handleOverlayClickThroughButtonAction(window, requestedClickThrough) }
    function handleOverlayClickThroughShortcutAction() { return OverlayLogic.handleOverlayClickThroughShortcutAction(window) }
    function handleOverlayClickThroughShortcut() { return OverlayLogic.handleOverlayClickThroughShortcutAction(window) }
    function handleOverlayRetryShortcutAction() { return OverlayLogic.handleOverlayRetryShortcutAction(window) }
    function handleOverlayRetryShortcut() { return OverlayLogic.handleOverlayRetryShortcutAction(window) }
    function handleOverlayRetryAction() { return OverlayLogic.handleOverlayRetryAction(window) }
    function handleOverlayRetryButtonAction() { return OverlayLogic.handleOverlayRetryButtonAction(window) }
    function handleOverlayShowButtonAction() { return OverlayLogic.handleOverlayShowButtonAction(window) }
    function handleOverlayShowAction() { return OverlayLogic.handleOverlayShowAction(window) }
    function focusOverlayDisplayShortcut() { return OverlayLogic.focusOverlayDisplayShortcut(window) }
    function focusOverlayRetryShortcut() { return OverlayLogic.focusOverlayRetryShortcut(window) }
    function handleOverlayResumeShortcut() { return OverlayLogic.handleOverlayResumeShortcut(window) }
    function handleOverlayResumeRecoveryAction() { return OverlayLogic.handleOverlayResumeRecoveryAction(window) }
    function handleOverlayClearSafeModeShortcut() { return OverlayLogic.handleOverlayClearSafeModeShortcut(window) }
    function handleOverlayClearSafeModeAction() { return OverlayLogic.handleOverlayClearSafeModeAction(window) }
    function handleOverlayStopShortcut() { return OverlayLogic.handleOverlayStopShortcut(window) }
    function handleOverlayStopRecoveryAction() { return OverlayLogic.handleOverlayStopRecoveryAction(window) }
    function handleOverlayPausedPageShortcut() { return OverlayLogic.focusOverlayRecoveryAction(window, "Paused overlay recovery page opened; Resume recovery is ready. Live evidence remains stale until fresh capture arrives.") }
    function handleOverlayPausedFocusShortcut() { return OverlayLogic.focusOverlayRecoveryAction(window, "Paused overlay recovery; Resume recovery focused. Live evidence remains stale until fresh capture arrives.") }
    function handleOverlayHideToggleShortcut() { return OverlayLogic.handleOverlayHideToggleShortcut(window) }
    function handleOverlayRestoreAction() { return OverlayLogic.handleOverlayRestoreButtonAction(window) }
    function handleOverlayRestoreButtonAction() { return OverlayLogic.handleOverlayRestoreButtonAction(window) }
    function handleOverlayHideAction() { return OverlayLogic.handleOverlayHideAction(window) }
    function recoverOverlayAfterDisplayChange() { return OverlayLogic.recoverOverlayAfterDisplayChange(window) }
    function forgetUnavailableOverlayDisplay() { OverlayLogic.forgetUnavailableOverlayDisplay(window) }
    function persistOverlayDisplaySelection(index, name) { return OverlayLogic.persistOverlayDisplaySelection(window, index, name) }
    function hideOverlayAndRestoreControls() { OverlayLogic.hideOverlayAndRestoreControls(window) }
    function focusOverlayRecoveryPauseState(message, target) { return OverlayLogic.focusOverlayRecoveryPauseState(window, message, target) }
    function resetOverlayRecoveryAttempts() { OverlayLogic.resetOverlayRecoveryAttempts(window) }
    function stopOverlayRecoveryAttempts() { OverlayLogic.stopOverlayRecoveryAttempts(window) }
    function focusOverlayPulseStatus() { OverlayLogic.focusOverlayPulseStatus(window) }
    function focusOverlayNoDisplayRecovery() { return OverlayLogic.focusOverlayNoDisplayRecovery(window) }
    function handleOverlayInteractionStateChanged() { OverlayLogic.handleOverlayInteractionStateChanged(window) }
    function handleOverlayOpacityChanged() { OverlayLogic.handleOverlayOpacityChanged(window) }
    function handleOverlaySizeChangeResult(resized, nextIndex) { OverlayLogic.handleOverlaySizeChangeResult(window, resized, nextIndex) }
    function handleOverlayGeometryRecovery() { OverlayLogic.handleOverlayGeometryRecovery(window) }
    function focusOverlayDisplayLoss() { return OverlayLogic.focusOverlayDisplayLoss(window) }
    function announceOverlayGeometryState() { return OverlayLogic.announceOverlayGeometryState(window) }
    function focusOverlayGeometrySyncFailure() { return OverlayLogic.focusOverlayGeometrySyncFailure(window) }
    function focusOverlayDisplaySelectionRequired() { return OverlayLogic.focusOverlayDisplaySelectionRequired(window) }
    function handleOverlayWindowClosing(closeRequest) { closeRequest.accepted = false; window.hideOverlayAndRestoreControls() }
    function quitApplication() {
        window.overlayWasVisibleBeforeAvailabilityLoss = false
        window.overlayDisplayRecoveryPending = false
        window.overlayHiddenByUser = false
        if (window.overlayBridge) window.overlayBridge.hideOverlay()
        window.announceCaptureRecoveryState("Beatglass is quitting; overlay hidden and persisted settings retained.")
        Qt.quit()
    }

    function handleOverlayEndpointChanged() {
        if (!window.startupComplete || !window.endpointSelectionBridge) return
        const nextEndpoint = window.endpointSelectionBridge.selectedEndpoint
        if (window.endpointSelectionBridge.endpoints.length > 0
                && window.endpointSelectionBridge.status.indexOf("Error") < 0
                && nextEndpoint === window.lastSelectedEndpointId) {
            return
        }
        window.lastSelectedEndpointId = nextEndpoint
        window.overlayCaptureEvidenceStale = true
        window.overlayDisplayRecoveryPending = true
        window.clearVisualizationForCaptureState("Selection cleared because the capture endpoint changed.")
        if (window.endpointSelectionBridge.status.indexOf("Error") >= 0)
            window.announceVisualizationRecovery("Capture endpoint retry failed; check permission and reacquire a device. Overlay evidence is stale until fresh capture arrives.")
        else if (window.endpointSelectionBridge.endpoints.length === 0)
            window.announceVisualizationRecovery("No capture endpoint is available; connect a device and refresh. Overlay evidence is stale until fresh capture arrives.")
        else
            window.announceVisualizationRecovery("Capture endpoint changed; waiting for a fresh accepted snapshot. Overlay evidence is stale until fresh capture arrives.")
        if (navigation.currentIndex === 2)
            settingsPage.endpointSelector.forceActiveFocus()
    }

    function handleCaptureMonitorStatusChanged() {
        if (!window.captureMonitorBridge || !window.startupComplete) return
        if (window.captureMonitorBridge.status === "Error") {
            window.transitionCaptureEvidence(true, "No output device or permission; retry monitoring to acquire a fresh snapshot.", djPage.retryOverlayButton)
            djPage.retryOverlayButton.forceActiveFocus()
            djPage.retryOverlay.forceActiveFocus()
        } else if (window.captureMonitorBridge.status === "Starting") {
            window.transitionCaptureEvidence(true, "Overlay capture starting; live evidence remains stale until fresh audio arrives.", djPage.overlayLiveMonitoringState)
        } else if (window.captureMonitorBridge.status === "Reacquiring") {
            window.transitionCaptureEvidence(true, "Output device reacquiring; visualization focus restored when fresh audio arrives.", djPage.overlayLiveMonitoringState)
        } else if (window.captureMonitorBridge.status === "Stopped") {
            window.overlayCaptureEvidenceStale = true
            window.announceCaptureRecoveryState("Output monitoring stopped; previously displayed live evidence is stale until monitoring resumes.")
        } else if (window.captureMonitorBridge.status === "Monitoring" && window.overlayCaptureEvidenceStale && !window.overlayDisplayRecoveryPending && !window.overlayHiddenByUser && !window.overlayRecoveryPausedByUser && window.overlayRecoveryAttemptCount < window.overlayRecoveryAttemptLimit && !window.overlayLaunchFallbackActive && !window.overlayVisualStateRecoveryRequired && !window.overlayWasVisibleBeforeAvailabilityLoss) {
            window.transitionCaptureEvidence(false, "Overlay capture recovered; fresh accepted snapshot is available.", djPage.overlayLiveMonitoringState)
        }
    }

    // --- Bridge signal connections ---
    Connections {
        target: window.storageRecoveryBridge
        function onStatusChanged() {
            if (storageRecovery.status === "Opening storage") {
                window.storageReopenPending = true
                window.activeWorkerOutcomeAnnouncementKey = ""
                window.persistedRecoveryOutcomeAnnouncementKey = ""
                window.persistedRecoverySelectionActivated = false
                return
            }
            if (storageRecovery.status === "Storage closed" || storageRecovery.status.indexOf("Storage error:") === 0) {
                window.storageReopenPending = false
                window.activeWorkerOutcomeAnnouncementKey = ""
                window.persistedRecoveryOutcomeAnnouncementKey = ""
                window.persistedRecoverySelectionActivated = false
                if (libraryPage && libraryPage.reopenStorage) libraryPage.reopenStorage.forceActiveFocus()
                window.announceVisualizationRecovery("Storage is unavailable; reopen storage before retrying analysis recovery.")
            }
        }
        function onRetryableRunsChanged() {
            if (!window.storageReopenPending || storageRecovery.status !== "Storage open") return
            window.storageReopenPending = false
            window.persistedRecoverySelectionActivated = false
            if (storageRecovery.retryableRunIds.length > 0) {
                window.announceVisualizationRecovery("Storage reopened; " + storageRecovery.retryableRunIds.length + " persisted recovery runs are available.")
                if (libraryPage && libraryPage.persistedRecoveryRuns) libraryPage.persistedRecoveryRuns.forceActiveFocus()
            } else {
                window.announceVisualizationRecovery("Storage reopened; no persisted recovery runs are available.")
                appHeader.libraryTab.forceActiveFocus()
            }
        }
        function onSelectedRunIdChanged() {
            window.persistedRecoverySelectionActivated = false
            window.persistedRecoveryOutcomeAnnouncementKey = ""
        }
        function onAnalysisAdmissionChanged() {
            if (storageRecovery.analysisStatus === "Analysis failed" || storageRecovery.analysisStatus === "Analysis cancelled")
                window.overlayPersistedDiagnosticDismissed = false
        }
        function onAnalysisStatusChanged() {
            const status = storageRecovery.analysisStatus
            if (status === "Analysis failed" || status === "Analysis cancelled")
                window.overlayPersistedDiagnosticDismissed = false
            if (storageRecovery.selectedRunId === "") {
                if (status !== "Analysis failed" && status !== "Analysis cancelled") {
                    window.activeAnalysisOutcomeAnnouncementKey = ""
                    return
                }
                if (window.activeAnalysisOutcomeAnnouncementKey === status) return
                window.activeAnalysisOutcomeAnnouncementKey = status
                window.announceVisualizationRecovery(status === "Analysis failed"
                    ? "Active analysis failed; Retry analysis is available."
                    : "Active analysis was canceled; Retry analysis is available.")
                libraryPage.retryAdmittedAnalysis.forceActiveFocus()
                return
            }
            window.activeAnalysisOutcomeAnnouncementKey = ""
            if (!window.persistedRecoverySelectionActivated || !storageRecovery.analysisRetryable
                    || (status !== "Analysis failed" && status !== "Analysis cancelled")) {
                window.persistedRecoveryOutcomeAnnouncementKey = ""
                return
            }
            const outcomeKey = storageRecovery.selectedRunId + "|" + status
            if (window.persistedRecoveryOutcomeAnnouncementKey === outcomeKey) return
            window.persistedRecoveryOutcomeAnnouncementKey = outcomeKey
            window.announceVisualizationRecovery(status === "Analysis failed"
                ? "Persisted recovery run " + storageRecovery.selectedRunId + " failed; retry is available."
                : "Persisted recovery run " + storageRecovery.selectedRunId + " was canceled; retry is available.")
            libraryPage.retryPersistedRecovery.forceActiveFocus()
        }
    }

    Connections {
        target: window.themePreferencesBridge
        function onThemeIndexChanged() {
            const index = Math.max(0, Math.min(window.themeNames.length - 1, window.themePreferencesBridge.themeIndex))
            window.selectedThemeIndex = index
            window.selectedTheme = window.themeNames[index]
            window.themePreferenceAnnouncement = "Theme preference restored: " + window.selectedTheme + " (" + (window.themePreferencesBridge.reduceMotion ? "reduced motion" : "full motion") + ")."
            if (djPage && djPage.visualizationPanel && djPage.visualizationPanel.visualizationCanvas)
                djPage.visualizationPanel.visualizationCanvas.requestPaint()
        }
        function onReduceMotionChanged() {
            window.themePreferenceAnnouncement = window.themePreferencesBridge.reduceMotion
                ? "Reduced motion enabled for " + window.selectedTheme + "; static visualization snapshots remain available."
                : "Reduced motion disabled for " + window.selectedTheme + "; standard presentation transitions restored."
        }
    }

    Connections {
        target: window.analysisJobBridge
        function onStatusChanged() {
            const status = window.analysisJobBridge.status
            if (status === "Complete" && window.libraryAnalysisResultReady) {
                window.activeWorkerOutcomeAnnouncementKey = ""
                window.announceVisualizationRecovery("Fresh analysis result accepted; visualization recovery focus restored.")
            } else if (status !== "Failed" && status !== "Cancelled") {
                window.activeWorkerOutcomeAnnouncementKey = ""
            } else if (window.activeWorkerOutcomeAnnouncementKey === status) {
                return
            } else if (window.analysisJobBridge.canRetry) {
                window.activeWorkerOutcomeAnnouncementKey = status
                window.announceVisualizationRecovery("Analysis " + status.toLowerCase() + "; Retry analysis is available.")
                libraryPage.retryAnalysis.forceActiveFocus()
            }
        }
        function onCanRetryChanged() {
            if (!window.analysisJobBridge.canRetry)
                window.activeWorkerOutcomeAnnouncementKey = ""
        }
    }

    Connections {
        target: window.liveBridge
        function onChanged() {
            const s = window.liveBridge.status
            if (s === "Stopped" || s === "Error" || s === "Starting" || s === "Reacquiring") {
                window.clearVisualizationForCaptureState()
                window.overlayCaptureEvidenceStale = true
            }
            if (s === "Stopped")
                window.announceVisualizationRecovery("Output monitoring stopped; start monitoring from the DJ controls when an output endpoint is available.")
            else if (s === "Starting")
                window.announceVisualizationRecovery("Output monitoring is starting; waiting for the first accepted visualization snapshot.")
            else if (s === "Reacquiring")
                window.announceVisualizationRecovery("Output monitoring is reacquiring; previous visualization selection was cleared.")
            else if (s === "Error")
                window.announceVisualizationRecovery("Output monitoring reported an error; retry monitoring after checking the selected output and permission state.")
            else if (s === "Tracking") {
                if (window.captureMonitorBridge && window.captureMonitorBridge.status === "Monitoring" && window.overlayCaptureEvidenceStale)
                    window.transitionCaptureEvidence(false, "Overlay live analysis recovered; fresh accepted evidence is available.", djPage.overlayLiveMonitoringState)
                window.announceVisualizationRecovery("Output monitoring is tracking; visualization updates will appear as accepted data arrives.")
            }
        }
    }

    Connections {
        target: window.playbackBridge
        function onChanged() {
            if (window.playbackBridge.state === "Stopped") {
                window.clearVisualizationForCaptureState("Playback stopped; accepted visualization snapshot cleared.")
                return
            }
            const canvas = djPage.visualizationPanel.visualizationCanvas
            if (canvas.acceptedPlaybackSource !== "" && window.playbackBridge.source.toString() !== canvas.acceptedPlaybackSource) {
                window.clearVisualizationForCaptureState("Selection cleared because the playback source changed.")
                return
            }
            if (canvas.acceptedPlaybackEpoch >= 0 && window.playbackBridge.epoch !== canvas.acceptedPlaybackEpoch) {
                window.clearVisualizationForCaptureState("Selection cleared because the playback epoch changed.")
                return
            }
            if (window.playbackBridge.state !== "Stopped" && typeof visualizationPresentation !== "undefined" && canvas.renderedWaveform.length > 0)
                window.syncVisualizationSelectionFromPlayback(window.playbackBridge.currentFrame, canvas.renderedWaveform.length)
        }
    }

    Connections {
        target: window.endpointSelectionBridge
        function onChanged() { window.handleOverlayEndpointChanged() }
    }

    Connections {
        target: window.captureMonitorBridge
        function onChanged() { window.handleCaptureMonitorStatusChanged() }
    }

    Connections {
        target: window.metadataBridge
        function onStatusChanged(text) { window.metadataStatus = text }
    }

    Connections {
        target: window.overlayBridge
        function onScreenNamesChanged() {
            if (!window.overlayBridge || !window.startupComplete) return
            const wasRecoveryPending = window.overlayDisplayRecoveryPending
            const previousIndex = window.overlayPreferredScreenIndex
            const savedName = window.overlayPreferredDisplayName
            const savedIndex = savedName !== "" ? window.overlayBridge.screenNames.indexOf(savedName) : -1
            if (savedIndex >= 0) {
                window.overlayPreferredScreenIndex = savedIndex
                window.overlayDisplaySelectionRequired = false
                window.overlayDisplayRecoveryPending = false
                if (djPage && djPage.overlayDisplayControl) djPage.overlayDisplayControl.currentIndex = savedIndex
                if (wasRecoveryPending || previousIndex !== savedIndex) {
                    if (window.overlayRecoveryPausedByUser) djPage.resumeOverlayRecovery.forceActiveFocus()
                    else djPage.retryOverlay.forceActiveFocus()
                }
            } else {
                window.overlayDisplaySelectionRequired = true
                window.overlayDisplayRecoveryPending = true
                window.overlayLaunchFallbackActive = true
                window.overlayCaptureEvidenceStale = true
                window.focusOverlayDisplayLoss()
            }
        }
        function onAvailableChanged() {
            if (!window.overlayBridge || !window.startupComplete) return
            if (!window.overlayBridge.available) {
                window.overlayOpacityEditInFlight = false
                window.overlayPendingOpacity = -1
                window.overlayLaunchFallbackActive = true
                window.overlayDisplayRecoveryPending = true
                window.overlayDisplaySelectionRequired = true
                window.overlayCaptureEvidenceStale = true
                djPage.clickThroughToggle.checked = false
                window.overlayWasVisibleBeforeAvailabilityLoss = window.overlayWasVisibleBeforeAvailabilityLoss || djOverlay.visible
                if (window.overlayWasVisibleBeforeAvailabilityLoss || djOverlay.visible) {
                    if (window.overlayBridge.hideOverlay) window.overlayBridge.hideOverlay()
                    window.overlayHiddenByUser = false
                }
                window.focusOverlayAvailabilityRecovery("DJ overlay unavailable; output monitoring remains unavailable until the display recovers.", djPage.retryOverlay)
            } else {
                window.overlayRecoveryAttemptCount = 0
                window.overlayRecoveryPausedByUser = false
                window.overlayOpacityEditInFlight = false
                window.overlayPendingOpacity = -1
                djPage.clickThroughToggle.checked = window.overlayBridge.clickThrough
                const synced = window.syncOverlaySettingsStateFromBridge()
                if (window.overlayBridge.screenNames.length === 0) {
                    window.focusOverlayNoDisplayRecovery()
                } else if (!synced) {
                    window.focusOverlayBridgeSettingsFailure("Overlay bridge recovered, but settings remain unavailable; control-window fallback remains active.", djPage.retryOverlay)
                } else if (window.overlayDisplaySelectionRequired) {
                    window.focusOverlayAvailabilityRecovery("DJ overlay recovered; choose a display to re-enable overlay actions.", djPage.overlayDisplay)
                } else {
                    window.overlayDisplayRecoveryPending = false
                    if (window.overlayWasVisibleBeforeAvailabilityLoss) {
                        window.overlayWasVisibleBeforeAvailabilityLoss = false
                        if (!window.overlayRecoveryPausedByUser) window.recoverOverlayAfterDisplayChange()
                    }
                    window.focusOverlayRestoredState("DJ overlay recovered; Show, Restore, and Reapply actions are available.", djPage.overlaySettingsRetentionReviewAction)
                }
            }
        }
        function onScreensChanged() {
            if (!window.startupComplete || window.overlayScreenRecoveryInFlight) return
            const wasRecoveryPending = window.overlayDisplayRecoveryPending || window.overlayDisplaySelectionRequired
            if (window.overlayBridge && window.overlayBridge.screenNames.length > 0 && window.overlayBridge.displayName !== "")
                window.overlayPreferredDisplayName = window.overlayBridge.displayName
            if (!window.overlayBridge || window.overlayBridge.screenNames.length === 0) {
                window.focusOverlayDisplayLoss()
            } else {
                const savedNameIndex = window.overlayPreferredDisplayName !== "" ? window.overlayBridge.screenNames.indexOf(window.overlayPreferredDisplayName) : -1
                const savedIndex = savedNameIndex >= 0 ? savedNameIndex : window.overlayPreferredScreenIndex
                if (savedIndex >= 0 && savedIndex < window.overlayBridge.screenNames.length) {
                    window.overlayRecoveryAttemptCount = 0
                    window.overlayPreferredScreenIndex = savedIndex
                    window.overlayDisplaySelectionRequired = false
                    if (!wasRecoveryPending) return
                    if (!window.overlayRecoveryPausedByUser) window.recoverOverlayAfterDisplayChange()
                    else {
                        window.overlayDisplayRecoveryPending = false
                        window.focusOverlayAvailabilityRecovery("DJ overlay display restored; recovery remains paused until Resume recovery is chosen.", djPage.resumeOverlayRecovery)
                    }
                    if (!window.overlayRecoveryPausedByUser) {
                        navigation.currentIndex = 1
                        if (window.overlayBridge.clickThrough) {
                            djPage.clickThroughToggle.forceActiveFocus()
                            djPage.clickThroughCompatibility.forceActiveFocus()
                        } else {
                            djPage.retryOverlay.forceActiveFocus()
                        }
                    }
                } else {
                    window.focusOverlayDisplaySelectionRequired()
                }
            }
        }
        function onClickThroughChanged() { if (window.startupComplete) window.handleOverlayInteractionStateChanged() }
        function onOpacityChanged() { if (window.startupComplete) window.handleOverlayOpacityChanged() }
        function onGeometryChanged() {
            if (!window || !window.overlayBridge || !window.startupComplete) return
            if (!window.syncOverlaySettingsStateFromBridge()) window.focusOverlayGeometrySyncFailure()
            if (window.overlayDisplayRecoveryPending && window.overlayBridge && window.overlayBridge.screenNames.length > 0 && !window.overlayDisplaySelectionRequired)
                window.handleOverlayGeometryRecovery()
            window.announceOverlayGeometryState()
        }
    }

    // --- Models, shortcuts, standalone overlay, dialogs ---
    FolderListModel {
        id: files
        objectName: "fileModel"
        folder: window.browseFolder
        showDirs: true
        showDirsFirst: true
        showDotAndDotDot: false
        nameFilters: {
            const query = libraryPage && libraryPage.search ? libraryPage.search.text : ""
            return ["*" + query + "*.wav", "*" + query + "*.flac", "*" + query + "*.mp3", "*" + query + "*.aiff", "*" + query + "*.aif"]
        }
        caseSensitive: false
        sortField: FolderListModel.Name
        sortReversed: window.sortDescending
    }

    AppShortcuts {
        id: shortcuts
        appWindow: window
    }

    DjOverlayWindow {
        id: djOverlay
        appWindow: window
    }

    AppDialogs {
        id: dialogs
        appWindow: window
    }

    // --- Main window chrome & pages ---
    header: AppHeader {
        id: appHeader
        appWindow: window
    }

    background: Rectangle {
        color: window.themeBackgrounds[window.selectedThemeIndex]
    }

    StackLayout {
        objectName: "workspacePages"
        anchors.fill: parent
        currentIndex: appHeader.navigation.currentIndex

        LibraryPage {
            id: libraryPage
            appWindow: window
            files: files
        }

        DjPage {
            id: djPage
            appWindow: window
        }

        SettingsPage {
            id: settingsPage
            appWindow: window
        }
    }
}
