import QtQuick

Item {
    id: root
    required property var appWindow
    visible: false

    Shortcut {
        objectName: "libraryFilterFocusShortcut"
        sequence: "Ctrl+L"
        context: Qt.ApplicationShortcut
        onActivated: root.appWindow.focusLibraryFilter()
    }
    Shortcut {
        objectName: "libraryRecursiveCatalogShortcut"
        sequence: "Ctrl+Alt+R"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.browseFolder.toString() !== "" && !root.appWindow.recursiveCatalogActive
        onActivated: root.appWindow.requestLibraryRecursiveCatalog()
    }
    Shortcut {
        objectName: "libraryRefreshShortcut"
        sequence: "Ctrl+R"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.browseFolder.toString() !== ""
        onActivated: {
            root.appWindow.files.refresh()
            root.appWindow.refreshCatalog()
            root.appWindow.resetLibraryBrowserSelection("Folder contents refreshed from the keyboard; entry selection cleared.")
        }
    }
    Shortcut {
        objectName: "libraryParentFolderShortcut"
        sequence: "Ctrl+Alt+Up"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.browseFolder.toString() !== "" && root.appWindow.files.parentFolder.toString() !== ""
        onActivated: root.appWindow.navigateLibraryParentFolder()
    }
    Shortcut {
        objectName: "libraryChooseFolderShortcut"
        sequence: "Ctrl+Alt+F"
        context: Qt.ApplicationShortcut
        onActivated: {
            root.appWindow.navigation.currentIndex = 0
            root.appWindow.dialogs.folderPicker.open()
        }
    }
    Shortcut {
        objectName: "librarySortShortcut"
        sequence: "Ctrl+Alt+S"
        context: Qt.ApplicationShortcut
        onActivated: root.appWindow.toggleLibrarySort(root.appWindow.libraryPage.sortOrder)
    }
    Shortcut {
        objectName: "librarySortFocusShortcut"
        sequence: "Ctrl+Alt+Shift+O"
        context: Qt.ApplicationShortcut
        onActivated: root.appWindow.focusLibrarySortControl()
    }
    Shortcut {
        objectName: "libraryMetadataFocusShortcut"
        sequence: "Ctrl+Alt+Shift+M"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.selectedAudioUrl.toString() !== ""
        onActivated: root.appWindow.focusLibraryMetadataStatus()
    }
    Shortcut {
        objectName: "libraryActivateEntryShortcut"
        sequence: "Ctrl+Alt+Enter"
        context: Qt.ApplicationShortcut
        enabled: !root.appWindow.recursiveCatalogActive && root.appWindow.libraryPage.browser.currentIndex >= 0
        onActivated: root.appWindow.activateLibraryFocusedEntry()
    }
    Shortcut {
        objectName: "playbackSeekBackShortcut"
        sequence: "Alt+Left"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.playbackBridge !== null && root.appWindow.playbackBridge.state !== "Stopped" && root.appWindow.playbackMatchesSelection
        onActivated: {
            root.appWindow.playbackBridge.seek(Math.max(0, root.appWindow.playbackBridge.currentFrame - 5 * root.appWindow.libraryPage.playbackCard.playbackSampleRate.value), root.appWindow.playbackBridge.epoch + 1)
            root.appWindow.announceCaptureRecoveryState("Playback sought backward five seconds from the keyboard.")
        }
    }
    Shortcut {
        objectName: "playbackSeekForwardShortcut"
        sequence: "Alt+Right"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.playbackBridge !== null && root.appWindow.playbackBridge.state !== "Stopped" && root.appWindow.playbackMatchesSelection
        onActivated: {
            root.appWindow.playbackBridge.seek(root.appWindow.playbackBridge.currentFrame + 5 * root.appWindow.libraryPage.playbackCard.playbackSampleRate.value, root.appWindow.playbackBridge.epoch + 1)
            root.appWindow.announceCaptureRecoveryState("Playback sought forward five seconds from the keyboard.")
        }
    }
    Shortcut {
        objectName: "overlayEscapeShortcut"
        sequence: "Escape"
        context: Qt.ApplicationShortcut
        onActivated: if (root.appWindow.overlayBridge && root.appWindow.overlayBridge.clickThrough)
                         root.appWindow.unlockOverlayAndRestoreFocus()
    }
    Shortcut {
        objectName: "overlayRestoreFocusShortcut"
        sequence: "Ctrl+Alt+Shift+W"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available
            && root.appWindow.overlayBridge.screenNames.length > 0
            && !root.appWindow.overlayDisplaySelectionRequired
        onActivated: {
            root.appWindow.navigation.currentIndex = 1
            root.appWindow.show()
            root.appWindow.raise()
            root.appWindow.requestActivate()
            root.appWindow.djPage.restoreOverlay.forceActiveFocus()
            root.appWindow.announceCaptureRecoveryState("Restore overlay control focused.")
        }
    }
    Shortcut {
        objectName: "overlayPulseStatusFocusShortcut"
        sequence: "Ctrl+Alt+Shift+B"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge !== null
        onActivated: root.appWindow.focusOverlayPulseStatus()
    }
    Shortcut {
        objectName: "overlayRetryFocusShortcut"
        sequence: "Ctrl+Alt+Shift+Y"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge && !root.appWindow.overlayBridge.available
            && root.appWindow.overlayBridge.screenNames.length > 0
        onActivated: root.appWindow.focusOverlayRetryShortcut()
    }
    Shortcut {
        objectName: "overlayReapplyFocusShortcut"
        sequence: "Ctrl+Alt+Shift+O"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available
            && root.appWindow.overlayBridge.screenNames.length > 0
            && !root.appWindow.overlayDisplaySelectionRequired
        onActivated: {
            root.appWindow.navigation.currentIndex = 1
            root.appWindow.show()
            root.appWindow.raise()
            root.appWindow.requestActivate()
            root.appWindow.djPage.overlaySettingsRetentionReviewAction.forceActiveFocus()
            root.appWindow.announceCaptureRecoveryState("Reapply saved settings control focused.")
        }
    }
    Shortcut {
        objectName: "overlayRetentionFocusShortcut"
        sequence: "Ctrl+Alt+Shift+S"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge !== null
        onActivated: {
            root.appWindow.navigation.currentIndex = 1
            root.appWindow.show()
            root.appWindow.raise()
            root.appWindow.requestActivate()
            root.appWindow.djPage.overlaySettingsRetentionReviewAction.forceActiveFocus()
            root.appWindow.announceCaptureRecoveryState("Retained overlay settings review control focused.")
        }
    }
    Shortcut {
        objectName: "overlayUnlockFocusShortcut"
        sequence: "Ctrl+Alt+U"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.clickThrough
        onActivated: root.appWindow.focusOverlayUnlockShortcut()
    }
    Shortcut {
        objectName: "overlaySummaryReviewShortcut"
        sequence: "Ctrl+Alt+Shift+M"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge !== null
        onActivated: root.appWindow.focusOverlaySummaryReviewShortcut()
    }
    Shortcut {
        objectName: "overlayHideFocusShortcut"
        sequence: "Ctrl+Alt+J"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available
        onActivated: root.appWindow.focusOverlayHideShortcut()
    }
    Shortcut {
        objectName: "overlayShowFocusShortcut"
        sequence: "Ctrl+Alt+W"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available
            && root.appWindow.overlayBridge.screenNames.length > 0
            && !root.appWindow.overlayDisplaySelectionRequired
        onActivated: root.appWindow.focusOverlayShowShortcut()
    }
    Shortcut {
        objectName: "overlaySizeFocusShortcut"
        sequence: "Ctrl+Alt+Z"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available
            && root.appWindow.overlayBridge.screenNames.length > 0
            && !root.appWindow.overlayDisplaySelectionRequired
        onActivated: root.appWindow.focusOverlaySizeShortcut()
    }
    Shortcut {
        objectName: "overlayClickThroughFocusShortcut"
        sequence: "Ctrl+Alt+K"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available
            && root.appWindow.overlayBridge.screenNames.length > 0
            && !root.appWindow.overlayDisplaySelectionRequired
        onActivated: root.appWindow.focusOverlayClickThroughShortcut()
    }
    Shortcut {
        objectName: "overlayOpacityFocusShortcut"
        sequence: "Ctrl+Alt+L"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available
            && root.appWindow.overlayBridge.screenNames.length > 0
            && !root.appWindow.overlayDisplaySelectionRequired
        onActivated: root.appWindow.focusOverlayOpacityShortcut()
    }
    Shortcut {
        objectName: "overlayClickThroughShortcut"
        sequence: "Ctrl+Alt+I"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available
            && root.appWindow.overlayBridge.screenNames.length > 0
            && !root.appWindow.overlayDisplaySelectionRequired
        onActivated: root.appWindow.handleOverlayClickThroughShortcut()
    }
    Shortcut {
        objectName: "overlayRetryShortcut"
        sequence: "Ctrl+Alt+Y"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge && !root.appWindow.overlayBridge.available
            && root.appWindow.overlayBridge.screenNames.length > 0
            && !root.appWindow.overlayDisplaySelectionRequired
        onActivated: root.appWindow.handleOverlayRetryShortcut()
    }
    Shortcut {
        objectName: "overlayClearSafeModeShortcut"
        sequence: "Ctrl+Alt+Shift+C"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayRecoveryAttemptCount >= root.appWindow.overlayRecoveryAttemptLimit
        onActivated: root.appWindow.handleOverlayClearSafeModeShortcut()
    }
    Shortcut {
        objectName: "overlayStopRecoveryShortcut"
        sequence: "Ctrl+Alt+Shift+X"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayRecoveryAttemptCount > 0 && root.appWindow.overlayRecoveryAttemptCount < root.appWindow.overlayRecoveryAttemptLimit
        onActivated: root.appWindow.handleOverlayStopShortcut()
    }
    Shortcut {
        objectName: "overlayResumeRecoveryShortcut"
        sequence: "Ctrl+Alt+Shift+R"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayRecoveryPausedByUser && root.appWindow.overlayBridge
            && root.appWindow.overlayBridge.screenNames.length > 0
        onActivated: root.appWindow.handleOverlayResumeShortcut()
    }
    Shortcut {
        objectName: "overlayPausedRecoveryFocusShortcut"
        sequence: "Escape"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayRecoveryPausedByUser && (!root.appWindow.overlayBridge || !root.appWindow.overlayBridge.clickThrough)
        onActivated: root.appWindow.handleOverlayPausedFocusShortcut()
    }
    Shortcut {
        objectName: "overlayPausedRecoveryPageShortcut"
        sequence: "Ctrl+Alt+Shift+Pause"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayRecoveryPausedByUser
        onActivated: root.appWindow.handleOverlayPausedPageShortcut()
    }
    Shortcut {
        objectName: "overlayDisplayFocusShortcut"
        sequence: "Ctrl+Alt+D"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.screenNames.length > 0
        onActivated: root.appWindow.focusOverlayDisplayShortcut()
    }
    Shortcut {
        objectName: "overlayReapplyShortcut"
        sequence: "Ctrl+Alt+Shift+A"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available
            && root.appWindow.overlayBridge.screenNames.length > 0
            && !root.appWindow.overlayDisplaySelectionRequired
        onActivated: root.appWindow.focusOverlayReapplyShortcut()
    }
    Shortcut {
        objectName: "overlayHideShortcut"
        sequence: "Ctrl+Alt+H"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available
            && root.appWindow.overlayBridge.screenNames.length > 0
            && !root.appWindow.overlayDisplaySelectionRequired
        onActivated: root.appWindow.handleOverlayHideToggleShortcut()
    }
    Shortcut {
        objectName: "overlayOpacityResetShortcut"
        sequence: "Ctrl+Alt+Shift+O"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available
            && root.appWindow.overlayBridge.screenNames.length > 0
            && !root.appWindow.overlayDisplaySelectionRequired
        onActivated: {
            const resetOpacity = 0.9
            root.appWindow.handleOverlayOpacityResetAction(resetOpacity)
        }
    }
    Shortcut {
        objectName: "overlaySizeShortcut"
        sequence: "Ctrl+Alt+O"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available
            && root.appWindow.overlayBridge.screenNames.length > 0
            && !root.appWindow.overlayDisplaySelectionRequired
        onActivated: root.appWindow.handleOverlaySizeShortcut()
    }
    Shortcut {
        objectName: "overlayCalibrationShortcut"
        sequence: "Ctrl+Alt+Shift+Enter"
        context: Qt.ApplicationShortcut
        onActivated: root.appWindow.openOverlayCalibration()
    }
    Shortcut {
        objectName: "playbackPauseShortcut"
        sequence: "Ctrl+Alt+Space"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.playbackBridge !== null
            && (root.appWindow.playbackBridge.state === "Playing" || root.appWindow.playbackBridge.state === "Paused")
        onActivated: root.appWindow.togglePlaybackPause()
    }
    Shortcut {
        objectName: "visualizationResumeShortcut"
        sequence: "Ctrl+Alt+R"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.playbackBridge !== null && root.appWindow.playbackBridge.state === "Paused"
        onActivated: {
            const resumed = root.appWindow.playbackBridge.resume()
            root.appWindow.announceVisualizationRecovery(resumed
                ? "Playback resumed from keyboard shortcut; accepted snapshot retained."
                : "Playback resume from keyboard shortcut failed; accepted snapshot retained.")
        }
    }
    Shortcut {
        objectName: "analysisCancelShortcut"
        sequence: "Ctrl+Alt+C"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.analysisJobBridge !== null && root.appWindow.analysisJobBridge.canCancel
        onActivated: {
            root.appWindow.analysisJobBridge.cancel()
            root.appWindow.announceVisualizationRecovery("Analysis cancelled from the keyboard; waiting for a replacement accepted snapshot.")
        }
    }
    Shortcut {
        objectName: "analysisRetryShortcut"
        sequence: "Ctrl+Alt+Y"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.analysisJobBridge !== null && root.appWindow.analysisJobBridge.canRetry
        onActivated: root.appWindow.retryVisualizationAnalysis()
    }
    Shortcut {
        objectName: "analysisDiscardShortcut"
        sequence: "Ctrl+Alt+D"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.analysisJobBridge !== null && root.appWindow.analysisJobBridge.canRetry
        onActivated: {
            root.appWindow.analysisJobBridge.discard()
            root.appWindow.announceVisualizationRecovery("Analysis recovery discarded from the keyboard; focus remains on recovery controls.")
        }
    }
    Shortcut {
        objectName: "analysisBatchRetryShortcut"
        sequence: "Ctrl+Alt+B"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.analysisJobBridge !== null
            && root.appWindow.analysisJobBridge.retryBatch !== undefined
            && root.appWindow.analysisJobBridge.batchAcceptedCount > 0
            && (root.appWindow.analysisJobBridge.status === "Failed" || root.appWindow.analysisJobBridge.status === "Cancelled")
        onActivated: {
            const retried = root.appWindow.analysisJobBridge.retryBatch()
            root.appWindow.announceVisualizationRecovery(retried
                ? "Analysis batch retry queued from the keyboard."
                : "Analysis batch retry was rejected; no replacement work was queued.")
        }
    }
    Shortcut {
        objectName: "analysisBatchCancelShortcut"
        sequence: "Ctrl+Alt+K"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.analysisJobBridge !== null
            && root.appWindow.analysisJobBridge.cancelBatch !== undefined
            && root.appWindow.analysisJobBridge.batchAcceptedCount > 0
            && (root.appWindow.analysisJobBridge.status === "Queued" || root.appWindow.analysisJobBridge.status === "Running")
        onActivated: {
            root.appWindow.analysisJobBridge.cancelBatch()
            root.appWindow.announceVisualizationRecovery("Analysis batch cancelled from the keyboard; waiting for a replacement accepted snapshot.")
        }
    }
    Shortcut {
        objectName: "analysisBatchDiscardShortcut"
        sequence: "Ctrl+Alt+Shift+D"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.analysisJobBridge !== null
            && root.appWindow.analysisJobBridge.discardBatch !== undefined
            && root.appWindow.analysisJobBridge.batchAcceptedCount > 0
            && (root.appWindow.analysisJobBridge.status === "Failed" || root.appWindow.analysisJobBridge.status === "Cancelled")
        onActivated: {
            root.appWindow.analysisJobBridge.discardBatch()
            root.appWindow.announceVisualizationRecovery("Analysis batch recovery discarded from the keyboard; focus remains on recovery controls.")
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
            root.appWindow.announceVisualizationRecovery("Storage reopen requested from the keyboard; persisted recovery will refresh when available.")
        }
    }
    Shortcut {
        objectName: "visualizationStopShortcut"
        sequence: "Ctrl+Alt+Shift+S"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.playbackBridge !== null && root.appWindow.playbackBridge.state !== "Stopped"
        onActivated: root.appWindow.stopPlaybackWithRecovery("Playback stopped from keyboard shortcut; accepted snapshot cleared.")
    }
    Shortcut { objectName: "librarySearchShortcut"; sequence: "Ctrl+F"; context: Qt.ApplicationShortcut; onActivated: { root.appWindow.navigation.currentIndex = 0; root.appWindow.focusLibraryFilter("Library filter focused; type to filter the current folder.") } }
    Shortcut { objectName: "libraryClearFilterShortcut"; sequence: "Ctrl+Alt+Shift+Backspace"; context: Qt.ApplicationShortcut; enabled: root.appWindow.libraryPage.search.text !== ""; onActivated: root.appWindow.clearLibraryFilter(root.appWindow.libraryPage.browser) }
    Shortcut { objectName: "libraryFolderPathFocusShortcut"; sequence: "Ctrl+Alt+Shift+I"; context: Qt.ApplicationShortcut; onActivated: root.appWindow.focusLibraryFolderPath() }
    Shortcut { objectName: "libraryParentFocusShortcut"; sequence: "Ctrl+Alt+Shift+W"; context: Qt.ApplicationShortcut; enabled: root.appWindow.browseFolder.toString() !== "" && root.appWindow.files.parentFolder.toString() !== ""; onActivated: root.appWindow.focusLibraryParentAction() }
    Shortcut { objectName: "libraryRecursiveFocusShortcut"; sequence: "Ctrl+Alt+Shift+Z"; context: Qt.ApplicationShortcut; enabled: root.appWindow.browseFolder.toString() !== "" && !root.appWindow.recursiveCatalogActive; onActivated: root.appWindow.focusLibraryRecursiveAction() }
    Shortcut { objectName: "libraryRecursiveReturnFocusShortcut"; sequence: "Ctrl+Alt+Shift+J"; context: Qt.ApplicationShortcut; enabled: root.appWindow.recursiveCatalogActive; onActivated: root.appWindow.focusLibraryRecursiveReturnAction() }
    Shortcut { objectName: "libraryRecursiveAnalyzeFocusShortcut"; sequence: "Ctrl+Alt+Shift+K"; context: Qt.ApplicationShortcut; enabled: root.appWindow.recursiveCatalogActive; onActivated: root.appWindow.focusLibraryRecursiveAnalysisAction() }
    Shortcut { objectName: "libraryBatchStatusFocusShortcut"; sequence: "Ctrl+Alt+Shift+U"; context: Qt.ApplicationShortcut; enabled: root.appWindow.analysisJobBridge !== null; onActivated: root.appWindow.focusLibraryBatchStatus() }
    Shortcut { objectName: "libraryRecoveryStatusFocusShortcut"; sequence: "Ctrl+Alt+Shift+V"; context: Qt.ApplicationShortcut; enabled: typeof storageRecovery !== "undefined"; onActivated: { root.appWindow.navigation.currentIndex = 0; root.appWindow.libraryPage.analysisRecoveryStatus.forceActiveFocus(); root.appWindow.announceVisualizationRecovery("Library analysis recovery status focused.") } }
    Shortcut { objectName: "libraryAdmissionStatusFocusShortcut"; sequence: "Ctrl+Alt+Shift+X"; context: Qt.ApplicationShortcut; enabled: root.appWindow.analysisJobBridge !== null; onActivated: { root.appWindow.navigation.currentIndex = 0; root.appWindow.libraryPage.analysisAdmissionStatus.forceActiveFocus(); root.appWindow.announceVisualizationRecovery("Library analysis admission status focused.") } }
    Shortcut { objectName: "libraryAnalysisProgressFocusShortcut"; sequence: "Ctrl+Alt+Shift+G"; context: Qt.ApplicationShortcut; enabled: root.appWindow.analysisJobBridge !== null; onActivated: { root.appWindow.navigation.currentIndex = 0; root.appWindow.libraryPage.analysisProgress.forceActiveFocus(); root.appWindow.announceVisualizationRecovery("Library analysis progress focused.") } }
    Shortcut { objectName: "libraryAnalysisSourceFocusShortcut"; sequence: "Ctrl+Alt+Shift+T"; context: Qt.ApplicationShortcut; enabled: root.appWindow.analysisJobBridge !== null; onActivated: { root.appWindow.navigation.currentIndex = 0; root.appWindow.libraryPage.analysisSourcePath.forceActiveFocus(); root.appWindow.announceVisualizationRecovery("Library analysis source path focused.") } }
    Shortcut { objectName: "libraryAnalysisFreshnessFocusShortcut"; sequence: "Ctrl+Alt+Shift+0"; context: Qt.ApplicationShortcut; enabled: root.appWindow.analysisJobBridge !== null; onActivated: { root.appWindow.navigation.currentIndex = 0; root.appWindow.libraryPage.analysisFreshness.forceActiveFocus(); root.appWindow.announceVisualizationRecovery("Library analysis freshness focused.") } }
    Shortcut { objectName: "libraryAnalysisProvenanceFocusShortcut"; sequence: "Ctrl+Alt+Shift+9"; context: Qt.ApplicationShortcut; enabled: root.appWindow.analysisJobBridge !== null; onActivated: { root.appWindow.navigation.currentIndex = 0; root.appWindow.libraryPage.analysisProvenance.forceActiveFocus(); root.appWindow.announceVisualizationRecovery("Library analysis provenance focused.") } }
    Shortcut { objectName: "libraryAnalysisUncertaintyFocusShortcut"; sequence: "Ctrl+Alt+Shift+8"; context: Qt.ApplicationShortcut; enabled: root.appWindow.analysisJobBridge !== null; onActivated: { root.appWindow.navigation.currentIndex = 0; root.appWindow.libraryPage.analysisUncertainty.forceActiveFocus(); root.appWindow.announceVisualizationRecovery("Library analysis uncertainty focused.") } }
    Shortcut { objectName: "libraryAnalysisFailureFocusShortcut"; sequence: "Ctrl+Alt+Shift+7"; context: Qt.ApplicationShortcut; enabled: root.appWindow.analysisJobBridge !== null; onActivated: root.appWindow.focusLibraryAnalysisFailure() }
    Shortcut { objectName: "libraryAnalysisQueueFocusShortcut"; sequence: "Ctrl+Alt+Shift+6"; context: Qt.ApplicationShortcut; enabled: root.appWindow.analysisJobBridge !== null; onActivated: root.appWindow.focusLibraryAnalysisQueue() }
    Shortcut { objectName: "libraryBatchProgressFocusShortcut"; sequence: "Ctrl+Alt+Shift+5"; context: Qt.ApplicationShortcut; enabled: root.appWindow.analysisJobBridge !== null; onActivated: root.appWindow.focusLibraryBatchProgress() }
    Shortcut { objectName: "libraryBatchResultFocusShortcut"; sequence: "Ctrl+Alt+Shift+4"; context: Qt.ApplicationShortcut; enabled: root.appWindow.analysisJobBridge !== null; onActivated: root.appWindow.focusLibraryBatchResult() }
    Shortcut { objectName: "libraryBatchPublicationFocusShortcut"; sequence: "Ctrl+Alt+Shift+3"; context: Qt.ApplicationShortcut; enabled: root.appWindow.analysisJobBridge !== null; onActivated: root.appWindow.focusLibraryBatchPublication() }
    Shortcut { objectName: "libraryBatchSourceFocusShortcut"; sequence: "Ctrl+Alt+Shift+2"; context: Qt.ApplicationShortcut; enabled: root.appWindow.analysisJobBridge !== null; onActivated: root.appWindow.focusLibraryBatchSource() }
    Shortcut { objectName: "libraryLatestPublishedSourceFocusShortcut"; sequence: "Ctrl+Alt+Shift+B"; context: Qt.ApplicationShortcut; enabled: root.appWindow.analysisJobBridge !== null && root.appWindow.analysisJobBridge.batchLastSource !== ""; onActivated: root.appWindow.focusLibraryLatestPublishedSource() }
    Shortcut { objectName: "libraryRecoveryNextActionFocusShortcut"; sequence: "Ctrl+Alt+Shift+1"; context: Qt.ApplicationShortcut; enabled: typeof storageRecovery !== "undefined"; onActivated: root.appWindow.focusLibraryRecoveryNextAction() }
    Shortcut { objectName: "libraryMetadataErrorFocusShortcut"; sequence: "Ctrl+Alt+Shift+F"; context: Qt.ApplicationShortcut; enabled: root.appWindow.selectedAudioUrl.toString() !== "" && root.appWindow.metadataStatus.indexOf("Error:") === 0; onActivated: root.appWindow.focusLibraryMetadataErrorGuidance() }
    Shortcut { objectName: "libraryClearShortcut"; sequence: "Ctrl+Alt+Backspace"; context: Qt.ApplicationShortcut; enabled: root.appWindow.selectedAudioUrl.toString() !== ""; onActivated: root.appWindow.resetLibraryBrowserSelection("Library selection cleared; choose another source for fresh analysis.") }
    Shortcut { objectName: "libraryReopenShortcut"; sequence: "Ctrl+Alt+Shift+P"; context: Qt.ApplicationShortcut; enabled: root.appWindow.selectedAudioUrl.toString() !== "" && root.appWindow.playbackBridge !== null && !root.appWindow.playbackMatchesSelection; onActivated: root.appWindow.reopenLibrarySelectionFromShortcut() }
    Shortcut { objectName: "libraryPlayShortcut"; sequence: "Ctrl+Alt+P"; context: Qt.ApplicationShortcut; enabled: root.appWindow.selectedAudioUrl.toString() !== "" && root.appWindow.playbackBridge !== null; onActivated: root.appWindow.playLibrarySelectionFromShortcut() }
    Shortcut { objectName: "libraryPlaybackFocusShortcut"; sequence: "Ctrl+Alt+Shift+Y"; context: Qt.ApplicationShortcut; enabled: root.appWindow.selectedAudioUrl.toString() !== ""; onActivated: root.appWindow.focusLibraryPlaybackAction() }
    Shortcut { objectName: "libraryRefreshFocusShortcut"; sequence: "Ctrl+Alt+Shift+Q"; context: Qt.ApplicationShortcut; enabled: root.appWindow.browseFolder.toString() !== ""; onActivated: root.appWindow.focusLibraryRefreshAction() }
    Shortcut { objectName: "libraryChooseFolderFocusShortcut"; sequence: "Ctrl+Alt+Shift+D"; context: Qt.ApplicationShortcut; onActivated: root.appWindow.focusLibraryFolderChooser() }
    Shortcut { objectName: "libraryCatalogStatusFocusShortcut"; sequence: "Ctrl+Alt+Shift+C"; context: Qt.ApplicationShortcut; enabled: root.appWindow.browseFolder.toString() !== ""; onActivated: root.appWindow.focusLibraryCatalogStatus() }
    Shortcut { objectName: "librarySelectionStatusFocusShortcut"; sequence: "Ctrl+Alt+Shift+E"; context: Qt.ApplicationShortcut; onActivated: root.appWindow.focusLibrarySelectionStatus() }
    Shortcut { objectName: "libraryShortcutHelpFocusShortcut"; sequence: "Ctrl+Alt+Shift+H"; context: Qt.ApplicationShortcut; onActivated: root.appWindow.focusLibraryShortcutHelp() }
    Shortcut { objectName: "libraryAnalyzeShortcut"; sequence: "Ctrl+Alt+A"; context: Qt.ApplicationShortcut; enabled: root.appWindow.selectedAudioUrl.toString() !== "" && root.appWindow.analysisJobBridge !== null && root.appWindow.analysisJobBridge.submitSelectedFile !== undefined && root.appWindow.analysisJobBridge.status !== "Queued" && root.appWindow.analysisJobBridge.status !== "Running"; onActivated: root.appWindow.analyzeLibrarySelectionFromShortcut() }
    Shortcut { objectName: "libraryAnalysisFocusShortcut"; sequence: "Ctrl+Alt+Shift+N"; context: Qt.ApplicationShortcut; enabled: root.appWindow.selectedAudioUrl.toString() !== ""; onActivated: root.appWindow.focusLibraryAnalysisAction() }
    Shortcut { objectName: "libraryBrowserShortcut"; sequence: "Ctrl+Alt+L"; context: Qt.ApplicationShortcut; onActivated: root.appWindow.focusLibraryResults() }
    Shortcut { objectName: "libraryResultsShortcut"; sequence: "Ctrl+Alt+Shift+L"; context: Qt.ApplicationShortcut; onActivated: root.appWindow.focusLibraryResults() }
    Shortcut { objectName: "libraryRecursiveResultsFocusShortcut"; sequence: "Ctrl+Alt+Shift+R"; context: Qt.ApplicationShortcut; enabled: root.appWindow.recursiveCatalogActive; onActivated: root.appWindow.focusLibraryResults() }
    Shortcut { objectName: "libraryRecursiveReturnShortcut"; sequence: "Ctrl+Alt+Shift+B"; context: Qt.ApplicationShortcut; enabled: root.appWindow.recursiveCatalogActive; onActivated: root.appWindow.returnLibraryFromRecursiveShortcut() }
    Shortcut { objectName: "libraryTabShortcut"; sequence: "Ctrl+Shift+1"; context: Qt.ApplicationShortcut; onActivated: { root.appWindow.navigation.currentIndex = 0; root.appWindow.appHeader.libraryTab.forceActiveFocus(); root.appWindow.announceVisualizationRecovery("Library tab focused.") } }
    Shortcut { objectName: "djTabShortcut"; sequence: "Ctrl+Shift+2"; context: Qt.ApplicationShortcut; onActivated: { root.appWindow.navigation.currentIndex = 1; root.appWindow.appHeader.djTab.forceActiveFocus() } }
    Shortcut { objectName: "settingsTabShortcut"; sequence: "Ctrl+Shift+3"; context: Qt.ApplicationShortcut; onActivated: { root.appWindow.navigation.currentIndex = 2; root.appWindow.appHeader.settingsTab.forceActiveFocus() } }
    Shortcut {
        objectName: "bulkRecoveryDiscardShortcut"
        sequence: "Ctrl+Alt+Shift+A"
        context: Qt.ApplicationShortcut
        enabled: typeof storageRecovery !== "undefined" && storageRecovery.discardRuns !== undefined
            && storageRecovery.recoveryAvailable
            && !root.appWindow.storageReopenPending
        onActivated: {
            storageRecovery.discardRuns(storageRecovery.retryableRunIds)
            root.appWindow.announceVisualizationRecovery("All saved recovery runs discarded from the keyboard.")
        }
    }
    Shortcut {
        objectName: "persistedRecoveryShortcut"
        sequence: "Ctrl+Shift+R"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.libraryPage.persistedRecoveryRuns.enabled
        onActivated: {
            root.appWindow.navigation.currentIndex = 0
            root.appWindow.libraryPage.persistedRecoveryRuns.forceActiveFocus()
            root.appWindow.announceVisualizationRecovery("Persisted recovery selector focused; choose one of " + root.appWindow.libraryPage.persistedRecoveryRuns.count + " saved runs to retry or discard.")
        }
    }
    Shortcut {
        objectName: "persistedRecoveryRetryShortcut"
        sequence: "Ctrl+Shift+Y"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.libraryPage.persistedRecoveryRuns.enabled
            && typeof storageRecovery !== "undefined"
            && storageRecovery.selectedRunId !== ""
            && storageRecovery.analysisRetryable
        onActivated: {
            const runId = storageRecovery.selectedRunId
            storageRecovery.retrySelectedRun()
            root.appWindow.overlayPersistedDiagnosticDismissed = true
            root.appWindow.announceVisualizationRecovery("Persisted recovery retry admitted for " + runId + " from keyboard; reset status cleared.")
            root.appWindow.libraryPage.retryPersistedRecovery.forceActiveFocus()
        }
    }
    Shortcut {
        objectName: "persistedRecoveryDiscardShortcut"
        sequence: "Ctrl+Shift+D"
        context: Qt.ApplicationShortcut
        enabled: root.appWindow.libraryPage.persistedRecoveryRuns.enabled
            && typeof storageRecovery !== "undefined"
            && storageRecovery.selectedRunId !== ""
        onActivated: {
            const runId = storageRecovery.selectedRunId
            root.appWindow.libraryPage.discardPersistedRecoveryButton.forceActiveFocus()
            root.appWindow.announceVisualizationRecovery("Persisted recovery discard focused for " + runId + "; press Enter to review the confirmation dialog.")
        }
    }
    Shortcut {
        objectName: "visualizationWaveformShortcut"
        sequence: "Ctrl+1"
        context: Qt.ApplicationShortcut
        onActivated: {
            root.appWindow.djPage.visualizationPanel.visualizationCanvas.viewMode = "waveform"
            root.appWindow.djPage.visualizationPanel.waveformView.forceActiveFocus()
        }
    }
    Shortcut {
        objectName: "visualizationSpectrumShortcut"
        sequence: "Ctrl+2"
        context: Qt.ApplicationShortcut
        onActivated: {
            root.appWindow.djPage.visualizationPanel.visualizationCanvas.viewMode = "spectrum"
            root.appWindow.djPage.visualizationPanel.spectrumView.forceActiveFocus()
        }
    }
}
