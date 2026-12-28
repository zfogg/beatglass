import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qt.labs.folderlistmodel
import "." as BeatglassDesign

ApplicationWindow {
    id: window
    readonly property var appRoot: window
    objectName: "mainWindow"

    property alias unlockOverlay: djPage.clickThroughToggle
    property alias overlayInteractionMode: djPage.clickThroughToggle
    property alias navigation: appHeader.navigation
    property alias appHeader: appHeader
    property alias djOverlay: djOverlay
    property alias libraryPage: libraryPage
    readonly property var cacheMode: libraryPage ? libraryPage.cacheMode : null
    readonly property var search: libraryPage ? libraryPage.search : null
    readonly property var browser: libraryPage ? libraryPage.browser : null
    readonly property var overlayDisplay: djPage ? djPage.overlayDisplay : null
    readonly property var resumeOverlayRecovery: djPage ? djPage.resumeOverlayRecovery : null
    readonly property var overlaySettingsRetentionReviewAction: djPage ? djPage.overlaySettingsRetentionReviewAction : null
    readonly property var retryOverlay: djPage ? djPage.retryOverlay : null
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
    width: 1220
    height: 780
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
    readonly property var themeRails: themeTokens.themeRails
    readonly property var themeSurfaces: themeTokens.themeSurfaces
    readonly property var themeSurfaceRaised: themeTokens.themeSurfaceRaised
    readonly property var themeSelected: themeTokens.themeSelected
    readonly property var themeBorders: themeTokens.themeBorders
    readonly property var themeForegrounds: themeTokens.themeForegrounds
    readonly property var themeMutedForegrounds: themeTokens.themeMutedForegrounds
    readonly property var themeAccentColors: themeTokens.themeAccentColors
    readonly property var themeAccentTexts: themeTokens.themeAccentTexts

    readonly property string visualizationLowColor: themePreferencesBridge ? themePreferencesBridge.lowColor : "#38bdf8"
    readonly property string visualizationMidColor: themePreferencesBridge ? themePreferencesBridge.midColor : "#a78bfa"
    readonly property string visualizationHighColor: themePreferencesBridge ? themePreferencesBridge.highColor : "#f472b6"
    property int selectedThemeIndex: themePreferencesBridge ? themePreferencesBridge.themeIndex : 1
    property string selectedTheme: themeNames[selectedThemeIndex]
    readonly property color activeBg: themeBackgrounds[selectedThemeIndex]
    readonly property color activeRail: themeRails[selectedThemeIndex]
    readonly property color activeSurface: themeSurfaces[selectedThemeIndex]
    readonly property color activeSurfaceRaised: themeSurfaceRaised[selectedThemeIndex]
    readonly property color activeSelected: themeSelected[selectedThemeIndex]
    readonly property color activeBorder: themeBorders[selectedThemeIndex]
    readonly property color activeFg: themeForegrounds[selectedThemeIndex]
    readonly property color activeMuted: themeMutedForegrounds[selectedThemeIndex]
    readonly property color activeAccent: themeAccentColors[selectedThemeIndex]
    readonly property color activeAccentText: themeAccentTexts[selectedThemeIndex]
    readonly property color activeCyan: themeTokens.themeCyans[selectedThemeIndex]
    readonly property color activePink: themeTokens.themePinks[selectedThemeIndex]
    readonly property color activeViolet: themeTokens.themeViolets[selectedThemeIndex]
    readonly property color activeGold: themeTokens.themeGolds[selectedThemeIndex]

    property var metadataBridge: metadata
    property var djBridgeBridge: typeof djBridge !== "undefined" ? djBridge : null
    property var playbackBridge: typeof playbackSession !== "undefined" ? playbackSession : null
    property bool trackDetailOpen: false
    property string librarySortField: "name"
    property int trackCacheVersion: 0
    property var liveBridge: livePresentation
    property var analysisJobBridge: typeof analysisJob !== "undefined" ? analysisJob : null
    property var analysisPresentationBridge: typeof analysisPresentation !== "undefined" ? analysisPresentation : null
    property var captureMonitorBridge: typeof captureMonitor !== "undefined" ? captureMonitor : null
    property var endpointSelectionBridge: typeof endpointSelection !== "undefined" ? endpointSelection : null
    property var themePreferencesBridge: typeof themePreferences !== "undefined" ? themePreferences : null
    property var overlayBridge: typeof overlayController !== "undefined" ? overlayController : (typeof macOverlayController !== "undefined" ? macOverlayController : null)
    property var trayBridge: typeof trayController !== "undefined" ? trayController : null
    property var storageRecoveryBridge: typeof storageRecovery !== "undefined" ? storageRecovery : null
    property var libraryCatalogBridge: typeof libraryCatalog !== "undefined" ? libraryCatalog : null
    property var libraryPreferencesBridge: typeof libraryPreferences !== "undefined" ? libraryPreferences : null
    property var visualizationPresentationBridge: typeof visualizationPresentation !== "undefined" ? visualizationPresentation : null
    property var trackVisualizationPresentationBridge: typeof trackVisualizationPresentation !== "undefined" ? trackVisualizationPresentation : null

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
        && (cacheMode.text === "offline" || cacheMode.text === "live")
    readonly property int recursiveAudioResultCount: {
        let count = 0
        for (let i = 0; i < recursiveCatalogRows.length; ++i)
            if (recursiveCatalogRows[i].audio) ++count
        return count
    }

    onBrowseFolderChanged: refreshCatalog()
    onClosing: function(close) {
        if (window.trayBridge && window.trayBridge.shouldHideOnClose()) {
            close.accepted = false
            window.trayBridge.hideMainWindowToTray()
            return
        }
        window.overlayWasVisibleBeforeAvailabilityLoss = false
        window.overlayDisplayRecoveryPending = false
        if (overlayBridge) overlayBridge.hideOverlay()
        if (window.trayBridge) window.trayBridge.requestQuit()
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
    readonly property var urlToLocalPath: (u) => libraryHelpers.urlToLocalPath(u)
    readonly property var localFolderUrl: (path) => libraryHelpers.localFolderUrl(path)
    readonly property var configuredLibraryFolders: () => libraryHelpers.configuredLibraryFolders()
    readonly property var refreshCatalog: () => libraryHelpers.refreshCatalog()
    readonly property var scanConfiguredLibraryFolders: () => libraryHelpers.scanConfiguredLibraryFolders()
    readonly property var startAddFolderScan: () => libraryHelpers.startAddFolderScan()
    readonly property var finishAddFolderScan: () => libraryHelpers.finishAddFolderScan()
    readonly property var resetLibraryBrowserSelection: (message) => libraryHelpers.resetLibraryBrowserSelection(message)
    readonly property var returnFromRecursiveResults: () => libraryHelpers.returnFromRecursiveResults()
    function returnLibraryFromRecursiveShortcut() { navigation.currentIndex = 0; window.returnFromRecursiveResults() }
    readonly property var navigateLibraryParentFolder: () => libraryHelpers.navigateLibraryParentFolder()
    function openLibraryFolderChooser() { window.announceVisualizationRecovery("Add a Library folder dialog opened."); dialogs.folderPicker.open(); libraryPage.chooseFolder.forceActiveFocus() }
    function handleLibraryFolderChooserRejected() { window.announceVisualizationRecovery("Library folder selection canceled; the current folder remains open."); libraryPage.chooseFolder.forceActiveFocus() }
    function toggleLibrarySort(target) {
        navigation.currentIndex = 0
        window.sortDescending = !window.sortDescending
        browser.currentIndex = -1
        window.announceVisualizationRecovery("Library sorted by file name in " + (window.sortDescending ? "descending" : "ascending") + " order.")
        target.forceActiveFocus()
    }
    function focusLibrarySortControl() { navigation.currentIndex = 0; libraryPage.sortOrder.forceActiveFocus(); window.announceVisualizationRecovery("Library sort control focused; activate to reverse name order.") }
    function clearLibraryFilter(target) { search.text = ""; target.forceActiveFocus(); window.announceVisualizationRecovery("Library filter cleared; " + files.count + " folder entries are visible.") }
    function clearLibrarySelectionAndFilter(target) { window.clearSelectedAudio(); search.text = ""; browser.currentIndex = -1; target.forceActiveFocus(); window.announceVisualizationRecovery("Library selection and filter cleared; all folder entries are visible.") }
    function focusLibraryFilter(message) { search.forceActiveFocus(); search.selectAll(); window.announceVisualizationRecovery(message === undefined ? "Library filter focused." : message) }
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
    function activateLibraryFocusedEntry() { window.activateEntry(browser.currentIndex); window.announceVisualizationRecovery("Activated the focused Library entry."); browser.forceActiveFocus() }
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
    readonly property var playSelectedLibraryTrack: () => libraryHelpers.playSelectedLibraryTrack()
    readonly property var reopenSelectedLibraryTrack: () => libraryHelpers.reopenSelectedLibraryTrack()
    readonly property var activateEntry: (index) => libraryHelpers.activateEntry(index)
    readonly property var clearSelectedAudio: () => libraryHelpers.clearSelectedAudio()
    readonly property var clearVisualizationForCaptureState: (reason) => libraryHelpers.clearVisualizationForCaptureState(reason)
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
    readonly property var retryVisualizationAnalysis: () => libraryHelpers.retryVisualizationAnalysis()
    function clearVisualizationPositionAndFocus() { const c = djPage.visualizationPanel.visualizationCanvas; c.selectedPosition = -1; c.selectedSpectrumBin = -1; c.requestPaint(); c.forceActiveFocus() }
    readonly property var visualizationPositionToFrame: (position, durationFrames) => libraryHelpers.visualizationPositionToFrame(position, durationFrames)
    readonly property var seekPlaybackToVisualizationPosition: (position, durationFrames) => libraryHelpers.seekPlaybackToVisualizationPosition(position, durationFrames)
    readonly property var stopPlaybackWithRecovery: (message) => libraryHelpers.stopPlaybackWithRecovery(message)
    readonly property var togglePlaybackPause: () => libraryHelpers.togglePlaybackPause()
    readonly property var refreshPlaybackOutputs: () => libraryHelpers.refreshPlaybackOutputs()
    readonly property var playbackDeviceIdAt: (index, label) => libraryHelpers.playbackDeviceIdAt(index, label)
    readonly property var startNativePlaybackOutput: () => libraryHelpers.startNativePlaybackOutput()
    readonly property var reopenSelectedPlayback: () => libraryHelpers.reopenSelectedPlayback()
    readonly property var retryNativePlaybackOutput: () => libraryHelpers.retryNativePlaybackOutput()
    readonly property var syncVisualizationSelectionFromPlayback: (frame, durationFrames) => libraryHelpers.syncVisualizationSelectionFromPlayback(frame, durationFrames)

    // --- Overlay helpers ---
    readonly property var transitionCaptureEvidence: (stale, message, focusTarget) => overlayHelpers.transitionCaptureEvidence(stale, message, focusTarget)
    readonly property var focusOverlayAvailabilityRecovery: (message, target) => overlayHelpers.focusOverlayAvailabilityRecovery(message, target)
    readonly property var focusOverlayBridgeSettingsFailure: (message, target) => overlayHelpers.focusOverlayBridgeSettingsFailure(message, target)
    readonly property var focusOverlayRestoredState: (message, target) => overlayHelpers.focusOverlayRestoredState(message, target)
    readonly property var focusOverlayHiddenState: (message, target) => overlayHelpers.focusOverlayHiddenState(message, target)
    readonly property var focusOverlayRestoreFailure: (message, target) => overlayHelpers.focusOverlayRestoreFailure(message, target)
    readonly property var focusOverlayUnlockState: (message, target) => overlayHelpers.focusOverlayUnlockState(message, target)
    readonly property var focusOverlaySettingsRecoveryFailure: (message, target) => overlayHelpers.focusOverlaySettingsRecoveryFailure(message, target)
    readonly property var focusOverlayAttachFailure: (message) => overlayHelpers.focusOverlayAttachFailure(message)
    readonly property var focusOverlayCaptureStartupFailure: () => overlayHelpers.focusOverlayCaptureStartupFailure()
    readonly property var focusOverlayRecoveryAction: (message) => overlayHelpers.focusOverlayRecoveryAction(message)
    readonly property var restoreOverlayDisplaySelectionFromBridge: () => overlayHelpers.restoreOverlayDisplaySelectionFromBridge()
    readonly property var restoreOverlayVisualStateFromBridge: () => overlayHelpers.restoreOverlayVisualStateFromBridge()
    readonly property var syncOverlaySizePreferenceFromGeometry: (geometry) => overlayHelpers.syncOverlaySizePreferenceFromGeometry(geometry)
    readonly property var syncOverlayGeometryStateFromBridge: () => overlayHelpers.syncOverlayGeometryStateFromBridge()
    readonly property var syncOverlaySettingsStateFromBridge: () => overlayHelpers.syncOverlaySettingsStateFromBridge()
    readonly property var syncOverlaySettingsFromBridge: () => overlayHelpers.syncOverlaySettingsFromBridge()
    readonly property var reapplyOverlayVisualState: () => overlayHelpers.restoreOverlayVisualStateFromBridge()
    readonly property var markOverlayRecoveryStale: (reason) => overlayHelpers.markOverlayRecoveryStale(reason)
    readonly property var restoreOverlayFallbackControls: (reason) => overlayHelpers.restoreOverlayFallbackControls(reason)
    readonly property var showOverlayAndHideControls: () => overlayHelpers.showOverlayAndHideControls()
    readonly property var unlockOverlayAndRestoreFocus: () => overlayHelpers.unlockOverlayAndRestoreFocus()
    readonly property var reapplyOverlaySettingsAndRestore: () => overlayHelpers.reapplyOverlaySettingsAndRestore()
    readonly property var focusOverlayReapplyShortcut: () => overlayHelpers.focusOverlayReapplyShortcut()
    readonly property var handleOverlayReapplyAction: () => overlayHelpers.handleOverlayReapplyButtonAction()
    readonly property var handleOverlayReapplyButtonAction: () => overlayHelpers.handleOverlayReapplyButtonAction()
    readonly property var handleOverlayUnlockAction: () => overlayHelpers.handleOverlayUnlockAction()
    readonly property var focusOverlaySummaryReviewShortcut: () => overlayHelpers.focusOverlaySummaryReviewShortcut()
    readonly property var focusOverlayUnlockShortcut: () => overlayHelpers.focusOverlayUnlockShortcut()
    readonly property var focusOverlayShowShortcut: () => overlayHelpers.focusOverlayShowShortcut()
    readonly property var focusOverlayHideShortcut: () => overlayHelpers.focusOverlayHideShortcut()
    readonly property var focusOverlaySizeShortcut: () => overlayHelpers.focusOverlaySizeShortcut()
    readonly property var focusOverlayClickThroughShortcut: () => overlayHelpers.focusOverlayClickThroughShortcut()
    readonly property var focusOverlayOpacityShortcut: () => overlayHelpers.focusOverlayOpacityShortcut()
    readonly property var handleOverlayOpacityResetResult: (applied, resetOpacity) => overlayHelpers.handleOverlayOpacityResetResult(applied, resetOpacity)
    readonly property var handleOverlayOpacityResetAction: (resetOpacity) => overlayHelpers.handleOverlayOpacityResetAction(resetOpacity)
    readonly property var handleOverlaySizeShortcut: () => overlayHelpers.handleOverlaySizeShortcut()
    readonly property var openOverlayCalibration: () => overlayHelpers.openOverlayCalibration()
    readonly property var rollbackOverlayCalibration: () => overlayHelpers.rollbackOverlayCalibration()
    readonly property var saveOverlayCalibration: () => overlayHelpers.saveOverlayCalibration()
    readonly property var focusOverlayOpacityEditRecovery: (message) => overlayHelpers.focusOverlayOpacityEditRecovery(message)
    readonly property var focusOverlayDisplaySelectionRecovery: (message) => overlayHelpers.focusOverlayDisplaySelectionRecovery(message)
    readonly property var focusOverlayDisplayRecoveryFailure: (message, target) => overlayHelpers.focusOverlayDisplayRecoveryFailure(message, target)
    readonly property var focusOverlaySizeRecovery: (message) => overlayHelpers.focusOverlaySizeRecovery(message)
    readonly property var handleOverlayClickThroughButtonAction: (requestedClickThrough) => overlayHelpers.handleOverlayClickThroughButtonAction(requestedClickThrough)
    readonly property var handleOverlayClickThroughShortcutAction: () => overlayHelpers.handleOverlayClickThroughShortcutAction()
    readonly property var handleOverlayClickThroughShortcut: () => overlayHelpers.handleOverlayClickThroughShortcutAction()
    readonly property var handleOverlayRetryShortcutAction: () => overlayHelpers.handleOverlayRetryShortcutAction()
    readonly property var handleOverlayRetryShortcut: () => overlayHelpers.handleOverlayRetryShortcutAction()
    readonly property var handleOverlayRetryAction: () => overlayHelpers.handleOverlayRetryAction()
    readonly property var handleOverlayRetryButtonAction: () => overlayHelpers.handleOverlayRetryButtonAction()
    readonly property var handleOverlayShowButtonAction: () => overlayHelpers.handleOverlayShowButtonAction()
    readonly property var handleOverlayShowAction: () => overlayHelpers.handleOverlayShowAction()
    readonly property var focusOverlayDisplayShortcut: () => overlayHelpers.focusOverlayDisplayShortcut()
    readonly property var focusOverlayRetryShortcut: () => overlayHelpers.focusOverlayRetryShortcut()
    readonly property var handleOverlayResumeShortcut: () => overlayHelpers.handleOverlayResumeShortcut()
    readonly property var handleOverlayResumeRecoveryAction: () => overlayHelpers.handleOverlayResumeRecoveryAction()
    readonly property var handleOverlayClearSafeModeShortcut: () => overlayHelpers.handleOverlayClearSafeModeShortcut()
    readonly property var handleOverlayClearSafeModeAction: () => overlayHelpers.handleOverlayClearSafeModeAction()
    readonly property var handleOverlayStopShortcut: () => overlayHelpers.handleOverlayStopShortcut()
    readonly property var handleOverlayStopRecoveryAction: () => overlayHelpers.handleOverlayStopRecoveryAction()
    readonly property var handleOverlayPausedPageShortcut: () => overlayHelpers.focusOverlayRecoveryAction("Paused overlay recovery page opened; Resume recovery is ready. Live evidence remains stale until fresh capture arrives.")
    readonly property var handleOverlayPausedFocusShortcut: () => overlayHelpers.focusOverlayRecoveryAction("Paused overlay recovery; Resume recovery focused. Live evidence remains stale until fresh capture arrives.")
    readonly property var handleOverlayHideToggleShortcut: () => overlayHelpers.handleOverlayHideToggleShortcut()
    readonly property var handleOverlayRestoreAction: () => overlayHelpers.handleOverlayRestoreButtonAction()
    readonly property var handleOverlayRestoreButtonAction: () => overlayHelpers.handleOverlayRestoreButtonAction()
    readonly property var handleOverlayHideAction: () => overlayHelpers.handleOverlayHideAction()
    readonly property var recoverOverlayAfterDisplayChange: () => overlayHelpers.recoverOverlayAfterDisplayChange()
    readonly property var forgetUnavailableOverlayDisplay: () => overlayHelpers.forgetUnavailableOverlayDisplay()
    readonly property var persistOverlayDisplaySelection: (index, name) => overlayHelpers.persistOverlayDisplaySelection(index, name)
    readonly property var hideOverlayAndRestoreControls: () => overlayHelpers.hideOverlayAndRestoreControls()
    readonly property var focusOverlayRecoveryPauseState: (message, target) => overlayHelpers.focusOverlayRecoveryPauseState(message, target)
    readonly property var resetOverlayRecoveryAttempts: () => overlayHelpers.resetOverlayRecoveryAttempts()
    readonly property var stopOverlayRecoveryAttempts: () => overlayHelpers.stopOverlayRecoveryAttempts()
    readonly property var focusOverlayPulseStatus: () => overlayHelpers.focusOverlayPulseStatus()
    readonly property var focusOverlayNoDisplayRecovery: () => overlayHelpers.focusOverlayNoDisplayRecovery()
    readonly property var handleOverlayInteractionStateChanged: () => overlayHelpers.handleOverlayInteractionStateChanged()
    readonly property var handleOverlayOpacityChanged: () => overlayHelpers.handleOverlayOpacityChanged()
    readonly property var handleOverlaySizeChangeResult: (resized, nextIndex) => overlayHelpers.handleOverlaySizeChangeResult(resized, nextIndex)
    readonly property var handleOverlayGeometryRecovery: () => overlayHelpers.handleOverlayGeometryRecovery()
    readonly property var focusOverlayDisplayLoss: () => overlayHelpers.focusOverlayDisplayLoss()
    readonly property var announceOverlayGeometryState: () => overlayHelpers.announceOverlayGeometryState()
    readonly property var focusOverlayGeometrySyncFailure: () => overlayHelpers.focusOverlayGeometrySyncFailure()
    readonly property var focusOverlayDisplaySelectionRequired: () => overlayHelpers.focusOverlayDisplaySelectionRequired()
    function handleOverlayWindowClosing(closeRequest) { closeRequest.accepted = false; window.hideOverlayAndRestoreControls() }
    function quitApplication() {
        window.overlayWasVisibleBeforeAvailabilityLoss = false
        window.overlayDisplayRecoveryPending = false
        window.overlayHiddenByUser = false
        if (window.overlayBridge) window.overlayBridge.hideOverlay()
        window.announceCaptureRecoveryState("Beatglass is quitting; overlay hidden and persisted settings retained.")
        if (window.trayBridge) window.trayBridge.requestQuit()
        else Qt.quit()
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
                const activeOutcomeKey = status
                if (window.activeAnalysisOutcomeAnnouncementKey === activeOutcomeKey) return
                window.activeAnalysisOutcomeAnnouncementKey = activeOutcomeKey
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
        ignoreUnknownSignals: true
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
        ignoreUnknownSignals: true
        function onChanged() { window.handleOverlayEndpointChanged() }
    }

    Connections {
        target: window.captureMonitorBridge
        ignoreUnknownSignals: true
        function onChanged() { window.handleCaptureMonitorStatusChanged() }
    }

    Connections {
        target: window.metadataBridge
        ignoreUnknownSignals: true
        function onStatusChanged(text) { window.metadataStatus = text }
    }

    Connections {
        target: window.trayBridge
        ignoreUnknownSignals: true
        function onOverlayShowRequested() {
            if (window.overlayHiddenByUser)
                window.handleOverlayRestoreButtonAction()
            else
                window.handleOverlayShowButtonAction()
        }
        function onOverlayHideRequested() {
            window.hideOverlayAndRestoreControls()
        }
        function onTrayLostRestoredMainWindow() {
            window.announceCaptureRecoveryState("System tray became unavailable; restored the Beatglass window so controls remain accessible.")
        }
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
                // focusOverlayAvailabilityRecovery appends "Live evidence is stale until fresh capture arrives."
                window.focusOverlayAvailabilityRecovery("DJ overlay unavailable; output monitoring remains unavailable until the display recovers.", retryOverlay)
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
                    window.focusOverlayBridgeSettingsFailure("Overlay bridge recovered, but settings remain unavailable; control-window fallback remains active.", retryOverlay)
                } else if (window.overlayDisplaySelectionRequired) {
                    window.focusOverlayAvailabilityRecovery("DJ overlay recovered; choose a display to re-enable overlay actions.", overlayDisplay)
                } else {
                    window.overlayDisplayRecoveryPending = false
                    if (window.overlayWasVisibleBeforeAvailabilityLoss) {
                        window.overlayWasVisibleBeforeAvailabilityLoss = false
                        if (!window.overlayRecoveryPausedByUser) window.recoverOverlayAfterDisplayChange()
                    }
                    window.focusOverlayRestoredState("DJ overlay recovered; Show, Restore, and Reapply actions are available.", overlaySettingsRetentionReviewAction)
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
                        window.focusOverlayAvailabilityRecovery("DJ overlay display restored; recovery remains paused until Resume recovery is chosen.", resumeOverlayRecovery)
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

    OverlayHelpers {
        id: overlayHelpers
        window: appRoot
    }

    LibraryHelpers {
        id: libraryHelpers
        window: appRoot
    }

    AppShortcuts {
        id: shortcuts
        window: appRoot
    }

    DjOverlayWindow {
        id: djOverlay
        window: appRoot
    }

    AppDialogs {
        id: dialogs
        window: appRoot
    }

    // --- Main window chrome & pages ---
    background: Rectangle {
        color: window.themeBackgrounds[window.selectedThemeIndex]
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        AppHeader {
            id: appHeader
            window: appRoot
            Layout.fillHeight: true
            Layout.preferredWidth: window.compactWindow ? 62 : 210
        }

        StackLayout {
            objectName: "workspacePages"
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: appHeader.navigation.currentIndex

            LibraryPage {
                id: libraryPage
                window: appRoot
                files: files
            }

            DjPage {
                id: djPage
                window: appRoot
            }

            SettingsPage {
                id: settingsPage
                window: appRoot
            }
        }
    }
}
