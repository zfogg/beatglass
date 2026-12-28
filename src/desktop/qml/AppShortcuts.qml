import QtQuick

Item {
    id: root
    required property var window
    readonly property var navigation: window ? window.navigation : null
    readonly property var folderPicker: window && window.dialogs ? window.dialogs.folderPicker : null
    readonly property var files: window ? window.files : null
    readonly property var playbackSampleRate: window && window.libraryPage && window.libraryPage.playbackCard ? window.libraryPage.playbackCard.playbackSampleRate : null
    readonly property var addFolderRecursively: window && window.libraryPage ? window.libraryPage.addFolderRecursively : null
    readonly property var persistedRecoveryRuns: window && window.libraryPage ? window.libraryPage.persistedRecoveryRuns : null
    readonly property var retryPersistedRecovery: window && window.libraryPage ? window.libraryPage.retryPersistedRecovery : null
    readonly property var discardPersistedRecoveryButton: window && window.libraryPage ? window.libraryPage.discardPersistedRecoveryButton : null
    visible: false

    Shortcut {
        objectName: "libraryFilterFocusShortcut"
        sequence: "Ctrl+L"
        context: Qt.ApplicationShortcut
        onActivated: window.focusLibraryFilter()
    }
    Shortcut {
        objectName: "libraryRecursiveCatalogShortcut"
        sequence: "Ctrl+Alt+R"
        context: Qt.ApplicationShortcut
        enabled: window.browseFolder.toString() !== "" && !window.recursiveCatalogActive
        onActivated: window.requestLibraryRecursiveCatalog()
    }
    Shortcut {
        objectName: "libraryRefreshShortcut"
        sequence: "Ctrl+R"
        context: Qt.ApplicationShortcut
        enabled: window.browseFolder.toString() !== ""
        onActivated: { files.refresh(); window.refreshCatalog(); window.resetLibraryBrowserSelection("Folder contents refreshed from the keyboard; entry selection cleared.") }
    }
    Shortcut {
        objectName: "libraryParentFolderShortcut"
        sequence: "Ctrl+Alt+Up"
        context: Qt.ApplicationShortcut
        enabled: window.browseFolder.toString() !== "" && files.parentFolder.toString() !== ""
        onActivated: window.navigateLibraryParentFolder()
    }
    Shortcut {
        objectName: "libraryChooseFolderShortcut"
        sequence: "Ctrl+Alt+F"
        context: Qt.ApplicationShortcut
        onActivated: { navigation.currentIndex = 0; folderPicker.open() }
    }
    Shortcut {
        objectName: "librarySortShortcut"
        sequence: "Ctrl+Alt+S"
        context: Qt.ApplicationShortcut
        onActivated: window.toggleLibrarySort(window.libraryPage.sortOrder)
    }
    Shortcut {
        objectName: "librarySortFocusShortcut"
        sequence: "Ctrl+Alt+Shift+O"
        context: Qt.ApplicationShortcut
        onActivated: window.focusLibrarySortControl()
    }
    Shortcut {
        objectName: "libraryMetadataFocusShortcut"
        sequence: "Ctrl+Alt+Shift+M"
        context: Qt.ApplicationShortcut
        enabled: window.selectedAudioUrl.toString() !== ""
        onActivated: window.focusLibraryMetadataStatus()
    }
    Shortcut {
        objectName: "libraryActivateEntryShortcut"
        sequence: "Ctrl+Alt+Enter"
        context: Qt.ApplicationShortcut
        enabled: !window.recursiveCatalogActive && window.libraryPage.browser.currentIndex >= 0
        onActivated: window.activateLibraryFocusedEntry()
    }
    Shortcut {
        objectName: "playbackSeekBackShortcut"
        sequence: "Alt+Left"
        context: Qt.ApplicationShortcut
        enabled: window.playbackBridge !== null && window.playbackBridge.state !== "Stopped" && window.playbackMatchesSelection
        onActivated: {
            window.playbackBridge.seek(Math.max(0, window.playbackBridge.currentFrame - 5 * playbackSampleRate.value), window.playbackBridge.epoch + 1)
            window.announceCaptureRecoveryState("Playback sought backward five seconds from the keyboard.")
        }
    }
    Shortcut {
        objectName: "playbackSeekForwardShortcut"
        sequence: "Alt+Right"
        context: Qt.ApplicationShortcut
        enabled: window.playbackBridge !== null && window.playbackBridge.state !== "Stopped" && window.playbackMatchesSelection
        onActivated: {
            window.playbackBridge.seek(window.playbackBridge.currentFrame + 5 * playbackSampleRate.value, window.playbackBridge.epoch + 1)
            window.announceCaptureRecoveryState("Playback sought forward five seconds from the keyboard.")
        }
    }
    Shortcut {
        objectName: "overlayEscapeShortcut"
        sequence: "Escape"
        context: Qt.ApplicationShortcut
        onActivated: if (window.overlayBridge && window.overlayBridge.clickThrough)
                         window.unlockOverlayAndRestoreFocus()
    }
    Shortcut {
        objectName: "overlayRestoreFocusShortcut"
        sequence: "Ctrl+Alt+Shift+W"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge && window.overlayBridge.available
            && window.overlayBridge.screenNames.length > 0
            && !window.overlayDisplaySelectionRequired
        onActivated: {
            window.navigation.currentIndex = 1
            window.show()
            window.raise()
            window.requestActivate()
            window.djPage.restoreOverlay.forceActiveFocus()
            window.announceCaptureRecoveryState("Restore overlay control focused.")
        }
    }
    Shortcut {
        objectName: "overlayPulseStatusFocusShortcut"
        sequence: "Ctrl+Alt+Shift+B"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge !== null
        onActivated: window.focusOverlayPulseStatus()
    }
    Shortcut {
        objectName: "overlayRetryFocusShortcut"
        sequence: "Ctrl+Alt+Shift+Y"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge && !window.overlayBridge.available
            && window.overlayBridge.screenNames.length > 0
        onActivated: window.focusOverlayRetryShortcut()
    }
    Shortcut {
        objectName: "overlayReapplyFocusShortcut"
        sequence: "Ctrl+Alt+Shift+O"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge && window.overlayBridge.available
            && window.overlayBridge.screenNames.length > 0
            && !window.overlayDisplaySelectionRequired
        onActivated: {
            window.navigation.currentIndex = 1
            window.show()
            window.raise()
            window.requestActivate()
            window.djPage.overlaySettingsRetentionReviewAction.forceActiveFocus()
            window.announceCaptureRecoveryState("Reapply saved settings control focused.")
        }
    }
    Shortcut {
        objectName: "overlayRetentionFocusShortcut"
        sequence: "Ctrl+Alt+Shift+S"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge !== null
        onActivated: {
            window.navigation.currentIndex = 1
            window.show()
            window.raise()
            window.requestActivate()
            window.djPage.overlaySettingsRetentionReviewAction.forceActiveFocus()
            window.announceCaptureRecoveryState("Retained overlay settings review control focused.")
        }
    }
    Shortcut {
        objectName: "overlayUnlockFocusShortcut"
        sequence: "Ctrl+Alt+U"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge && window.overlayBridge.clickThrough
        onActivated: window.focusOverlayUnlockShortcut()
    }
    Shortcut {
        objectName: "overlaySummaryReviewShortcut"
        sequence: "Ctrl+Alt+Shift+M"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge !== null
        onActivated: window.focusOverlaySummaryReviewShortcut()
    }
    Shortcut {
        objectName: "overlayHideFocusShortcut"
        sequence: "Ctrl+Alt+J"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge && window.overlayBridge.available
        onActivated: window.focusOverlayHideShortcut()
    }
    Shortcut {
        objectName: "overlayShowFocusShortcut"
        sequence: "Ctrl+Alt+W"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge && window.overlayBridge.available
            && window.overlayBridge.screenNames.length > 0
            && !window.overlayDisplaySelectionRequired
        onActivated: window.focusOverlayShowShortcut()
    }
    Shortcut {
        objectName: "overlaySizeFocusShortcut"
        sequence: "Ctrl+Alt+Z"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge && window.overlayBridge.available
            && window.overlayBridge.screenNames.length > 0
            && !window.overlayDisplaySelectionRequired
        onActivated: window.focusOverlaySizeShortcut()
    }
    Shortcut {
        objectName: "overlayClickThroughFocusShortcut"
        sequence: "Ctrl+Alt+K"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge && window.overlayBridge.available
            && window.overlayBridge.screenNames.length > 0
            && !window.overlayDisplaySelectionRequired
        onActivated: window.focusOverlayClickThroughShortcut()
    }
    Shortcut {
        objectName: "overlayOpacityFocusShortcut"
        sequence: "Ctrl+Alt+L"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge && window.overlayBridge.available
            && window.overlayBridge.screenNames.length > 0
            && !window.overlayDisplaySelectionRequired
        onActivated: window.focusOverlayOpacityShortcut()
    }
    Shortcut {
        objectName: "overlayClickThroughShortcut"
        sequence: "Ctrl+Alt+I"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge && window.overlayBridge.available
            && window.overlayBridge.screenNames.length > 0
            && !window.overlayDisplaySelectionRequired
        onActivated: window.handleOverlayClickThroughShortcut()
    }
    Shortcut {
        objectName: "overlayRetryShortcut"
        sequence: "Ctrl+Alt+Y"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge && !window.overlayBridge.available
            && window.overlayBridge.screenNames.length > 0
            && !window.overlayDisplaySelectionRequired
        onActivated: window.handleOverlayRetryShortcut()
    }
    Shortcut {
        objectName: "overlayClearSafeModeShortcut"
        sequence: "Ctrl+Alt+Shift+C"
        context: Qt.ApplicationShortcut
        enabled: window.overlayRecoveryAttemptCount >= window.overlayRecoveryAttemptLimit
        onActivated: window.handleOverlayClearSafeModeShortcut()
    }
    Shortcut {
        objectName: "overlayStopRecoveryShortcut"
        sequence: "Ctrl+Alt+Shift+X"
        context: Qt.ApplicationShortcut
        enabled: window.overlayRecoveryAttemptCount > 0 && window.overlayRecoveryAttemptCount < window.overlayRecoveryAttemptLimit
        onActivated: window.handleOverlayStopShortcut()
    }
    Shortcut {
        objectName: "overlayResumeRecoveryShortcut"
        sequence: "Ctrl+Alt+Shift+R"
        context: Qt.ApplicationShortcut
        enabled: window.overlayRecoveryPausedByUser && window.overlayBridge
            && window.overlayBridge.screenNames.length > 0
        onActivated: window.handleOverlayResumeShortcut()
    }
    Shortcut {
        objectName: "overlayPausedRecoveryFocusShortcut"
        sequence: "Escape"
        context: Qt.ApplicationShortcut
        enabled: window.overlayRecoveryPausedByUser && (!window.overlayBridge || !window.overlayBridge.clickThrough)
        onActivated: window.handleOverlayPausedFocusShortcut()
    }
    Shortcut {
        objectName: "overlayPausedRecoveryPageShortcut"
        sequence: "Ctrl+Alt+Shift+Pause"
        context: Qt.ApplicationShortcut
        enabled: window.overlayRecoveryPausedByUser
        onActivated: window.handleOverlayPausedPageShortcut()
    }
    Shortcut {
        objectName: "overlayDisplayFocusShortcut"
        sequence: "Ctrl+Alt+D"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge && window.overlayBridge.screenNames.length > 0
        onActivated: window.focusOverlayDisplayShortcut()
    }
    Shortcut {
        objectName: "overlayReapplyShortcut"
        sequence: "Ctrl+Alt+Shift+A"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge && window.overlayBridge.available
            && window.overlayBridge.screenNames.length > 0
            && !window.overlayDisplaySelectionRequired
        onActivated: window.focusOverlayReapplyShortcut()
    }
    Shortcut {
        objectName: "overlayHideShortcut"
        sequence: "Ctrl+Alt+H"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge && window.overlayBridge.available
            && window.overlayBridge.screenNames.length > 0
            && !window.overlayDisplaySelectionRequired
        onActivated: window.handleOverlayHideToggleShortcut()
    }
    Shortcut {
        objectName: "overlayOpacityResetShortcut"
        sequence: "Ctrl+Alt+Shift+O"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge && window.overlayBridge.available
            && window.overlayBridge.screenNames.length > 0
            && !window.overlayDisplaySelectionRequired
        onActivated: {
            const resetOpacity = 0.9
            window.handleOverlayOpacityResetAction(resetOpacity)
        }
    }
    Shortcut {
        objectName: "overlaySizeShortcut"
        sequence: "Ctrl+Alt+O"
        context: Qt.ApplicationShortcut
        enabled: window.overlayBridge && window.overlayBridge.available
            && window.overlayBridge.screenNames.length > 0
            && !window.overlayDisplaySelectionRequired
        onActivated: window.handleOverlaySizeShortcut()
    }
    Shortcut {
        objectName: "overlayCalibrationShortcut"
        sequence: "Ctrl+Alt+Shift+Enter"
        context: Qt.ApplicationShortcut
        onActivated: window.openOverlayCalibration()
    }
    Shortcut {
        objectName: "playbackPauseShortcut"
        sequence: "Ctrl+Alt+Space"
        context: Qt.ApplicationShortcut
        enabled: window.playbackBridge !== null
            && (window.playbackBridge.state === "Playing" || window.playbackBridge.state === "Paused")
        onActivated: window.togglePlaybackPause()
    }
    Shortcut {
        objectName: "visualizationResumeShortcut"
        sequence: "Ctrl+Alt+R"
        context: Qt.ApplicationShortcut
        enabled: window.playbackBridge !== null && window.playbackBridge.state === "Paused"
        onActivated: {
            const resumed = window.playbackBridge.resume()
            window.announceVisualizationRecovery(resumed
                ? "Playback resumed from keyboard shortcut; accepted snapshot retained."
                : "Playback resume from keyboard shortcut failed; accepted snapshot retained.")
        }
    }
    Shortcut {
        objectName: "analysisCancelShortcut"
        sequence: "Ctrl+Alt+C"
        context: Qt.ApplicationShortcut
        enabled: window.analysisJobBridge !== null && window.analysisJobBridge.canCancel
        onActivated: {
            window.analysisJobBridge.cancel()
            window.announceVisualizationRecovery("Analysis cancelled from the keyboard; waiting for a replacement accepted snapshot.")
        }
    }
    Shortcut {
        objectName: "analysisRetryShortcut"
        sequence: "Ctrl+Alt+Y"
        context: Qt.ApplicationShortcut
        enabled: window.analysisJobBridge !== null && window.analysisJobBridge.canRetry
        onActivated: window.retryVisualizationAnalysis()
    }
    Shortcut {
        objectName: "analysisDiscardShortcut"
        sequence: "Ctrl+Alt+D"
        context: Qt.ApplicationShortcut
        enabled: window.analysisJobBridge !== null && window.analysisJobBridge.canRetry
        onActivated: {
            window.analysisJobBridge.discard()
            window.announceVisualizationRecovery("Analysis recovery discarded from the keyboard; focus remains on recovery controls.")
        }
    }
    Shortcut {
        objectName: "analysisBatchRetryShortcut"
        sequence: "Ctrl+Alt+B"
        context: Qt.ApplicationShortcut
        enabled: window.analysisJobBridge !== null
            && window.analysisJobBridge.retryBatch !== undefined
            && window.analysisJobBridge.batchAcceptedCount > 0
            && (window.analysisJobBridge.status === "Failed" || window.analysisJobBridge.status === "Cancelled")
        onActivated: {
            const retried = window.analysisJobBridge.retryBatch()
            window.announceVisualizationRecovery(retried
                ? "Analysis batch retry queued from the keyboard."
                : "Analysis batch retry was rejected; no replacement work was queued.")
        }
    }
    Shortcut {
        objectName: "analysisBatchCancelShortcut"
        sequence: "Ctrl+Alt+K"
        context: Qt.ApplicationShortcut
        enabled: window.analysisJobBridge !== null
            && window.analysisJobBridge.cancelBatch !== undefined
            && window.analysisJobBridge.batchAcceptedCount > 0
            && (window.analysisJobBridge.status === "Queued" || window.analysisJobBridge.status === "Running")
        onActivated: {
            window.analysisJobBridge.cancelBatch()
            window.announceVisualizationRecovery("Analysis batch cancelled from the keyboard; waiting for a replacement accepted snapshot.")
        }
    }
    Shortcut {
        objectName: "analysisBatchDiscardShortcut"
        sequence: "Ctrl+Alt+Shift+D"
        context: Qt.ApplicationShortcut
        enabled: window.analysisJobBridge !== null
            && window.analysisJobBridge.discardBatch !== undefined
            && window.analysisJobBridge.batchAcceptedCount > 0
            && (window.analysisJobBridge.status === "Failed" || window.analysisJobBridge.status === "Cancelled")
        onActivated: {
            window.analysisJobBridge.discardBatch()
            window.announceVisualizationRecovery("Analysis batch recovery discarded from the keyboard; focus remains on recovery controls.")
        }
    }
    Shortcut {
        objectName: "storageReopenShortcut"
        sequence: "Ctrl+Alt+O"
        context: Qt.ApplicationShortcut
        enabled: typeof storageRecovery !== "undefined" && storageRecovery.open !== undefined
            && (storageRecovery.status === "Storage closed" || storageRecovery.status.indexOf("Storage error:") === 0)
        onActivated: {
            storageRecovery.open()
            window.announceVisualizationRecovery("Storage reopen requested from the keyboard; persisted recovery will refresh when available.")
        }
    }
    Shortcut {
        objectName: "visualizationStopShortcut"
        sequence: "Ctrl+Alt+Shift+S"
        context: Qt.ApplicationShortcut
        enabled: window.playbackBridge !== null && window.playbackBridge.state !== "Stopped"
        onActivated: window.stopPlaybackWithRecovery("Playback stopped from keyboard shortcut; accepted snapshot cleared.")
    }
    Shortcut { objectName: "librarySearchShortcut"; sequence: "Ctrl+F"; context: Qt.ApplicationShortcut; onActivated: { window.navigation.currentIndex = 0; window.focusLibraryFilter("Library filter focused; type to filter the current folder.") } }
    Shortcut { objectName: "libraryClearFilterShortcut"; sequence: "Ctrl+Alt+Shift+Backspace"; context: Qt.ApplicationShortcut; enabled: window.libraryPage.search.text !== ""; onActivated: window.clearLibraryFilter(window.libraryPage.browser) }
    Shortcut { objectName: "libraryFolderPathFocusShortcut"; sequence: "Ctrl+Alt+Shift+I"; context: Qt.ApplicationShortcut; onActivated: window.focusLibraryFolderPath() }
    Shortcut { objectName: "libraryParentFocusShortcut"; sequence: "Ctrl+Alt+Shift+W"; context: Qt.ApplicationShortcut; enabled: window.browseFolder.toString() !== "" && window.files.parentFolder.toString() !== ""; onActivated: window.focusLibraryParentAction() }
    Shortcut { objectName: "libraryRecursiveFocusShortcut"; sequence: "Ctrl+Alt+Shift+Z"; context: Qt.ApplicationShortcut; enabled: window.browseFolder.toString() !== "" && !window.recursiveCatalogActive; onActivated: window.focusLibraryRecursiveAction() }
    Shortcut { objectName: "libraryRecursiveReturnFocusShortcut"; sequence: "Ctrl+Alt+Shift+J"; context: Qt.ApplicationShortcut; enabled: window.recursiveCatalogActive; onActivated: window.focusLibraryRecursiveReturnAction() }
    Shortcut { objectName: "libraryRecursiveAnalyzeFocusShortcut"; sequence: "Ctrl+Alt+Shift+K"; context: Qt.ApplicationShortcut; enabled: window.recursiveCatalogActive; onActivated: window.focusLibraryRecursiveAnalysisAction() }
    Shortcut { objectName: "libraryBatchStatusFocusShortcut"; sequence: "Ctrl+Alt+Shift+U"; context: Qt.ApplicationShortcut; enabled: window.analysisJobBridge !== null; onActivated: window.focusLibraryBatchStatus() }
    Shortcut { objectName: "libraryRecoveryStatusFocusShortcut"; sequence: "Ctrl+Alt+Shift+V"; context: Qt.ApplicationShortcut; enabled: typeof storageRecovery !== "undefined"; onActivated: { window.navigation.currentIndex = 0; window.libraryPage.analysisRecoveryStatus.forceActiveFocus(); window.announceVisualizationRecovery("Library analysis recovery status focused.") } }
    Shortcut { objectName: "libraryAdmissionStatusFocusShortcut"; sequence: "Ctrl+Alt+Shift+X"; context: Qt.ApplicationShortcut; enabled: window.analysisJobBridge !== null; onActivated: { window.navigation.currentIndex = 0; window.libraryPage.analysisAdmissionStatus.forceActiveFocus(); window.announceVisualizationRecovery("Library analysis admission status focused.") } }
    Shortcut { objectName: "libraryAnalysisProgressFocusShortcut"; sequence: "Ctrl+Alt+Shift+G"; context: Qt.ApplicationShortcut; enabled: window.analysisJobBridge !== null; onActivated: { window.navigation.currentIndex = 0; window.libraryPage.analysisProgress.forceActiveFocus(); window.announceVisualizationRecovery("Library analysis progress focused.") } }
    Shortcut { objectName: "libraryAnalysisSourceFocusShortcut"; sequence: "Ctrl+Alt+Shift+T"; context: Qt.ApplicationShortcut; enabled: window.analysisJobBridge !== null; onActivated: { window.navigation.currentIndex = 0; window.libraryPage.analysisSourcePath.forceActiveFocus(); window.announceVisualizationRecovery("Library analysis source path focused.") } }
    Shortcut { objectName: "libraryAnalysisFreshnessFocusShortcut"; sequence: "Ctrl+Alt+Shift+0"; context: Qt.ApplicationShortcut; enabled: window.analysisJobBridge !== null; onActivated: { window.navigation.currentIndex = 0; window.libraryPage.analysisFreshness.forceActiveFocus(); window.announceVisualizationRecovery("Library analysis freshness focused.") } }
    Shortcut { objectName: "libraryAnalysisProvenanceFocusShortcut"; sequence: "Ctrl+Alt+Shift+9"; context: Qt.ApplicationShortcut; enabled: window.analysisJobBridge !== null; onActivated: { window.navigation.currentIndex = 0; window.libraryPage.analysisProvenance.forceActiveFocus(); window.announceVisualizationRecovery("Library analysis provenance focused.") } }
    Shortcut { objectName: "libraryAnalysisUncertaintyFocusShortcut"; sequence: "Ctrl+Alt+Shift+8"; context: Qt.ApplicationShortcut; enabled: window.analysisJobBridge !== null; onActivated: { window.navigation.currentIndex = 0; window.libraryPage.analysisUncertainty.forceActiveFocus(); window.announceVisualizationRecovery("Library analysis uncertainty focused.") } }
    Shortcut { objectName: "libraryAnalysisFailureFocusShortcut"; sequence: "Ctrl+Alt+Shift+7"; context: Qt.ApplicationShortcut; enabled: window.analysisJobBridge !== null; onActivated: window.focusLibraryAnalysisFailure() }
    Shortcut { objectName: "libraryAnalysisQueueFocusShortcut"; sequence: "Ctrl+Alt+Shift+6"; context: Qt.ApplicationShortcut; enabled: window.analysisJobBridge !== null; onActivated: window.focusLibraryAnalysisQueue() }
    Shortcut { objectName: "libraryBatchProgressFocusShortcut"; sequence: "Ctrl+Alt+Shift+5"; context: Qt.ApplicationShortcut; enabled: window.analysisJobBridge !== null; onActivated: window.focusLibraryBatchProgress() }
    Shortcut { objectName: "libraryBatchResultFocusShortcut"; sequence: "Ctrl+Alt+Shift+4"; context: Qt.ApplicationShortcut; enabled: window.analysisJobBridge !== null; onActivated: window.focusLibraryBatchResult() }
    Shortcut { objectName: "libraryBatchPublicationFocusShortcut"; sequence: "Ctrl+Alt+Shift+3"; context: Qt.ApplicationShortcut; enabled: window.analysisJobBridge !== null; onActivated: window.focusLibraryBatchPublication() }
    Shortcut { objectName: "libraryBatchSourceFocusShortcut"; sequence: "Ctrl+Alt+Shift+2"; context: Qt.ApplicationShortcut; enabled: window.analysisJobBridge !== null; onActivated: window.focusLibraryBatchSource() }
    Shortcut { objectName: "libraryLatestPublishedSourceFocusShortcut"; sequence: "Ctrl+Alt+Shift+B"; context: Qt.ApplicationShortcut; enabled: window.analysisJobBridge !== null && window.analysisJobBridge.batchLastSource !== ""; onActivated: window.focusLibraryLatestPublishedSource() }
    Shortcut { objectName: "libraryRecoveryNextActionFocusShortcut"; sequence: "Ctrl+Alt+Shift+1"; context: Qt.ApplicationShortcut; enabled: typeof storageRecovery !== "undefined"; onActivated: window.focusLibraryRecoveryNextAction() }
    Shortcut { objectName: "libraryMetadataErrorFocusShortcut"; sequence: "Ctrl+Alt+Shift+F"; context: Qt.ApplicationShortcut; enabled: window.selectedAudioUrl.toString() !== "" && window.metadataStatus.indexOf("Error:") === 0; onActivated: window.focusLibraryMetadataErrorGuidance() }
    Shortcut { objectName: "libraryClearShortcut"; sequence: "Ctrl+Alt+Backspace"; context: Qt.ApplicationShortcut; enabled: window.selectedAudioUrl.toString() !== ""; onActivated: window.resetLibraryBrowserSelection("Library selection cleared; choose another source for fresh analysis.") }
    Shortcut { objectName: "libraryReopenShortcut"; sequence: "Ctrl+Alt+Shift+P"; context: Qt.ApplicationShortcut; enabled: window.selectedAudioUrl.toString() !== "" && window.playbackBridge !== null && !window.playbackMatchesSelection; onActivated: window.reopenLibrarySelectionFromShortcut() }
    Shortcut { objectName: "libraryPlayShortcut"; sequence: "Ctrl+Alt+P"; context: Qt.ApplicationShortcut; enabled: window.selectedAudioUrl.toString() !== "" && window.playbackBridge !== null; onActivated: window.playLibrarySelectionFromShortcut() }
    Shortcut { objectName: "libraryPlaybackFocusShortcut"; sequence: "Ctrl+Alt+Shift+Y"; context: Qt.ApplicationShortcut; enabled: window.selectedAudioUrl.toString() !== ""; onActivated: window.focusLibraryPlaybackAction() }
    Shortcut { objectName: "libraryRefreshFocusShortcut"; sequence: "Ctrl+Alt+Shift+Q"; context: Qt.ApplicationShortcut; enabled: window.browseFolder.toString() !== ""; onActivated: window.focusLibraryRefreshAction() }
    Shortcut { objectName: "libraryChooseFolderFocusShortcut"; sequence: "Ctrl+Alt+Shift+D"; context: Qt.ApplicationShortcut; onActivated: window.focusLibraryFolderChooser() }
    Shortcut { objectName: "libraryCatalogStatusFocusShortcut"; sequence: "Ctrl+Alt+Shift+C"; context: Qt.ApplicationShortcut; enabled: window.browseFolder.toString() !== ""; onActivated: window.focusLibraryCatalogStatus() }
    Shortcut { objectName: "librarySelectionStatusFocusShortcut"; sequence: "Ctrl+Alt+Shift+E"; context: Qt.ApplicationShortcut; onActivated: window.focusLibrarySelectionStatus() }
    Shortcut { objectName: "libraryShortcutHelpFocusShortcut"; sequence: "Ctrl+Alt+Shift+H"; context: Qt.ApplicationShortcut; onActivated: window.focusLibraryShortcutHelp() }
    Shortcut { objectName: "libraryAnalyzeShortcut"; sequence: "Ctrl+Alt+A"; context: Qt.ApplicationShortcut; enabled: window.selectedAudioUrl.toString() !== "" && window.analysisJobBridge !== null && window.analysisJobBridge.submitSelectedFile !== undefined && window.analysisJobBridge.status !== "Queued" && window.analysisJobBridge.status !== "Running"; onActivated: window.analyzeLibrarySelectionFromShortcut() }
    Shortcut { objectName: "libraryAnalysisFocusShortcut"; sequence: "Ctrl+Alt+Shift+N"; context: Qt.ApplicationShortcut; enabled: window.selectedAudioUrl.toString() !== ""; onActivated: window.focusLibraryAnalysisAction() }
    Shortcut { objectName: "libraryBrowserShortcut"; sequence: "Ctrl+Alt+L"; context: Qt.ApplicationShortcut; onActivated: window.focusLibraryResults() }
    Shortcut { objectName: "libraryResultsShortcut"; sequence: "Ctrl+Alt+Shift+L"; context: Qt.ApplicationShortcut; onActivated: window.focusLibraryResults() }
    Shortcut { objectName: "libraryRecursiveResultsFocusShortcut"; sequence: "Ctrl+Alt+Shift+R"; context: Qt.ApplicationShortcut; enabled: window.recursiveCatalogActive; onActivated: window.focusLibraryResults() }
    Shortcut { objectName: "libraryRecursiveReturnShortcut"; sequence: "Ctrl+Alt+Shift+B"; context: Qt.ApplicationShortcut; enabled: window.recursiveCatalogActive; onActivated: window.returnLibraryFromRecursiveShortcut() }
    Shortcut { objectName: "libraryTabShortcut"; sequence: "Ctrl+Shift+1"; context: Qt.ApplicationShortcut; onActivated: { window.navigation.currentIndex = 0; window.appHeader.libraryTab.forceActiveFocus(); window.announceVisualizationRecovery("Library tab focused.") } }
    Shortcut { objectName: "djTabShortcut"; sequence: "Ctrl+Shift+2"; context: Qt.ApplicationShortcut; onActivated: { window.navigation.currentIndex = 1; window.appHeader.djTab.forceActiveFocus() } }
    Shortcut { objectName: "settingsTabShortcut"; sequence: "Ctrl+Shift+3"; context: Qt.ApplicationShortcut; onActivated: { window.navigation.currentIndex = 2; window.appHeader.settingsTab.forceActiveFocus() } }
    Shortcut {
        objectName: "bulkRecoveryDiscardShortcut"
        sequence: "Ctrl+Alt+Shift+A"
        context: Qt.ApplicationShortcut
        enabled: typeof storageRecovery !== "undefined" && storageRecovery.discardRuns !== undefined
            && storageRecovery.recoveryAvailable
            && !window.storageReopenPending
        onActivated: {
            storageRecovery.discardRuns(storageRecovery.retryableRunIds)
            window.announceVisualizationRecovery("All saved recovery runs discarded from the keyboard.")
        }
    }
    Shortcut {
        objectName: "persistedRecoveryShortcut"
        sequence: "Ctrl+Shift+R"
        context: Qt.ApplicationShortcut
        enabled: typeof persistedRecoveryRuns !== "undefined" && persistedRecoveryRuns.enabled
        onActivated: {
            navigation.currentIndex = 0
            persistedRecoveryRuns.forceActiveFocus()
            window.announceVisualizationRecovery("Persisted recovery selector focused; choose one of " + persistedRecoveryRuns.count + " saved runs to retry or discard.")
        }
    }
    Shortcut {
        objectName: "persistedRecoveryRetryShortcut"
        sequence: "Ctrl+Shift+Y"
        context: Qt.ApplicationShortcut
        enabled: typeof storageRecovery !== "undefined"
            && persistedRecoveryRuns.enabled
            && storageRecovery.selectedRunId !== ""
            && storageRecovery.analysisRetryable
        onActivated: {
            const runId = storageRecovery.selectedRunId
            storageRecovery.retrySelectedRun()
            window.overlayPersistedDiagnosticDismissed = true
            window.announceVisualizationRecovery("Persisted recovery retry admitted for " + runId + " from keyboard; reset status cleared.")
            retryPersistedRecovery.forceActiveFocus()
        }
    }
    Shortcut {
        objectName: "persistedRecoveryDiscardShortcut"
        sequence: "Ctrl+Shift+D"
        context: Qt.ApplicationShortcut
        enabled: typeof storageRecovery !== "undefined"
            && persistedRecoveryRuns.enabled
            && storageRecovery.selectedRunId !== ""
        onActivated: {
            const runId = storageRecovery.selectedRunId
            discardPersistedRecoveryButton.forceActiveFocus()
            window.announceVisualizationRecovery("Persisted recovery discard focused for " + runId + "; press Enter to review the confirmation dialog.")
        }
    }
    Shortcut {
        objectName: "visualizationWaveformShortcut"
        sequence: "Ctrl+1"
        context: Qt.ApplicationShortcut
        onActivated: {
            window.djPage.visualizationPanel.visualizationCanvas.viewMode = "waveform"
            window.djPage.visualizationPanel.waveformView.forceActiveFocus()
        }
    }
    Shortcut {
        objectName: "visualizationSpectrumShortcut"
        sequence: "Ctrl+2"
        context: Qt.ApplicationShortcut
        onActivated: {
            window.djPage.visualizationPanel.visualizationCanvas.viewMode = "spectrum"
            window.djPage.visualizationPanel.spectrumView.forceActiveFocus()
        }
    }
}
