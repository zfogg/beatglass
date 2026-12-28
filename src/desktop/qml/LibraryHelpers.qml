import QtQuick

QtObject {
    required property var window
    readonly property var files: window ? window.files : null
    readonly property var navigation: window ? window.navigation : null
    readonly property var libraryPage: window ? window.libraryPage : null
    readonly property var browser: window && window.libraryPage ? window.libraryPage.browser : null
    readonly property var recursiveResultsView: window && window.libraryPage ? window.libraryPage.recursiveResultsView : null
    readonly property var djPage: window ? window.djPage : null

    function urlToLocalPath(u) {
        if (!u) return ""
        if (typeof u.toLocalFile === "function") return u.toLocalFile()
        const s = u.toString()
        if (s.indexOf("file://") === 0) return decodeURIComponent(s.slice(7))
        return s
    }

    function localFolderUrl(path) {
        if (path.indexOf("://") >= 0) return path
        const normalized = path.replace(/\\/g, "/")
        return "file://" + (normalized.charAt(0) === "/" ? "" : "/") + normalized
    }

    function configuredLibraryFolders() {
        return window.libraryPreferencesBridge && window.libraryPreferencesBridge.folders
            ? window.libraryPreferencesBridge.folders : []
    }

    function refreshCatalog() {
        window.recursiveCatalogActive = false
        window.recursiveCatalogRows = []
        if (typeof recursiveResultsView !== "undefined") recursiveResultsView.currentIndex = -1
        const query = window.libraryPage && window.libraryPage.search ? window.libraryPage.search.text : ""
        window.catalogRows = window.libraryCatalogBridge && window.browseFolder.toString() !== ""
            ? window.libraryCatalogBridge.browse(window.browseFolder, query) : []
        window.catalogDiagnostic = window.libraryCatalogBridge && window.libraryCatalogBridge.lastDiagnostic !== undefined
                ? window.libraryCatalogBridge.lastDiagnostic : ""
    }

    function scanConfiguredLibraryFolders() {
        const roots = window.configuredLibraryFolders()
        const query = window.libraryPage && window.libraryPage.search ? window.libraryPage.search.text : ""
        let rows = []
        let diagnostics = []
        for (let i = 0; i < roots.length; ++i) {
            const result = window.libraryCatalogBridge.browseRecursive(localFolderUrl(roots[i]), query)
            rows = rows.concat(result)
            if (window.libraryCatalogBridge.lastDiagnostic !== "")
                diagnostics.push(roots[i] + ": " + window.libraryCatalogBridge.lastDiagnostic)
        }
        window.catalogDiagnostic = diagnostics.join("; ")
        return rows
    }

    function startAddFolderScan() {
        if (window.pendingAddFolder.toString() === "") { window.addFolderState = "error"; return }
        if (window.pendingAddFolder.toString() === window.browseFolder.toString()
                || (window.libraryPreferencesBridge && window.pendingAddFolder.toString() === window.libraryPreferencesBridge.folder)) {
            window.addFolderState = "duplicate"
            return
        }
        window.addFolderScanProgress = 0
        window.addFolderState = "scanning"
        window.dialogs.addFolderScanTimer.start()
    }

    function finishAddFolderScan() {
        const rows = window.libraryCatalogBridge
            ? window.libraryCatalogBridge.browseRecursive(window.pendingAddFolder, "") : []
        if (window.libraryCatalogBridge && window.libraryCatalogBridge.lastDiagnostic !== "") {
            window.addFolderState = "error"
            window.announceVisualizationRecovery(window.libraryCatalogBridge.lastDiagnostic)
            return
        }
        window.browseFolder = window.pendingAddFolder
        if (window.libraryPreferencesBridge)
            window.libraryPreferencesBridge.folder = urlToLocalPath(window.pendingAddFolder)
        window.refreshCatalog()
        window.addFolderState = "success"
        window.announceVisualizationRecovery("Library folder added; " + rows.length + " catalog entries found.")
    }

    function resetLibraryBrowserSelection(message) {
        window.clearSelectedAudio()
        browser.currentIndex = -1
        window.announceVisualizationRecovery(message)
        browser.forceActiveFocus()
    }

    function returnFromRecursiveResults() {
        window.recursiveCatalogActive = false
        recursiveResultsView.currentIndex = -1
        window.libraryPage.search.text = ""
        window.catalogDiagnostic = ""
        window.resetLibraryBrowserSelection("Returned to the current folder browser; the filter, entry selection, and selected source were cleared.")
    }

    function navigateLibraryParentFolder() {
        window.browseFolder = files.parentFolder
        window.libraryPage.search.text = ""
        window.recursiveCatalogActive = false
        window.recursiveCatalogRows = []
        window.resetLibraryBrowserSelection("Moved to the parent Library folder; choose an audio source to inspect.")
    }

    function playSelectedLibraryTrack() {
        if (!window.playbackBridge || window.selectedAudioUrl.toString() === "") {
            window.announceCaptureRecoveryState("Select an audio source before starting playback.")
            return false
        }
        const accepted = window.playbackBridge.openSource(window.selectedAudioUrl, window.playbackBridge.epoch + 1)
        if (accepted)
            window.clearVisualizationForCaptureState("Selected source is playing; previous visualization evidence is stale until fresh accepted analysis.")
        window.announceCaptureRecoveryState(accepted
            ? "Playing selected Library source " + window.selectedName + "."
            : "Selected Library source could not be opened for playback.")
        return accepted
    }

    function reopenSelectedLibraryTrack() {
        if (!window.playbackBridge || window.selectedAudioUrl.toString() === "") {
            window.announceCaptureRecoveryState("Select an audio source before reopening playback.")
            return false
        }
        if (window.playbackMatchesSelection) {
            window.announceCaptureRecoveryState("Reopen selected playback is no longer needed; the playback source already matches the selection.")
            return false
        }
        const accepted = window.playbackBridge.openSource(window.selectedAudioUrl, window.playbackBridge.epoch + 1)
        if (accepted)
            window.clearVisualizationForCaptureState("Selected source reopened; previous visualization evidence is stale until fresh accepted analysis.")
        window.announceCaptureRecoveryState(accepted
            ? "Selected Library source reopened for playback."
            : "Selected Library source could not be reopened for playback.")
        return accepted
    }

    function activateEntry(index) {
        if (index < 0 || index >= files.count) return
        const url = files.get(index, "fileUrl")
        if (files.isFolder(index)) {
            window.clearSelectedAudio()
            window.recursiveCatalogActive = false
            window.recursiveCatalogRows = []
            window.browseFolder = url
            if (typeof libraryPreferences !== "undefined") libraryPreferences.folder = url.toString()
            browser.currentIndex = -1
            window.libraryPage.search.text = ""
            window.announceVisualizationRecovery("Opened Library folder " + files.get(index, "fileName") + ".")
        } else {
            window.clearVisualizationForCaptureState("Selection cleared because the audio source changed; the overlay awaits fresh accepted evidence.")
            window.selectedName = files.get(index, "fileName")
            window.selectedAudioUrl = url
            window.metadataRetryPending = false
            window.metadataBridge.inspect(url)
            const localPath = urlToLocalPath(url)
            let loadedFromCache = false
            if (window.analysisJobBridge && window.analysisJobBridge.loadCachedTrack !== undefined) {
                loadedFromCache = window.analysisJobBridge.loadCachedTrack(localPath)
            }
            if (!loadedFromCache) {
                if (window.analysisPresentationBridge && window.analysisPresentationBridge.clear)
                    window.analysisPresentationBridge.clear()
                if (window.trackVisualizationPresentationBridge && window.trackVisualizationPresentationBridge.clear)
                    window.trackVisualizationPresentationBridge.clear()
            }
            window.announceVisualizationRecovery("Selected source changed; prior analysis presentation is stale until this source is analyzed.")
            window.libraryPage.analyzeSelectedAudio.forceActiveFocus()
        }
    }

    function clearSelectedAudio() {
        window.selectedName = ""
        window.selectedAudioUrl = ""
        window.metadataRetryPending = false
        window.metadataStatus = "Choose an audio file to inspect its metadata."
        window.clearVisualizationForCaptureState("Library selection cleared; choose another source for fresh analysis.")
        window.announceVisualizationRecovery("Library selection cleared; choose another source for fresh analysis.")
        browser.forceActiveFocus()
    }

    function clearVisualizationForCaptureState(reason) {
        window.visualizationSelectionResetReason = reason !== undefined ? reason : (window.liveBridge.status === "Error"
            ? "Selection cleared after a capture error."
            : window.liveBridge.status === "Reacquiring"
            ? "Selection cleared while capture is reacquiring."
            : window.liveBridge.status === "Starting"
            ? "Selection cleared while capture is starting."
            : "Selection cleared because capture stopped.")
        window.visualizationRecoveryAnnouncement = window.visualizationSelectionResetReason
        const canvas = window.djPage && window.djPage.visualizationPanel ? window.djPage.visualizationPanel.visualizationCanvas : null
        if (canvas) {
            canvas.selectedPosition = -1
            canvas.selectedSpectrumBin = -1
            canvas.renderedRevision = -1
            canvas.acceptedPlaybackEpoch = -1
            canvas.acceptedPlaybackSource = ""
            canvas.renderedWaveform = []
            canvas.renderedSpectrum = []
            canvas.requestPaint()
            canvas.forceActiveFocus()
        }
        if (window.visualizationPresentationBridge && window.visualizationPresentationBridge.clear)
            window.visualizationPresentationBridge.clear()
    }

    function retryVisualizationAnalysis() {
        window.overlayPersistedDiagnosticDismissed = true
        window.activeWorkerOutcomeAnnouncementKey = ""
        if (window.analysisJobBridge && window.analysisJobBridge.retry !== undefined && window.analysisJobBridge.canRetry) {
            window.analysisJobBridge.retry()
            window.clearVisualizationForCaptureState("Analysis retry queued; previous visualization evidence is stale until completion.")
            window.announceVisualizationRecovery("Analysis retry queued; focus will return after a fresh accepted result.")
            return true
        }
        if (typeof storageRecovery !== "undefined" && storageRecovery.retryAnalysis !== undefined && storageRecovery.analysisRetryable) {
            storageRecovery.retryAnalysis()
            window.clearVisualizationForCaptureState("Analysis retry admitted; previous visualization evidence is stale until completion.")
            window.announceVisualizationRecovery("Analysis retry admitted; focus will return after a fresh accepted result.")
            return true
        }
        window.announceVisualizationRecovery("Analysis retry is no longer available; the worker state changed before admission.")
        if (window.libraryPage && window.libraryPage.retryAnalysis)
            window.libraryPage.retryAnalysis.forceActiveFocus()
        return false
    }

    function visualizationPositionToFrame(position, durationFrames) {
        if (!isFinite(position) || !isFinite(durationFrames) || durationFrames < 0)
            return -1
        const clamped = Math.max(0, Math.min(1, position))
        return Math.min(durationFrames, Math.floor(clamped * durationFrames))
    }

    function seekPlaybackToVisualizationPosition(position, durationFrames) {
        const canvas = window.djPage.visualizationPanel.visualizationCanvas
        const frame = visualizationPositionToFrame(position, durationFrames)
        if (frame < 0 || canvas.acceptedResultIdentity === ""
                || !canvas.presentationReady
                || !window.playbackBridge || !window.playbackMatchesSelection
                || window.playbackBridge.state === "Stopped")
            return false
        return window.playbackBridge.seek(frame, window.playbackBridge.epoch + 1)
    }

    function stopPlaybackWithRecovery(message) {
        if (!window.playbackBridge || window.playbackBridge.state === "Stopped")
            return false
        window.playbackBridge.stop()
        window.announceVisualizationRecovery(message)
        return true
    }

    function togglePlaybackPause() {
        if (!window.playbackBridge)
            return false
        const paused = window.playbackBridge.state === "Paused"
        const changed = paused ? window.playbackBridge.resume() : window.playbackBridge.pause()
        window.announceCaptureRecoveryState(changed
            ? (paused ? "Playback resumed." : "Playback paused.")
            : "Playback pause or resume failed; state was unchanged.")
        return changed
    }

    function refreshPlaybackOutputs() {
        if (!window.playbackBridge)
            return false
        window.playbackBridge.refreshDevices()
        window.announceCaptureRecoveryState("Playback outputs refreshed; choose an available device before starting native playback.")
        return true
    }

    function playbackDeviceIdAt(index, label) {
        if (index < 0 || !label)
            return -1
        const separator = label.indexOf(":")
        const parsed = separator > 0 ? Number(label.slice(0, separator)) : Number.NaN
        return isFinite(parsed) ? parsed : index
    }

    function startNativePlaybackOutput() {
        if (!window.playbackBridge)
            return false
        const card = window.libraryPage.playbackCard
        const started = window.playbackBridge.startNative(window.playbackBridge.epoch + 1, card.playbackSampleRate.value, card.playbackChannels.value, 4096)
        window.announceCaptureRecoveryState(started
            ? "Native playback started on the selected output device."
            : "Native playback could not start; check the selected output device and format.")
        return started
    }

    function reopenSelectedPlayback() {
        if (!window.playbackBridge || !window.selectedAudioUrl || window.selectedAudioUrl.toString() === "") {
            window.announceVisualizationRecovery("Select a Library track before reopening playback.")
            return false
        }
        const nextEpoch = window.playbackBridge.epoch + 1
        const reopened = window.playbackBridge.state === "Stopped"
            ? window.playbackBridge.openSource(window.selectedAudioUrl, nextEpoch)
            : window.playbackBridge.replaceSource(window.selectedAudioUrl, nextEpoch)
        if (reopened)
            window.clearVisualizationForCaptureState("Playback source reopened; previous visualization evidence is stale until fresh accepted analysis.")
        window.announceVisualizationRecovery(reopened
            ? "Selected Library track reopened; visualization selection was reset."
            : "Selected Library track could not be reopened; playback state was unchanged.")
        return reopened
    }

    function retryNativePlaybackOutput() {
        if (!window.playbackBridge) {
            window.announceCaptureRecoveryState("Native playback is unavailable in this build.")
            return false
        }
        const retried = window.playbackBridge.retryNative()
        window.announceCaptureRecoveryState(retried
            ? "Native playback output recovered on the selected device."
            : "Native playback output retry failed; check the selected device and format.")
        return retried
    }

    function syncVisualizationSelectionFromPlayback(frame, durationFrames) {
        const canvas = window.djPage.visualizationPanel.visualizationCanvas
        if (!isFinite(frame) || !isFinite(durationFrames) || durationFrames <= 0
                || canvas.acceptedResultIdentity === ""
                || !canvas.presentationReady)
            return false
        canvas.selectedPosition = Math.max(0, Math.min(1, frame / durationFrames))
        canvas.requestPaint()
        return true
    }
}
