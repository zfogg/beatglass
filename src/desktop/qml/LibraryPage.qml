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

    // Track detail interactive state
    property string detailAudioMode: "waveform"
    property bool showBeatMarkers: false
    property real scrubPosition: 0.0

    // Synchronize track detail playhead with live playback position
    readonly property real activePlayheadPosition: {
        const total = window.analysisPresentationBridge ? window.analysisPresentationBridge.observedFrames : 0
        if (window.playbackBridge && window.playbackMatchesSelection && window.playbackBridge.state !== "Stopped" && total > 0) {
            return Math.max(0, Math.min(1, window.playbackBridge.currentFrame / total))
        }
        return Math.max(0, Math.min(1, scrubPosition))
    }

    readonly property real activeFrame: {
        const total = window.analysisPresentationBridge ? window.analysisPresentationBridge.observedFrames : 0
        if (window.playbackBridge && window.playbackMatchesSelection && window.playbackBridge.state !== "Stopped") {
            return window.playbackBridge.currentFrame
        }
        return total > 0 ? Math.floor(activePlayheadPosition * total) : 0
    }

    readonly property int activeChordIndex: {
        if (!window.analysisPresentationBridge || !window.analysisPresentationBridge.hasResult) return -1
        return window.analysisPresentationBridge.chordIndexAtFrame(activeFrame)
    }

    readonly property string activeChordLabel: {
        if (!window.analysisPresentationBridge || !window.analysisPresentationBridge.hasResult) return "\u2014"
        return window.analysisPresentationBridge.chordLabelAtFrame(activeFrame)
    }

    function formatClock(sec) {
        if (!isFinite(sec) || sec < 0) return "\u2014"
        const total = Math.floor(sec)
        const m = Math.floor(total / 60)
        const s = total % 60
        return m + ":" + (s < 10 ? "0" : "") + s
    }

    function chordColor(index) {
        const mod = index % 3
        if (mod === 0) return window.activePink
        if (mod === 1) return window.activeCyan
        return window.activeGold
    }

    function seekToFrame(frame) {
        const total = window.analysisPresentationBridge ? window.analysisPresentationBridge.observedFrames : 0
        const targetFrame = Math.max(0, Math.floor(frame))
        if (window.playbackBridge && window.selectedAudioUrl.toString() !== "") {
            const wasNativeRunning = window.playbackBridge.nativeRunning === true
            if (window.playbackBridge.state === "Stopped") {
                if (!window.playbackBridge.openSource(window.selectedAudioUrl, window.playbackBridge.epoch + 1)) {
                    window.announceCaptureRecoveryState("Selected Library source could not be opened for seeking.")
                    return false
                }
            } else if (!window.playbackMatchesSelection) {
                if (!window.playbackBridge.replaceSource(window.selectedAudioUrl, window.playbackBridge.epoch + 1)) {
                    window.announceCaptureRecoveryState("Selected Library source could not replace active playback; seek aborted.")
                    return false
                }
            }
            if (!window.playbackMatchesSelection) {
                window.announceCaptureRecoveryState("Playback source does not match selected track; seek aborted.")
                return false
            }
            if (!window.playbackBridge.seek(targetFrame, window.playbackBridge.epoch + 1)) {
                window.announceCaptureRecoveryState("Playback seek failed for the selected track.")
                return false
            }
            if (wasNativeRunning && !window.playbackBridge.nativeRunning) {
                const sr = window.analysisPresentationBridge && window.analysisPresentationBridge.sampleRate > 0
                    ? window.analysisPresentationBridge.sampleRate : 44100
                window.playbackBridge.startNative(window.playbackBridge.epoch, sr, 2, 4096)
            }
        }
        if (total > 0) {
            scrubPosition = Math.max(0, Math.min(1, targetFrame / total))
        }
        return true
    }

    function seekToFraction(frac) {
        const clamped = Math.max(0, Math.min(1, frac))
        scrubPosition = clamped
        const total = window.analysisPresentationBridge ? window.analysisPresentationBridge.observedFrames : 0
        if (total > 0) {
            seekToFrame(Math.floor(clamped * total))
        }
    }

    function selectSortField(field) {
        if (window.librarySortField === field) {
            window.sortDescending = !window.sortDescending
        } else {
            window.librarySortField = field
            window.sortDescending = false
        }
    }

    // Hydrate Library catalog rows with fast SQLite cache summaries and sort by Name / BPM / Key / Duration.
    readonly property var enrichedSortedRows: {
        const _ver = window.trackCacheVersion
        const rows = window.catalogRows || []
        const field = window.librarySortField
        const desc = window.sortDescending
        const jobBridge = window.analysisJobBridge
        const activeSource = jobBridge ? jobBridge.sourcePath : ""
        const activeRunning = jobBridge && (jobBridge.status === "Queued" || jobBridge.status === "Running")

        const enriched = []
        for (let i = 0; i < rows.length; ++i) {
            const r = rows[i]
            let bpm = 0
            let keyLabel = ""
            let shortKey = ""
            let camelot = ""
            let duration = r.durationSeconds !== undefined ? r.durationSeconds : -1
            let statusText = "Not analyzed"
            let statusKind = "muted"
            let camelotRank = 999

            if (!r.folder && jobBridge && jobBridge.cachedTrackSummary !== undefined) {
                const summary = jobBridge.cachedTrackSummary(r.path)
                if (activeRunning && activeSource === r.path) {
                    statusText = "Analyzing"
                    statusKind = "info"
                } else if (summary && summary.found) {
                    bpm = summary.bpm || 0
                    keyLabel = summary.key || ""
                    shortKey = summary.shortKey || ""
                    camelot = summary.camelot || ""
                    if (summary.durationSeconds > 0) duration = summary.durationSeconds
                    statusText = "Analyzed"
                    statusKind = "good"
                    camelotRank = jobBridge.camelotSortIndex(camelot !== "" ? camelot : keyLabel)
                } else if (summary && summary.stale) {
                    statusText = "Source changed"
                    statusKind = "warn"
                }
            } else if (r.folder) {
                statusText = "Folder"
                statusKind = "muted"
            }

            enriched.push({
                name: r.name,
                title: r.title || r.name,
                artist: r.artist || "",
                path: r.path,
                folder: !!r.folder,
                audio: !!r.audio,
                format: r.format || "",
                bytes: r.bytes || 0,
                duration: duration,
                bpm: bpm,
                keyLabel: keyLabel,
                shortKey: shortKey,
                camelot: camelot,
                camelotRank: camelotRank,
                statusText: statusText,
                statusKind: statusKind
            })
        }

        enriched.sort(function(a, b) {
            if (a.folder !== b.folder) return a.folder ? -1 : 1
            let cmp = 0
            if (field === "bpm") {
                const av = a.bpm > 0 ? a.bpm : (desc ? -1 : 99999)
                const bv = b.bpm > 0 ? b.bpm : (desc ? -1 : 99999)
                cmp = av - bv
            } else if (field === "key") {
                const av = a.camelotRank < 999 ? a.camelotRank : (desc ? -1 : 9999)
                const bv = b.camelotRank < 999 ? b.camelotRank : (desc ? -1 : 9999)
                cmp = av - bv
            } else if (field === "duration") {
                const av = a.duration > 0 ? a.duration : (desc ? -1 : 999999)
                const bv = b.duration > 0 ? b.duration : (desc ? -1 : 999999)
                cmp = av - bv
            } else if (field === "status") {
                cmp = a.statusText.localeCompare(b.statusText)
            } else {
                cmp = a.name.toLowerCase().localeCompare(b.name.toLowerCase())
            }
            if (cmp === 0) cmp = a.name.toLowerCase().localeCompare(b.name.toLowerCase())
            return desc ? -cmp : cmp
        })
        return enriched
    }

    readonly property int audioRowCount: {
        let n = 0
        for (let i = 0; i < enrichedSortedRows.length; ++i)
            if (enrichedSortedRows[i].audio) ++n
        return n
    }
    readonly property int analyzedRowCount: {
        let n = 0
        for (let i = 0; i < enrichedSortedRows.length; ++i)
            if (enrichedSortedRows[i].statusKind === "good") ++n
        return n
    }
    readonly property int attentionRowCount: {
        let n = 0
        for (let i = 0; i < enrichedSortedRows.length; ++i)
            if (enrichedSortedRows[i].statusKind === "warn") ++n
        return n
    }

    function openTrackRow(row, openDetail) {
        if (!row) return
        if (row.folder) {
            window.clearSelectedAudio()
            window.browseFolder = window.localFolderUrl(row.path)
            if (window.libraryPreferencesBridge) window.libraryPreferencesBridge.folder = row.path
            return
        }
        const url = window.localFolderUrl(row.path)
        window.selectedName = row.name
        window.selectedAudioUrl = url
        window.metadataRetryPending = false
        scrubPosition = 0.0
        if (window.metadataBridge) window.metadataBridge.inspect(url)
        let loadedFromCache = false
        if (window.analysisJobBridge && window.analysisJobBridge.loadCachedTrack !== undefined) {
            loadedFromCache = window.analysisJobBridge.loadCachedTrack(row.path)
        }
        if (!loadedFromCache) {
            if (window.analysisPresentationBridge && window.analysisPresentationBridge.clear)
                window.analysisPresentationBridge.clear()
            if (window.trackVisualizationPresentationBridge && window.trackVisualizationPresentationBridge.clear)
                window.trackVisualizationPresentationBridge.clear()
            if (openDetail && window.analysisJobBridge && window.analysisJobBridge.submitSelectedFile !== undefined) {
                window.analysisJobBridge.submitSelectedFile(row.path)
            }
        }
        if (openDetail) {
            window.trackDetailOpen = true
        }
    }

    Connections {
        target: window.analysisJobBridge
        function onTrackCacheUpdated(path) {
            window.trackCacheVersion += 1
        }
        function onCacheChanged() {
            window.trackCacheVersion += 1
        }
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: parent.width - (window.compactWindow ? 32 : 64)
            x: window.compactWindow ? 16 : 32
            y: window.compactWindow ? 20 : 28
            spacing: 18

            // ================================================================
            // VIEW A: TRACK DETAILS (matches images/screenshots/track-analysis.png)
            // ================================================================
            ColumnLayout {
                visible: window.trackDetailOpen
                Layout.fillWidth: true
                spacing: 18

                // Header
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        Label {
                            text: "BEATGLASS / TRACK DETAILS"
                            color: window.activeViolet
                            font.pixelSize: 10
                            font.bold: true
                            font.letterSpacing: 1.4
                        }
                        Label {
                            text: "Track details"
                            color: window.activeFg
                            font.pixelSize: window.compactWindow ? 24 : 28
                            font.bold: true
                        }
                        Label {
                            text: window.selectedAudioUrl.toString() !== ""
                                ? window.urlToLocalPath(window.selectedAudioUrl)
                                : "No track selected"
                            color: window.activeMuted
                            font.pixelSize: 12
                            elide: Text.ElideMiddle
                            Layout.fillWidth: true
                        }
                    }
                    RowLayout {
                        spacing: 10
                        Layout.alignment: Qt.AlignBottom
                        Button {
                            objectName: "reanalyzeTrackButton"
                            text: "Reanalyze"
                            implicitHeight: 36
                            leftPadding: 14; rightPadding: 14
                            enabled: window.selectedAudioUrl.toString() !== "" && window.analysisJobBridge !== null
                            contentItem: Text {
                                text: parent.text; color: window.activeFg; font.pixelSize: 13
                                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                radius: 6
                                color: parent.hovered ? window.activeSelected : window.activeSurfaceRaised
                                border.color: window.activeBorder; border.width: 1
                            }
                            onClicked: {
                                const p = window.urlToLocalPath(window.selectedAudioUrl)
                                if (window.analysisJobBridge.reanalyzeSelectedFile !== undefined)
                                    window.analysisJobBridge.reanalyzeSelectedFile(p)
                                else
                                    window.analysisJobBridge.submitSelectedFile(p)
                            }
                        }
                        Button {
                            objectName: "backToLibraryButton"
                            text: "Back to library"
                            implicitHeight: 36
                            leftPadding: 14; rightPadding: 14
                            contentItem: Text {
                                text: parent.text; color: window.activeFg; font.pixelSize: 13
                                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                radius: 6
                                color: parent.hovered ? window.activeSelected : window.activeSurfaceRaised
                                border.color: window.activeBorder; border.width: 1
                            }
                            onClicked: window.trackDetailOpen = false
                        }
                    }
                }

                // Track hero block (square mint music note + title + format/duration + status pills)
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 18

                    Rectangle {
                        Layout.preferredWidth: window.compactWindow ? 64 : 88
                        Layout.preferredHeight: window.compactWindow ? 64 : 88
                        radius: 8
                        color: window.activeSelected
                        Label {
                            anchors.centerIn: parent
                            text: "\u266b"
                            color: window.activeAccent
                            font.pixelSize: window.compactWindow ? 28 : 38
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Label {
                            text: {
                                const fmt = window.analysisPresentationBridge && window.analysisPresentationBridge.format !== ""
                                    ? window.analysisPresentationBridge.format : "AUDIO"
                                const dur = window.analysisPresentationBridge && window.analysisPresentationBridge.durationSeconds > 0
                                    ? root.formatClock(window.analysisPresentationBridge.durationSeconds) : "\u2014"
                                return "SELECTED TRACK \u00b7 " + fmt + " \u00b7 " + dur
                            }
                            color: window.activeViolet
                            font.pixelSize: 10
                            font.bold: true
                            font.letterSpacing: 1.3
                        }
                        Label {
                            text: {
                                const n = window.selectedName || "No file selected"
                                const dot = n.lastIndexOf(".")
                                return dot > 0 ? n.slice(0, dot) : n
                            }
                            color: window.activeFg
                            font.pixelSize: window.compactWindow ? 20 : 25
                            font.bold: true
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        Label {
                            text: window.selectedName || ""
                            color: window.activeMuted
                            font.pixelSize: 12
                            elide: Text.ElideMiddle
                            Layout.fillWidth: true
                        }
                        Flow {
                            Layout.fillWidth: true
                            spacing: 8
                            Rectangle {
                                radius: 4
                                color: "transparent"
                                border.color: window.analysisPresentationBridge && window.analysisPresentationBridge.hasResult ? window.activeAccent : window.activeCyan
                                border.width: 1
                                implicitWidth: statusPillLabel.implicitWidth + 14
                                implicitHeight: 24
                                Label {
                                    id: statusPillLabel
                                    anchors.centerIn: parent
                                    text: window.analysisJobBridge && (window.analysisJobBridge.status === "Queued" || window.analysisJobBridge.status === "Running")
                                        ? "Analyzing\u2026"
                                        : (window.analysisPresentationBridge && window.analysisPresentationBridge.hasResult ? "Analysis completed" : "Not analyzed")
                                    color: parent.border.color
                                    font.pixelSize: 11
                                    font.bold: true
                                }
                            }
                            Rectangle {
                                visible: window.analysisPresentationBridge && window.analysisPresentationBridge.hasResult
                                radius: 4
                                color: "transparent"
                                border.color: window.analysisPresentationBridge && window.analysisPresentationBridge.harmonyUncertainty === "confident"
                                    ? window.activeCyan : window.activeGold
                                border.width: 1
                                implicitWidth: tonalPillLabel.implicitWidth + 14
                                implicitHeight: 24
                                Label {
                                    id: tonalPillLabel
                                    anchors.centerIn: parent
                                    text: {
                                        if (!window.analysisPresentationBridge) return ""
                                        const cam = window.analysisPresentationBridge.camelot
                                        const unc = window.analysisPresentationBridge.harmonyUncertainty
                                        const uncTitle = unc.charAt(0).toUpperCase() + unc.slice(1)
                                        return (cam !== "" ? (cam + " \u00b7 ") : "") + uncTitle + " tonal evidence"
                                    }
                                    color: parent.border.color
                                    font.pixelSize: 11
                                    font.bold: true
                                }
                            }
                        }
                    }
                }

                // Big three-column Metrics Strip (TEMPO mint / TRACK KEY cyan / CHORD AT timestamp pink)
                Rectangle {
                    Layout.fillWidth: true
                    radius: 8
                    color: window.activeSurface
                    border.color: window.activeBorder
                    border.width: 1
                    implicitHeight: metricsGrid.implicitHeight + 36

                    GridLayout {
                        id: metricsGrid
                        anchors.fill: parent
                        anchors.margins: window.compactWindow ? 14 : 18
                        columns: 3
                        columnSpacing: window.compactWindow ? 12 : 20
                        rowSpacing: 10

                        // Col 1: TEMPO (mint)
                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            spacing: 5
                            Label {
                                text: "TEMPO"
                                color: window.activeMuted
                                font.pixelSize: 10
                                font.bold: true
                                font.letterSpacing: 1.2
                            }
                            RowLayout {
                                spacing: 6
                                Label {
                                    objectName: "trackDetailBpm"
                                    text: window.analysisPresentationBridge ? window.analysisPresentationBridge.bpm : "\u2014"
                                    color: window.activeAccent
                                    font.pixelSize: window.compactWindow ? 22 : 28
                                    font.bold: true
                                }
                                Label {
                                    text: "BPM"
                                    color: window.activeMuted
                                    font.pixelSize: window.compactWindow ? 11 : 13
                                    font.bold: true
                                    Layout.alignment: Qt.AlignBaseline
                                }
                            }
                            Label {
                                text: window.analysisPresentationBridge && window.analysisPresentationBridge.hasResult
                                    ? ("Beat estimate \u00b7 " + window.analysisPresentationBridge.beatCount + " beats (" + window.analysisPresentationBridge.tempoUncertainty + ")")
                                    : "Analyze track for beat estimate"
                                color: window.activeMuted
                                font.pixelSize: window.compactWindow ? 11 : 12
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }

                        // Col 2: TRACK KEY + Camelot (cyan)
                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            spacing: 5
                            Label {
                                text: "TRACK KEY"
                                color: window.activeMuted
                                font.pixelSize: 10
                                font.bold: true
                                font.letterSpacing: 1.2
                            }
                            RowLayout {
                                spacing: 6
                                Label {
                                    objectName: "trackDetailKey"
                                    text: window.analysisPresentationBridge ? window.analysisPresentationBridge.key : "Unknown"
                                    color: window.activeCyan
                                    font.pixelSize: window.compactWindow ? 20 : 26
                                    font.bold: true
                                    elide: Text.ElideRight
                                }
                                Rectangle {
                                    visible: window.analysisPresentationBridge && window.analysisPresentationBridge.camelot !== ""
                                    radius: 4
                                    color: window.activeSelected
                                    border.color: window.activeCyan
                                    border.width: 1
                                    implicitWidth: detailCamLabel.implicitWidth + 10
                                    implicitHeight: 22
                                    Label {
                                        id: detailCamLabel
                                        anchors.centerIn: parent
                                        text: window.analysisPresentationBridge ? window.analysisPresentationBridge.camelot : ""
                                        color: window.activeCyan
                                        font.pixelSize: 11
                                        font.bold: true
                                    }
                                }
                            }
                            Label {
                                text: window.analysisPresentationBridge && window.analysisPresentationBridge.alternativeKey !== ""
                                    ? ("Alternative: " + window.analysisPresentationBridge.alternativeKey
                                       + (window.analysisPresentationBridge.alternativeCamelot !== "" ? " (" + window.analysisPresentationBridge.alternativeCamelot + ")" : "")
                                       + " \u00b7 " + window.analysisPresentationBridge.harmonyUncertainty)
                                    : "Track-level harmonic analysis"
                                color: window.activeMuted
                                font.pixelSize: 12
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }

                        // Col 3: CURRENT CHORD AT PLAYHEAD (pink)
                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            spacing: 5
                            Label {
                                text: {
                                    const dur = window.analysisPresentationBridge ? window.analysisPresentationBridge.durationSeconds : 0
                                    const curSec = dur > 0 ? root.activePlayheadPosition * dur : 0
                                    return "CHORD AT " + root.formatClock(curSec)
                                }
                                color: window.activeMuted
                                font.pixelSize: 10
                                font.bold: true
                                font.letterSpacing: 1.2
                            }
                            Label {
                                objectName: "trackDetailChord"
                                text: root.activeChordLabel
                                color: window.activePink
                                font.pixelSize: window.compactWindow ? 22 : 28
                                font.bold: true
                            }
                            Label {
                                text: window.analysisPresentationBridge && window.analysisPresentationBridge.chords.length > 0
                                    ? (window.analysisPresentationBridge.chords.length + " chord segments \u00b7 click strip to seek")
                                    : "No chord segments detected"
                                color: window.activeMuted
                                font.pixelSize: 12
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }
                    }
                }

                // Chord Timeline + Glowing Audio View + Clean Player Card (matches track-analysis.png)
                Frame {
                    Layout.fillWidth: true
                    padding: 22
                    background: Rectangle {
                        color: window.activeSurface
                        border.color: window.activeBorder
                        border.width: 1
                        radius: 10
                    }

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 16

                        // Chord timeline header
                        RowLayout {
                            Layout.fillWidth: true
                            ColumnLayout {
                                spacing: 3
                                Label {
                                    text: "Chord timeline"
                                    color: window.activeFg
                                    font.pixelSize: 18
                                    font.bold: true
                                }
                                Label {
                                    text: "Estimated changes \u00b7 select a point to seek"
                                    color: window.activeMuted
                                    font.pixelSize: 12
                                }
                            }
                            Item { Layout.fillWidth: true }
                            Button {
                                objectName: "toggleBeatMarkersButton"
                                text: root.showBeatMarkers ? "Hide beat markers" : "Show beat markers"
                                checkable: true
                                checked: root.showBeatMarkers
                                implicitHeight: 34
                                leftPadding: 14; rightPadding: 14
                                contentItem: Text {
                                    text: parent.text
                                    color: root.showBeatMarkers ? window.activeAccentText : window.activeFg
                                    font.pixelSize: 12; font.bold: root.showBeatMarkers
                                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    radius: 6
                                    color: root.showBeatMarkers ? window.activeAccent : (parent.hovered ? window.activeSelected : window.activeSurfaceRaised)
                                    border.color: root.showBeatMarkers ? window.activeAccent : window.activeBorder
                                    border.width: 1
                                }
                                onClicked: root.showBeatMarkers = !root.showBeatMarkers
                            }
                        }

                        // Genuinely seekable Chord Strip synchronized with playback
                        Rectangle {
                            objectName: "seekableChordStrip"
                            Layout.fillWidth: true
                            implicitHeight: 76
                            radius: 6
                            color: window.activeSurfaceRaised
                            border.color: window.activeBorder
                            border.width: 1
                            clip: true

                            Flickable {
                                id: chordFlick
                                anchors.fill: parent
                                contentWidth: Math.max(width, chordRow.implicitWidth)
                                contentHeight: height
                                clip: true
                                flickableDirection: Flickable.HorizontalFlick
                                visible: window.analysisPresentationBridge && window.analysisPresentationBridge.chords.length > 0

                                Row {
                                    id: chordRow
                                    height: parent.height
                                    spacing: 0
                                    Repeater {
                                        model: window.analysisPresentationBridge ? window.analysisPresentationBridge.chords : []
                                        delegate: Rectangle {
                                            id: chordCell
                                            required property int index
                                            required property var modelData
                                            readonly property bool isCurrent: index === root.activeChordIndex
                                            width: Math.max(96, chordFlick.width / Math.min(8, Math.max(1, window.analysisPresentationBridge.chords.length)))
                                            height: chordRow.height
                                            color: isCurrent ? window.activeSelected : (chordHover.containsMouse ? Qt.lighter(window.activeSurfaceRaised, 1.12) : "transparent")

                                            // Top 3px mint accent highlight rule on current chord
                                            Rectangle {
                                                visible: chordCell.isCurrent
                                                anchors.top: parent.top
                                                anchors.left: parent.left
                                                anchors.right: parent.right
                                                height: 3
                                                color: window.activeAccent
                                            }
                                            // Right hairline divider
                                            Rectangle {
                                                anchors.top: parent.top
                                                anchors.bottom: parent.bottom
                                                anchors.right: parent.right
                                                width: 1
                                                color: window.activeBorder
                                            }

                                            ColumnLayout {
                                                anchors.fill: parent
                                                anchors.margins: 12
                                                spacing: 8
                                                Label {
                                                    text: modelData.label
                                                    color: root.chordColor(index)
                                                    font.pixelSize: 18
                                                    font.bold: true
                                                }
                                                Label {
                                                    text: root.formatClock(modelData.startSeconds)
                                                    color: window.activeMuted
                                                    font.pixelSize: 11
                                                }
                                            }

                                            MouseArea {
                                                id: chordHover
                                                anchors.fill: parent
                                                hoverEnabled: true
                                                cursorShape: Qt.PointingHandCursor
                                                onClicked: root.seekToFrame(modelData.startFrame)
                                            }
                                        }
                                    }
                                }
                            }

                            Label {
                                anchors.centerIn: parent
                                visible: !window.analysisPresentationBridge || window.analysisPresentationBridge.chords.length === 0
                                text: "Analyze this track to populate seekable timestamped chord segments."
                                color: window.activeMuted
                                font.pixelSize: 12
                            }
                        }

                        // Audio View header + Waveform / FFT toggle pills
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: "Audio view"
                                color: window.activeFg
                                font.pixelSize: 13
                                font.bold: true
                            }
                            Label {
                                text: window.analysisPresentationBridge && window.analysisPresentationBridge.hasResult
                                    ? "\u00b7 click or drag to scrub" : "\u00b7 waiting for analysis"
                                color: window.activeMuted
                                font.pixelSize: 11
                                Layout.fillWidth: true
                            }
                            Row {
                                spacing: 6
                                Button {
                                    text: "Waveform"
                                    implicitHeight: 28
                                    leftPadding: 12; rightPadding: 12
                                    onClicked: root.detailAudioMode = "waveform"
                                    contentItem: Text {
                                        text: parent.text
                                        color: root.detailAudioMode === "waveform" ? window.activeAccentText : window.activeMuted
                                        font.pixelSize: 12; font.bold: root.detailAudioMode === "waveform"
                                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                    }
                                    background: Rectangle {
                                        radius: 5
                                        color: root.detailAudioMode === "waveform" ? window.activeAccent : window.activeSurfaceRaised
                                        border.color: root.detailAudioMode === "waveform" ? window.activeAccent : window.activeBorder
                                        border.width: 1
                                    }
                                }
                                Button {
                                    text: "FFT"
                                    implicitHeight: 28
                                    leftPadding: 12; rightPadding: 12
                                    onClicked: root.detailAudioMode = "spectrum"
                                    contentItem: Text {
                                        text: parent.text
                                        color: root.detailAudioMode === "spectrum" ? window.activeAccentText : window.activeMuted
                                        font.pixelSize: 12; font.bold: root.detailAudioMode === "spectrum"
                                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                    }
                                    background: Rectangle {
                                        radius: 5
                                        color: root.detailAudioMode === "spectrum" ? window.activeAccent : window.activeSurfaceRaised
                                        border.color: root.detailAudioMode === "spectrum" ? window.activeAccent : window.activeBorder
                                        border.width: 1
                                    }
                                }
                            }
                        }

                        // Glowing rounded-bar Waveform / FFT canvas synchronized with playback & chords
                        GlowingAudioView {
                            objectName: "trackDetailAudioView"
                            window: root.window
                            Layout.fillWidth: true
                            Layout.preferredHeight: window.compactWindow ? 88 : 112
                            viewMode: root.detailAudioMode
                            showBeatMarkers: root.showBeatMarkers
                            waveformData: window.analysisPresentationBridge && window.analysisPresentationBridge.hasResult && window.analysisPresentationBridge.waveform.length > 0
                                ? window.analysisPresentationBridge.waveform
                                : (window.trackVisualizationPresentationBridge ? window.trackVisualizationPresentationBridge.waveform : [])
                            spectrumData: window.analysisPresentationBridge && window.analysisPresentationBridge.hasResult && window.analysisPresentationBridge.spectrum.length > 0
                                ? window.analysisPresentationBridge.spectrum
                                : (window.trackVisualizationPresentationBridge ? window.trackVisualizationPresentationBridge.spectrum : [])
                            beatFrames: window.analysisPresentationBridge ? window.analysisPresentationBridge.beats : []
                            totalFrames: window.analysisPresentationBridge ? window.analysisPresentationBridge.observedFrames : 0
                            playheadPosition: root.activePlayheadPosition
                            emptyText: "Analyze track to generate waveform and FFT spectrum"
                            onSeekRequested: function(pos) { root.seekToFraction(pos) }
                        }

                        // Clean Player Bar matching track-analysis.png (circular mint play button + seek track)
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 14

                            Button {
                                objectName: "trackDetailPlayButton"
                                implicitWidth: 36; implicitHeight: 36
                                enabled: window.selectedAudioUrl.toString() !== "" && window.playbackBridge !== null
                                readonly property bool isPlaying: window.playbackBridge !== null && window.playbackMatchesSelection && window.playbackBridge.state === "Playing"
                                contentItem: Text {
                                    text: parent.isPlaying ? "\u23f8" : "\u25b6"
                                    color: window.activeAccentText
                                    font.pixelSize: 14
                                    font.bold: true
                                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    radius: 18
                                    color: parent.hovered ? Qt.lighter(window.activeAccent, 1.08) : window.activeAccent
                                    opacity: parent.enabled ? 1.0 : 0.45
                                }
                                onClicked: {
                                    if (!window.playbackBridge) return
                                    if (window.playbackMatchesSelection && (window.playbackBridge.state === "Playing" || window.playbackBridge.state === "Paused")) {
                                        window.togglePlaybackPause()
                                    } else if (window.playbackBridge.state !== "Stopped") {
                                        window.reopenSelectedPlayback()
                                    } else {
                                        window.playSelectedLibraryTrack()
                                    }
                                }
                            }

                            Label {
                                text: {
                                    const dur = window.analysisPresentationBridge ? window.analysisPresentationBridge.durationSeconds : 0
                                    return root.formatClock(dur > 0 ? root.activePlayheadPosition * dur : 0)
                                }
                                color: window.activeMuted
                                font.pixelSize: 12
                            }

                            // Interactive seek track
                            Item {
                                Layout.fillWidth: true
                                implicitHeight: 20
                                Rectangle {
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    height: 6
                                    radius: 3
                                    color: window.activeBorder
                                    Rectangle {
                                        height: parent.height
                                        radius: 3
                                        width: parent.width * root.activePlayheadPosition
                                        color: window.activeAccent
                                    }
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: function(mouse) { root.seekToFraction(mouse.x / Math.max(1, width)) }
                                    onPositionChanged: function(mouse) { if (pressed) root.seekToFraction(mouse.x / Math.max(1, width)) }
                                }
                            }

                            Label {
                                text: window.analysisPresentationBridge && window.analysisPresentationBridge.durationSeconds > 0
                                    ? root.formatClock(window.analysisPresentationBridge.durationSeconds)
                                    : "\u2014"
                                color: window.activeMuted
                                font.pixelSize: 12
                            }
                        }

                        Label {
                            text: "Estimates are tied to this file and cached locally. Uncertainty is reported alongside key and chord segments."
                            color: window.activeMuted
                            font.pixelSize: 12
                            font.italic: true
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }
                }
            }

            // ================================================================
            // VIEW B: LIBRARY BROWSE TABLE (matches images/screenshots/library.png)
            // ================================================================
            ColumnLayout {
                visible: !window.trackDetailOpen
                Layout.fillWidth: true
                spacing: 18

                // Header
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12
                    ColumnLayout {
                        spacing: 4
                        Label {
                            text: "BEATGLASS / LIBRARY"
                            color: window.activeViolet
                            font.pixelSize: 10
                            font.bold: true
                            font.letterSpacing: 1.4
                        }
                        Label {
                            text: "Library"
                            color: window.activeFg
                            font.pixelSize: window.compactWindow ? 24 : 28
                            font.bold: true
                            Accessible.name: "Library"
                            Accessible.role: Accessible.Heading
                            ToolTip.text: "Browse local audio files and folders"
                        }
                        Label {
                            text: "Browse, analyze and play your local collection."
                            color: window.activeMuted
                            font.pixelSize: 13
                        }
                    }

                    Item { Layout.fillWidth: true }

                    RowLayout {
                        spacing: 8
                        Layout.alignment: Qt.AlignBottom
                        Button {
                            id: chooseFolder
                            text: "Choose folder\u2026"
                            objectName: "chooseFolder"
                            implicitHeight: 36
                            leftPadding: 14; rightPadding: 14
                            activeFocusOnTab: true
                            Accessible.name: "Choose audio folder"
                            Accessible.role: Accessible.Button
                            Accessible.description: "Choose a local folder to browse"
                            ToolTip.text: "Choose a local folder to browse"
                            contentItem: Text {
                                text: parent.text; color: window.activeFg; font.pixelSize: 13
                                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                radius: 6
                                color: parent.hovered ? window.activeSelected : window.activeSurfaceRaised
                                border.color: parent.activeFocus ? window.activeAccent : window.activeBorder
                                border.width: parent.activeFocus ? 2 : 1
                            }
                            onClicked: window.openLibraryFolderChooser()
                        }
                        Button {
                            id: addFolder
                            objectName: "addFolder"
                            text: "Add folder"
                            implicitHeight: 36
                            leftPadding: 16; rightPadding: 16
                            activeFocusOnTab: true
                            Accessible.name: "Add music folder"
                            Accessible.description: "Choose a local music folder, validate it, and scan supported audio without changing your files."
                            contentItem: Text {
                                text: parent.text; color: window.activeAccentText; font.pixelSize: 13; font.bold: true
                                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                radius: 6
                                color: parent.hovered ? Qt.lighter(window.activeAccent, 1.08) : window.activeAccent
                            }
                            onClicked: window.dialogs.addFolderPicker.open()
                        }
                    }
                }

                // 4-column Summary Strip matching library.png
                Rectangle {
                    Layout.fillWidth: true
                    radius: 8
                    color: window.activeSurface
                    border.color: window.activeBorder
                    border.width: 1
                    implicitHeight: summaryGrid.implicitHeight + 32

                    GridLayout {
                        id: summaryGrid
                        anchors.fill: parent
                        anchors.margins: 16
                        columns: window.compactWindow ? 3 : 4
                        columnSpacing: 18

                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 4
                            Label { text: root.audioRowCount.toString(); color: window.activeAccent; font.pixelSize: 26; font.bold: true }
                            Label { text: "TRACKS IN FOLDER"; color: window.activeMuted; font.pixelSize: 10; font.bold: true; font.letterSpacing: 1.0 }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 4
                            Label { text: root.analyzedRowCount.toString(); color: window.activeCyan; font.pixelSize: 26; font.bold: true }
                            Label { text: "ANALYZED"; color: window.activeMuted; font.pixelSize: 10; font.bold: true; font.letterSpacing: 1.0 }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 4
                            Label {
                                text: window.analysisJobBridge ? window.analysisJobBridge.cachedTrackCount.toString() : "0"
                                color: window.activePink; font.pixelSize: 26; font.bold: true
                            }
                            Label { text: "CACHED IN SQLITE"; color: window.activeMuted; font.pixelSize: 10; font.bold: true; font.letterSpacing: 1.0 }
                        }
                        ColumnLayout {
                            visible: !window.compactWindow
                            Layout.fillWidth: true; spacing: 4
                            Label {
                                text: "Track key + Camelot enabled."
                                color: window.activeFg; font.pixelSize: 12; font.weight: Font.Medium
                            }
                            Label {
                                text: root.attentionRowCount > 0
                                    ? (root.attentionRowCount + " file(s) changed since caching")
                                    : "Click any track to inspect details or reopen from cache."
                                color: window.activeMuted; font.pixelSize: 11; wrapMode: Text.WordWrap; Layout.fillWidth: true
                            }
                        }
                    }
                }

                // Section bar: All tracks + Search + Sort + Analyze selected
                Flow {
                    Layout.fillWidth: true
                    spacing: 10

                    ColumnLayout {
                        spacing: 2
                        Label { text: "All tracks"; color: window.activeFg; font.pixelSize: 18; font.bold: true }
                        Label {
                            id: folderPath
                            objectName: "folderPath"
                            activeFocusOnTab: true
                            color: window.activeMuted
                            font.pixelSize: 11
                            text: window.browseFolder.toString() ? window.urlToLocalPath(window.browseFolder) : "No folder selected"
                            elide: Text.ElideMiddle
                            Accessible.name: "Current folder: " + text
                            Accessible.role: Accessible.StaticText
                            ToolTip.text: "Current folder path"
                        }
                    }

                    Item { width: 16; height: 1 }

                    TextField {
                        id: search
                        objectName: "search"
                        implicitWidth: window.compactWindow ? 180 : 230
                        implicitHeight: 34
                        placeholderText: "Search tracks, artists, paths"
                        Accessible.name: "Filter file names"
                        Accessible.role: Accessible.EditableText
                        Accessible.description: "Filter the current folder by audio or folder name"
                        ToolTip.text: "Filter the current folder by audio or folder name"
                        onTextChanged: { window.refreshCatalog(); browser.currentIndex = -1 }
                        onAccepted: { navigation.currentIndex = 0; browser.forceActiveFocus() }
                        Keys.onEscapePressed: function(event) { window.clearLibraryFilter(browser); event.accepted = true }
                    }

                    ComboBox {
                        objectName: "librarySortFieldSelector"
                        implicitHeight: 34
                        model: ["Sort: Name", "Sort: BPM", "Sort: Key (Camelot)", "Sort: Duration", "Sort: Status"]
                        currentIndex: {
                            if (window.librarySortField === "bpm") return 1
                            if (window.librarySortField === "key") return 2
                            if (window.librarySortField === "duration") return 3
                            if (window.librarySortField === "status") return 4
                            return 0
                        }
                        onActivated: {
                            const fields = ["name", "bpm", "key", "duration", "status"]
                            window.librarySortField = fields[currentIndex]
                        }
                    }

                    Button {
                        id: sortOrder
                        objectName: "sortOrder"
                        implicitHeight: 34
                        text: (window.librarySortField.toUpperCase()) + (window.sortDescending ? " \u2193" : " \u2191")
                        activeFocusOnTab: true
                        Accessible.name: "Reverse sort order"
                        Accessible.role: Accessible.Button
                        Accessible.description: "Current order: " + (window.sortDescending ? "descending" : "ascending") + ". Activate to reverse sort order."
                        ToolTip.text: "Reverse sort order"
                        onClicked: window.toggleLibrarySort(sortOrder)
                    }

                    Button {
                        id: parentFolder
                        text: "Up"
                        objectName: "parentFolder"
                        implicitHeight: 34
                        activeFocusOnTab: true
                        enabled: window.browseFolder.toString() !== "" && root.files.parentFolder.toString() !== ""
                        onClicked: window.navigateLibraryParentFolder()
                        Accessible.name: "Go to parent folder"
                        Accessible.role: Accessible.Button
                    }

                    Button {
                        id: refreshFolder
                        text: "Refresh"
                        objectName: "refreshFolder"
                        implicitHeight: 34
                        activeFocusOnTab: true
                        enabled: window.browseFolder.toString() !== ""
                        Accessible.name: "Refresh folder contents"
                        Accessible.role: Accessible.Button
                        onClicked: {
                            root.files.refresh()
                            window.refreshCatalog()
                            window.trackCacheVersion += 1
                            window.resetLibraryBrowserSelection("Folder contents refreshed; entry selection cleared.")
                        }
                    }

                    Button {
                        id: analyzeSelectedAudio
                        objectName: "analyzeSelectedAudio"
                        implicitHeight: 34
                        text: window.selectedName !== "" ? "Analyze / Open" : "Analyze selected"
                        activeFocusOnTab: true
                        enabled: window.selectedAudioUrl.toString() !== "" && window.analysisJobBridge !== null
                        Accessible.name: "Analyze selected audio file"
                        Accessible.role: Accessible.Button
                        onClicked: {
                            const p = window.urlToLocalPath(window.selectedAudioUrl)
                            if (window.analysisJobBridge.submitSelectedFile(p)) {
                                window.trackDetailOpen = true
                            }
                        }
                    }
                }

                // Mockup-faithful Sortable Track Table (matches library.png)
                Rectangle {
                    objectName: "libraryTrackTable"
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.max(260, Math.min(420, 42 + root.enrichedSortedRows.length * 60))
                    radius: 8
                    color: window.activeSurface
                    border.color: window.activeBorder
                    border.width: 1
                    clip: true
                    visible: !window.recursiveCatalogActive

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0

                        // Clickable sortable table header
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 38
                            color: window.activeSurfaceRaised
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 18
                                anchors.rightMargin: 18
                                spacing: 10

                                MouseArea {
                                    Layout.fillWidth: true; Layout.fillHeight: true; cursorShape: Qt.PointingHandCursor
                                    onClicked: root.selectSortField("name")
                                    Label {
                                        anchors.verticalCenter: parent.verticalCenter
                                        text: "TRACK / FILE" + (window.librarySortField === "name" ? (window.sortDescending ? " \u2193" : " \u2191") : "")
                                        color: window.librarySortField === "name" ? window.activeAccent : window.activeMuted
                                        font.pixelSize: 10; font.bold: true; font.letterSpacing: 1.0
                                    }
                                }
                                MouseArea {
                                    visible: !window.compactWindow
                                    Layout.preferredWidth: 74; Layout.fillHeight: true; cursorShape: Qt.PointingHandCursor
                                    onClicked: root.selectSortField("duration")
                                    Label {
                                        anchors.verticalCenter: parent.verticalCenter
                                        text: "DURATION" + (window.librarySortField === "duration" ? (window.sortDescending ? " \u2193" : " \u2191") : "")
                                        color: window.librarySortField === "duration" ? window.activeAccent : window.activeMuted
                                        font.pixelSize: 10; font.bold: true; font.letterSpacing: 1.0
                                    }
                                }
                                MouseArea {
                                    Layout.preferredWidth: 68; Layout.fillHeight: true; cursorShape: Qt.PointingHandCursor
                                    onClicked: root.selectSortField("bpm")
                                    Label {
                                        anchors.verticalCenter: parent.verticalCenter
                                        text: "BPM" + (window.librarySortField === "bpm" ? (window.sortDescending ? " \u2193" : " \u2191") : "")
                                        color: window.librarySortField === "bpm" ? window.activeAccent : window.activeMuted
                                        font.pixelSize: 10; font.bold: true; font.letterSpacing: 1.0
                                    }
                                }
                                MouseArea {
                                    Layout.preferredWidth: 108; Layout.fillHeight: true; cursorShape: Qt.PointingHandCursor
                                    onClicked: root.selectSortField("key")
                                    Label {
                                        anchors.verticalCenter: parent.verticalCenter
                                        text: "TRACK KEY" + (window.librarySortField === "key" ? (window.sortDescending ? " \u2193" : " \u2191") : "")
                                        color: window.librarySortField === "key" ? window.activeAccent : window.activeMuted
                                        font.pixelSize: 10; font.bold: true; font.letterSpacing: 1.0
                                    }
                                }
                                MouseArea {
                                    Layout.preferredWidth: 112; Layout.fillHeight: true; cursorShape: Qt.PointingHandCursor
                                    onClicked: root.selectSortField("status")
                                    Label {
                                        anchors.verticalCenter: parent.verticalCenter
                                        text: "STATUS" + (window.librarySortField === "status" ? (window.sortDescending ? " \u2193" : " \u2191") : "")
                                        color: window.librarySortField === "status" ? window.activeAccent : window.activeMuted
                                        font.pixelSize: 10; font.bold: true; font.letterSpacing: 1.0
                                    }
                                }
                            }
                            Rectangle {
                                anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                                height: 1; color: window.activeBorder
                            }
                        }

                        // Rows
                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true

                            ListView {
                                id: enrichedTrackList
                                objectName: "enrichedTrackList"
                                anchors.fill: parent
                                clip: true
                                model: root.enrichedSortedRows
                                ScrollBar.vertical: ScrollBar {}
                                delegate: Rectangle {
                                    id: rowDelegate
                                    required property int index
                                    required property var modelData
                                    readonly property bool isSelected: window.selectedName === modelData.name && window.urlToLocalPath(window.selectedAudioUrl) === modelData.path
                                    width: enrichedTrackList.width
                                    height: 58
                                    color: isSelected ? window.activeSelected : (rowMouse.containsMouse ? window.activeSurfaceRaised : "transparent")

                                    // Left mint bar on selected row
                                    Rectangle {
                                        visible: rowDelegate.isSelected
                                        anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.left: parent.left
                                        width: 3; color: window.activeAccent
                                    }
                                    Rectangle {
                                        anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                                        height: 1; color: window.activeBorder; opacity: 0.65
                                    }

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 18
                                        anchors.rightMargin: 18
                                        spacing: 10

                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: 3
                                            Label {
                                                text: modelData.title
                                                color: window.activeFg
                                                font.pixelSize: 14
                                                font.bold: true
                                                elide: Text.ElideRight
                                                Layout.fillWidth: true
                                            }
                                            Label {
                                                text: modelData.folder ? "Folder" : ((modelData.format !== "" ? (modelData.format + " \u00b7 ") : "") + modelData.name)
                                                color: window.activeMuted
                                                font.pixelSize: 11
                                                elide: Text.ElideMiddle
                                                Layout.fillWidth: true
                                            }
                                        }

                                        Label {
                                            visible: !window.compactWindow
                                            Layout.preferredWidth: 74
                                            text: modelData.folder ? "\u2014" : root.formatClock(modelData.duration)
                                            color: window.activeMuted
                                            font.pixelSize: 13
                                        }

                                        Label {
                                            Layout.preferredWidth: 68
                                            text: modelData.bpm > 0 ? Math.round(modelData.bpm).toString() : "\u2014"
                                            color: modelData.bpm > 0 ? window.activeAccent : window.activeMuted
                                            font.pixelSize: 13
                                            font.bold: modelData.bpm > 0
                                        }

                                        Label {
                                            Layout.preferredWidth: 108
                                            text: modelData.camelot !== ""
                                                ? (modelData.shortKey + " \u00b7 " + modelData.camelot)
                                                : (modelData.keyLabel !== "" ? modelData.keyLabel : "\u2014")
                                            color: modelData.camelot !== "" ? window.activeCyan : window.activeMuted
                                            font.pixelSize: 13
                                            font.bold: modelData.camelot !== ""
                                            elide: Text.ElideRight
                                        }

                                        Item {
                                            Layout.preferredWidth: 112
                                            Layout.fillHeight: true
                                            Rectangle {
                                                anchors.verticalCenter: parent.verticalCenter
                                                radius: 4
                                                color: "transparent"
                                                border.width: 1
                                                border.color: modelData.statusKind === "good" ? window.activeAccent
                                                            : (modelData.statusKind === "info" ? window.activeCyan
                                                            : (modelData.statusKind === "warn" ? window.activeGold : window.activeBorder))
                                                implicitWidth: rowTag.implicitWidth + 14
                                                implicitHeight: 24
                                                Label {
                                                    id: rowTag
                                                    anchors.centerIn: parent
                                                    text: modelData.statusText
                                                    color: parent.border.color
                                                    font.pixelSize: 11
                                                    font.bold: true
                                                }
                                            }
                                        }
                                    }

                                    MouseArea {
                                        id: rowMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: root.openTrackRow(modelData, false)
                                        onDoubleClicked: root.openTrackRow(modelData, true)
                                    }
                                }
                            }

                            // Empty state matching library.png
                            Column {
                                anchors.centerIn: parent
                                objectName: "browserEmptyState"
                                visible: !window.browseFolder.toString() || root.enrichedSortedRows.length === 0
                                spacing: 10
                                Label {
                                    objectName: "browserEmptyMessage"
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    color: window.activeMuted
                                    text: window.browserEmptyMessage()
                                }
                                Button {
                                    id: chooseFolderEmptyButton
                                    objectName: "chooseFolderEmpty"
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    implicitHeight: 36
                                    leftPadding: 18; rightPadding: 18
                                    text: "Choose folder\u2026"
                                    contentItem: Text {
                                        text: chooseFolderEmptyButton.text
                                        color: window.activeAccentText; font.pixelSize: 13; font.bold: true
                                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                    }
                                    background: Rectangle {
                                        radius: 6
                                        color: chooseFolderEmptyButton.hovered ? Qt.lighter(window.activeAccent, 1.08) : window.activeAccent
                                    }
                                    onClicked: { navigation.currentIndex = 0; window.dialogs.folderPicker.open(); chooseFolderEmptyButton.forceActiveFocus() }
                                }
                            }
                        }
                    }
                }

                // Selected track quick-open bar when a track is highlighted in Library table
                Rectangle {
                    visible: window.selectedName !== "" && !window.trackDetailOpen
                    Layout.fillWidth: true
                    implicitHeight: 54
                    radius: 8
                    color: window.activeSelected
                    border.color: window.activeAccent
                    border.width: 1
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 16; anchors.rightMargin: 14
                        spacing: 12
                        Label {
                            text: "\u266b  " + window.selectedName
                            color: window.activeFg; font.pixelSize: 13; font.bold: true
                            elide: Text.ElideRight; Layout.fillWidth: true
                        }
                        Label {
                            visible: window.analysisPresentationBridge && window.analysisPresentationBridge.hasResult
                            text: window.analysisPresentationBridge
                                ? (window.analysisPresentationBridge.bpm + " BPM \u00b7 " + window.analysisPresentationBridge.key + (window.analysisPresentationBridge.camelot ? " (" + window.analysisPresentationBridge.camelot + ")" : ""))
                                : ""
                            color: window.activeCyan; font.pixelSize: 12; font.bold: true
                        }
                        Button {
                            objectName: "openTrackDetailsButton"
                            text: "Open track details \u2192"
                            implicitHeight: 32
                            leftPadding: 14; rightPadding: 14
                            contentItem: Text {
                                text: parent.text; color: window.activeAccentText; font.pixelSize: 12; font.bold: true
                                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                radius: 6
                                color: parent.hovered ? Qt.lighter(window.activeAccent, 1.08) : window.activeAccent
                            }
                            onClicked: {
                                const p = window.urlToLocalPath(window.selectedAudioUrl)
                                if (window.analysisJobBridge && !window.analysisJobBridge.loadCachedTrack(p)) {
                                    window.analysisJobBridge.submitSelectedFile(p)
                                }
                                window.trackDetailOpen = true
                            }
                        }
                    }
                }

                // Footer note matching library.png
                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        id: catalogResultCount
                        objectName: "catalogResultCount"
                        activeFocusOnTab: true
                        color: window.activeMuted; font.pixelSize: 12
                        text: root.enrichedSortedRows.length + " item(s) shown"
                        Layout.fillWidth: true
                    }
                    Label {
                        color: window.activeMuted; font.pixelSize: 12
                        text: "Source files are never modified by analysis."
                    }
                }
            }

            // ================================================================
            // COLLAPSIBLE DIAGNOSTICS, RECOVERY & ADVANCED PLAYBACK PANEL
            // ================================================================
            DiagnosticsExpander {
                objectName: "libraryDiagnosticsExpander"
                window: root.window
                title: "Diagnostics, cache & recovery"
                subtitle: "Folder browser internals, batch queue, SQLite recovery, raw playback controls, and shortcuts"
                expanded: false

                Label {
                    id: librarySelectionStatus
                    objectName: "librarySelectionStatus"
                    activeFocusOnTab: true
                    color: window.activeFg; font.pixelSize: 12
                    text: window.selectedAudioUrl.toString() === "" ? "No Library source selected." : "Selected source: " + window.selectedName
                    Layout.fillWidth: true; wrapMode: Text.WordWrap
                }
                Label {
                    id: libraryShortcutHelp
                    objectName: "libraryShortcutHelp"
                    activeFocusOnTab: true
                    color: window.activeMuted; font.pixelSize: 11
                    text: "Shortcuts: Ctrl+F filter \u00b7 Ctrl+Alt+S reverse sort \u00b7 Ctrl+Alt+A analyze \u00b7 Ctrl+Alt+P play \u00b7 Ctrl+R refresh"
                    Layout.fillWidth: true; wrapMode: Text.WordWrap
                }
                Flow {
                    Layout.fillWidth: true; spacing: 8
                    Button {
                        id: addFolderRecursively
                        text: "Add folder recursively"
                        objectName: "addFolderRecursively"
                        enabled: window.libraryCatalogBridge !== null && window.browseFolder.toString() !== ""
                        onClicked: {
                            navigation.currentIndex = 0
                            window.clearSelectedAudio()
                            window.recursiveCatalogRows = window.configuredLibraryFolders().length > 0
                                ? window.scanConfiguredLibraryFolders()
                                : window.libraryCatalogBridge.browseRecursive(window.browseFolder, search.text)
                            window.recursiveCatalogActive = true
                            window.catalogDiagnostic = window.libraryCatalogBridge.lastDiagnostic
                        }
                    }
                    Button {
                        id: clearSavedFolder
                        objectName: "clearSavedFolder"
                        text: "Forget folder"
                        enabled: typeof libraryPreferences !== "undefined" && libraryPreferences.folder !== ""
                        onClicked: { libraryPreferences.clearFolder(); window.clearSelectedAudio(); window.browseFolder = "" }
                    }
                    Button {
                        id: clearSelectedAudio
                        objectName: "clearSelectedAudio"
                        text: "Clear selection"
                        enabled: window.selectedName !== ""
                        onClicked: window.clearSelectedAudio()
                    }
                    Button {
                        id: returnToFolderBrowser
                        objectName: "returnToFolderBrowser"
                        visible: window.recursiveCatalogActive
                        text: "Return to folder browser"
                        onClicked: window.returnFromRecursiveResults()
                    }
                    Button {
                        id: analyzeRecursiveResults
                        objectName: "analyzeRecursiveResults"
                        visible: window.recursiveCatalogActive
                        text: "Analyze batch"
                        enabled: window.analysisJobBridge !== null && window.recursiveAudioResultCount > 0
                        onClicked: {
                            const paths = []
                            for (let i = 0; i < window.recursiveCatalogRows.length && paths.length < 8; ++i)
                                if (window.recursiveCatalogRows[i].audio) paths.push(window.recursiveCatalogRows[i].path)
                            window.analysisJobBridge.submitSelectedFiles(paths)
                        }
                    }
                }

                // Legacy FolderListModel ListView kept instantiated for keyboard/test compatibility
                ListView {
                    id: browser
                    objectName: "browser"
                    Layout.fillWidth: true
                    Layout.preferredHeight: 96
                    clip: true
                    model: window.browseFolder.toString() === "" ? null : root.files
                    currentIndex: -1
                    keyNavigationEnabled: true
                    delegate: ItemDelegate {
                        required property int index
                        required property string fileName
                        required property bool fileIsDir
                        width: ListView.view.width
                        text: fileName + (fileIsDir ? " (folder)" : "")
                        onClicked: { browser.currentIndex = index; window.activateEntry(index) }
                    }
                }

                ListView {
                    id: recursiveResultsView
                    visible: window.recursiveCatalogActive
                    Layout.fillWidth: true
                    Layout.preferredHeight: 120
                    clip: true
                    model: window.recursiveCatalogRows
                    delegate: ItemDelegate {
                        required property int index
                        required property string name
                        required property string path
                        required property bool folder
                        width: ListView.view.width
                        enabled: !folder
                        text: name
                        onClicked: {
                            window.selectedName = name
                            window.selectedAudioUrl = window.localFolderUrl(path)
                            if (window.metadataBridge) window.metadataBridge.inspect(window.selectedAudioUrl)
                        }
                    }
                }

                PlaybackControlsCard {
                    id: playbackCard
                    window: root.window
                }

                // Metadata, uncertainty, provenance, and recovery controls
                Label { id: metadataStatusLabel; objectName: "metadataStatus"; text: window.metadataStatus; color: window.activeMuted; font.pixelSize: 12; wrapMode: Text.WordWrap; Layout.fillWidth: true }
                Button { id: retryMetadata; objectName: "retryMetadata"; text: "Retry metadata"; visible: window.selectedAudioUrl.toString() !== "" && window.metadataStatus.indexOf("Error:") === 0; onClicked: window.metadataBridge.inspect(window.selectedAudioUrl) }
                Label { id: metadataErrorGuidance; objectName: "metadataErrorGuidance"; text: "Metadata could not be read."; visible: window.metadataStatus.indexOf("Error:") === 0; color: window.v2Tokens.danger; font.pixelSize: 12 }
                Label {
                    id: analysisUncertainty
                    objectName: "analysisUncertainty"
                    color: window.activeMuted; font.pixelSize: 12; wrapMode: Text.WordWrap; Layout.fillWidth: true
                    text: window.analysisPresentationBridge && window.analysisPresentationBridge.hasResult
                        ? ("Track key: " + window.analysisPresentationBridge.key + (window.analysisPresentationBridge.camelot ? " (" + window.analysisPresentationBridge.camelot + ")" : "") + " \u00b7 uncertainty: " + window.analysisPresentationBridge.harmonyUncertainty)
                        : "Track key: Unknown until analyzed."
                }
                Label { id: analysisFreshness; objectName: "analysisFreshness"; color: window.activeMuted; font.pixelSize: 12; text: window.analysisJobBridge ? ("Analysis status: " + window.analysisJobBridge.status) : "Analysis idle" }
                Label { id: analysisProvenance; objectName: "analysisProvenance"; color: window.activeMuted; font.pixelSize: 11; text: window.analysisJobBridge ? ("Engine: " + window.analysisJobBridge.engineVersion + " \u00b7 Config: " + window.analysisJobBridge.configurationId) : "" }
                Label { id: analysisProgress; objectName: "analysisProgress"; color: window.activeMuted; font.pixelSize: 11; text: window.analysisJobBridge ? ("Frames: " + window.analysisJobBridge.frames) : "" }
                Label { id: analysisCacheStatus; objectName: "analysisCacheStatus"; color: window.activeMuted; font.pixelSize: 11; text: typeof storageRecovery !== "undefined" ? (storageRecovery.cacheHit ? "Cached analysis ready" : "No cached analysis") : "" }
                Label { id: analysisWorkerResult; objectName: "analysisWorkerResult"; visible: text !== ""; color: window.activeMuted; font.pixelSize: 11; elide: Text.ElideRight; Layout.fillWidth: true; text: window.analysisJobBridge ? window.analysisJobBridge.result : "" }
                Label { id: analysisSourcePath; objectName: "analysisSourcePath"; color: window.activeMuted; font.pixelSize: 11; text: window.analysisJobBridge ? window.analysisJobBridge.sourcePath : ""; elide: Text.ElideMiddle; Layout.fillWidth: true }
                Label { id: analysisFailureReason; objectName: "analysisFailureReason"; color: window.v2Tokens.danger; font.pixelSize: 11; visible: text !== ""; text: window.analysisJobBridge ? window.analysisJobBridge.failureReason : "" }
                Label { id: analysisRecoveryStatus; objectName: "analysisRecoveryStatus"; color: window.activeMuted; font.pixelSize: 11; text: window.analysisJobBridge ? window.analysisJobBridge.recoveryStatus : "" }
                Label { id: analysisQueueOutcome; objectName: "analysisQueueOutcome"; color: window.activeMuted; font.pixelSize: 11; text: window.analysisJobBridge ? (window.analysisJobBridge.status + (window.analysisJobBridge.canRetry ? " · retry available" : "")) : "" }
                Label { id: analysisBatchStatus; objectName: "analysisBatchStatus"; color: window.activeMuted; font.pixelSize: 11; text: window.analysisJobBridge ? ("Batch accepted: " + window.analysisJobBridge.batchAcceptedCount + " \u00b7 completed: " + window.analysisJobBridge.batchCompletedCount) : "" }
                Label { id: analysisQueueProgress; objectName: "analysisQueueProgress"; color: window.activeMuted; font.pixelSize: 11; text: window.analysisJobBridge ? ("Queue: " + window.analysisJobBridge.status + " (" + window.analysisJobBridge.frames + " frames)") : "" }
                ProgressBar { id: analysisBatchProgressBar; objectName: "analysisBatchProgressBar"; visible: window.analysisJobBridge && window.analysisJobBridge.batchAcceptedCount > 0; Layout.fillWidth: true; from: 0; to: 1; value: 0 }
                Label { id: analysisBatchLastResult; objectName: "analysisBatchLastResult"; visible: false; text: window.analysisJobBridge ? window.analysisJobBridge.batchLastResult : "" }
                Label { id: analysisBatchPublicationSummary; objectName: "analysisBatchPublicationSummary"; visible: false; text: "" }
                Label { id: analysisBatchLastSource; objectName: "analysisBatchLastSource"; visible: false; text: window.analysisJobBridge ? window.analysisJobBridge.batchLastSource : "" }
                Button { id: selectLatestPublishedSource; objectName: "selectLatestPublishedSource"; visible: false; text: "Select latest" }
                Label { id: analysisRecoveryNextAction; objectName: "analysisRecoveryNextAction"; visible: false; text: "" }
                Label { id: analysisAdmissionStatus; objectName: "analysisAdmissionStatus"; visible: typeof storageRecovery !== "undefined"; color: window.activeMuted; font.pixelSize: 11; text: typeof storageRecovery !== "undefined" ? ("Storage admission: " + storageRecovery.analysisStatus) : "" }
                Label { id: analysisCompletionResult; objectName: "analysisCompletionResult"; visible: typeof storageRecovery !== "undefined" && storageRecovery.analysisResult !== ""; color: window.activeMuted; font.pixelSize: 11; text: typeof storageRecovery !== "undefined" ? storageRecovery.analysisResult : "" }
                Label { id: analysisRetryOutcome; objectName: "analysisRetryOutcome"; visible: typeof storageRecovery !== "undefined" && storageRecovery.analysisError !== ""; color: window.v2Tokens.danger; font.pixelSize: 11; text: typeof storageRecovery !== "undefined" ? storageRecovery.analysisError : "" }
                Label { id: analysisRecoveryGuidance; objectName: "analysisRecoveryGuidance"; visible: typeof storageRecovery !== "undefined" && !storageRecovery.analysisRetryable && storageRecovery.analysisError !== ""; color: window.activeMuted; font.pixelSize: 11; text: "Analysis recovery unavailable: check storage configuration." }

                Flow {
                    id: analysisLifecycleControls
                    objectName: "analysisLifecycleControls"
                    Layout.fillWidth: true; spacing: 8
                    Button { id: retryAnalysis; objectName: "retryAnalysis"; text: "Retry analysis"; enabled: window.analysisJobBridge && window.analysisJobBridge.canRetry; onClicked: window.analysisJobBridge.retry() }
                    Button { id: cancelAnalysisBatch; objectName: "cancelAnalysisBatch"; text: "Cancel batch"; enabled: window.analysisJobBridge && window.analysisJobBridge.batchQueuedCount > 0; onClicked: window.analysisJobBridge.cancelBatch() }
                    Button { id: retryAnalysisBatch; objectName: "retryAnalysisBatch"; text: "Retry batch"; enabled: window.analysisJobBridge && (window.analysisJobBridge.batchFailedCount > 0 || window.analysisJobBridge.batchCancelledCount > 0); onClicked: window.analysisJobBridge.retryBatch() }
                    Button { id: cancelAdmittedAnalysis; objectName: "cancelAdmittedAnalysis"; text: "Cancel admitted"; visible: typeof storageRecovery !== "undefined"; onClicked: storageRecovery.cancelAnalysis() }
                    Button { id: retryAdmittedAnalysis; objectName: "retryAdmittedAnalysis"; text: "Retry admitted"; visible: typeof storageRecovery !== "undefined" && storageRecovery.analysisRetryable; onClicked: storageRecovery.retryAnalysis() }
                    Button { id: reopenStorage; objectName: "reopenStorage"; text: "Reopen storage"; visible: typeof storageRecovery !== "undefined"; onClicked: storageRecovery.open() }
                }

                // Storage cache inspection controls
                RowLayout {
                    id: analysisCacheLookupControls
                    objectName: "analysisCacheLookupControls"
                    visible: typeof storageRecovery !== "undefined" && storageRecovery.findCached !== undefined
                    Layout.fillWidth: true; spacing: 6
                    TextField { id: cacheContent; objectName: "analysisCacheContent"; placeholderText: "content identity"; Layout.fillWidth: true }
                    TextField { id: cacheEngine; objectName: "analysisCacheEngine"; placeholderText: "engine"; Layout.fillWidth: true }
                    TextField { id: cacheConfig; objectName: "analysisCacheConfig"; placeholderText: "config"; Layout.fillWidth: true }
                    ComboBox { id: cacheMode; readonly property string text: currentText; objectName: "analysisCacheMode"; model: ["offline", "live"]; Layout.preferredWidth: 100 }
                    Button { id: lookupAnalysisCache; objectName: "lookupAnalysisCache"; text: "Lookup"; onClicked: storageRecovery.findCached(cacheContent.text, cacheEngine.text, cacheConfig.text, cacheMode.text) }
                    Label { id: analysisCacheResult; objectName: "analysisCacheResult"; color: window.activeMuted; font.pixelSize: 11; text: typeof storageRecovery !== "undefined" ? storageRecovery.cachedResult : "" }
                    ComboBox { id: persistedRecoveryRuns; objectName: "persistedRecoveryRuns"; model: typeof storageRecovery !== "undefined" ? storageRecovery.retryableRunIds : [] }
                    Button { id: retryPersistedRecovery; objectName: "retryPersistedRecovery"; text: "Retry run"; enabled: typeof storageRecovery !== "undefined" && storageRecovery.selectedRunId !== ""; onClicked: storageRecovery.retrySelectedRun() }
                    Button { id: discardPersistedRecoveryButton; objectName: "discardPersistedRecovery"; text: "Discard run"; enabled: typeof storageRecovery !== "undefined" && storageRecovery.selectedRunId !== ""; onClicked: storageRecovery.discardSelectedRun() }
                }
            }

            Item { Layout.preferredHeight: 20 }
        }
    }
}
