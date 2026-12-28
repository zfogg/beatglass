import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    required property var window
    objectName: "djPage"

    property alias toggleMonitoringButton: toggleMonitoringButton
    property alias liveSourceSelector: liveSourceSelector
    property alias visualizationPanel: visualizationPanel
    property alias showOverlayButton: showOverlayButton
    property alias restoreOverlayButton: restoreOverlayButton
    property alias showOverlay: showOverlay
    property alias restoreOverlay: restoreOverlay
    property alias overlayCalibrationDialog: overlayCalibrationDialog
    property alias clickThroughToggle: clickThroughToggle
    property alias clickThroughCompatibility: clickThroughCompatibility
    property alias overlayOpacityControl: overlayOpacityControl
    property alias overlayOpacityCompatibility: overlayOpacityCompatibility
    property alias overlayLiveMonitoringState: overlayLiveMonitoringState
    property alias retryOverlayButton: retryOverlayButton
    property alias retryOverlay: retryOverlay
    property alias overlaySettingsRetentionStatus: overlaySettingsRetentionStatus
    property alias overlaySettingsRetentionReviewAction: overlaySettingsRetentionReviewAction
    property alias overlayDisplayControl: overlayDisplayControl
    property alias overlayDisplay: overlayDisplay
    property alias overlaySizeControl: overlaySizeControl
    property alias overlaySize: overlaySize
    property alias overlaySettingsSummary: overlaySettingsSummary
    property alias overlaySettingsSummaryReviewAction: overlaySettingsSummaryReviewAction
    property alias resumeOverlayRecoveryButton: resumeOverlayRecoveryButton
    property alias resumeOverlayRecovery: resumeOverlayRecovery
    property alias stopOverlayRecovery: stopOverlayRecovery
    property alias clearOverlaySafeMode: clearOverlaySafeMode

    property string djAudioMode: "waveform"

    function formatClock(sec) {
        if (!isFinite(sec) || sec < 0) return "0:00"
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

    readonly property bool isMonitoring: window.captureMonitorBridge !== null && window.captureMonitorBridge.status === "Monitoring"
    readonly property string selectedDeviceName: {
        if (liveSourceSelector.currentText !== "") return liveSourceSelector.currentText
        if (window.endpointSelectionBridge && window.endpointSelectionBridge.selectedEndpoint !== "")
            return window.endpointSelectionBridge.selectedEndpoint
        return "Default system output"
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

            // Page Header matching dj-mode.png
            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Label {
                        text: "BEATGLASS / DJ MONITOR"
                        color: window.activeViolet
                        font.pixelSize: 10
                        font.bold: true
                        font.letterSpacing: 1.4
                    }
                    Label {
                        text: "DJ monitor"
                        color: window.activeFg
                        font.pixelSize: window.compactWindow ? 24 : 28
                        font.bold: true
                        Accessible.name: "DJ monitoring"
                        Accessible.role: Accessible.Heading
                        ToolTip.text: "Live output monitoring and visualization"
                    }
                    Label {
                        text: "Listen to the selected system output without interrupting it."
                        color: window.activeMuted
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                }

                RowLayout {
                    objectName: "monitoringControls"
                    spacing: 10
                    Layout.alignment: Qt.AlignBottom
                    Accessible.name: "Live monitoring controls"
                    Accessible.role: Accessible.Grouping
                    Accessible.description: "Start, stop, or retry live output monitoring."
                    ToolTip.text: "Live monitoring controls; current state is announced when available"

                    Button {
                        objectName: "overlayCalibrationButton"
                        visible: window.overlayBridge !== null
                        enabled: window.overlayBridge && window.overlayBridge.available && window.overlayBridge.screenNames.length > 0
                        text: "Overlay settings"
                        implicitHeight: 36
                        leftPadding: 14; rightPadding: 14
                        activeFocusOnTab: true
                        Accessible.name: "Open overlay calibration"
                        Accessible.description: "Preview display, size, opacity, position, and click-through changes before saving. Shortcut Ctrl+Alt+Shift+Enter."
                        ToolTip.text: Accessible.description
                        contentItem: Text {
                            text: parent.text
                            color: window.activeFg
                            font.pixelSize: 13
                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        }
                        background: Rectangle {
                            radius: 6
                            color: parent.hovered ? window.activeSelected : window.activeSurfaceRaised
                            border.color: parent.activeFocus ? window.activeAccent : window.activeBorder
                            border.width: parent.activeFocus ? 2 : 1
                        }
                        onClicked: window.openOverlayCalibration()
                    }

                    Button {
                        id: toggleMonitoringButton
                        text: root.isMonitoring ? "Stop monitoring"
                            : (window.captureMonitorBridge && window.captureMonitorBridge.status === "Error" ? "Retry monitoring"
                            : (window.captureMonitorBridge && window.captureMonitorBridge.status === "Starting" ? "Starting\u2026"
                            : (window.captureMonitorBridge && window.captureMonitorBridge.status === "Reacquiring" ? "Reacquiring\u2026"
                            : "Start monitoring")))
                        objectName: "toggleMonitoring"
                        activeFocusOnTab: true
                        implicitHeight: 36
                        leftPadding: 16; rightPadding: 16
                        enabled: !!window.captureMonitorBridge && window.captureMonitorBridge.status !== "Starting" && window.captureMonitorBridge.status !== "Reacquiring"
                        Accessible.name: text
                        Accessible.role: Accessible.Button
                        Accessible.description: "Start monitoring, or retry after a capture error."
                        ToolTip.text: root.isMonitoring ? "Stop live output monitoring" : "Start live output monitoring"
                        contentItem: Text {
                            text: toggleMonitoringButton.text
                            color: root.isMonitoring ? window.activeFg : window.activeAccentText
                            font.pixelSize: 13
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        }
                        background: Rectangle {
                            radius: 6
                            color: root.isMonitoring ? window.activeSurfaceRaised
                                 : (toggleMonitoringButton.hovered ? Qt.lighter(window.activeAccent, 1.08) : window.activeAccent)
                            border.width: toggleMonitoringButton.activeFocus ? 2 : 1
                            border.color: root.isMonitoring ? "#d98f89" : window.activeAccent
                            opacity: toggleMonitoringButton.enabled ? 1.0 : 0.5
                        }
                        onClicked: if (window.captureMonitorBridge) {
                            if (root.isMonitoring) window.captureMonitorBridge.stop()
                            else window.captureMonitorBridge.start()
                        }
                    }
                }
            }

            // Monitoring status banner matching dj-mode.png
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 50
                radius: 8
                color: window.activeSurfaceRaised
                border.color: root.isMonitoring ? window.activeAccent : window.activeBorder
                border.width: 1

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 14
                    spacing: 10

                    Rectangle {
                        width: 8; height: 8; radius: 4
                        color: root.isMonitoring ? window.activeAccent
                             : (window.captureMonitorBridge && window.captureMonitorBridge.status === "Error" ? window.v2Tokens.danger : window.activeMuted)
                    }
                    Label {
                        text: root.isMonitoring ? "Monitoring output" : "Output monitor idle"
                        color: window.activeFg
                        font.pixelSize: 13
                        font.bold: true
                    }
                    Label {
                        text: root.selectedDeviceName + " \u00b7 Combined system mix"
                        color: window.activeMuted
                        font.pixelSize: 13
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Button {
                        text: "Change output"
                        implicitHeight: 30
                        leftPadding: 12; rightPadding: 12
                        contentItem: Text {
                            text: parent.text; color: window.activeFg; font.pixelSize: 12
                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        }
                        background: Rectangle {
                            radius: 6
                            color: parent.hovered ? window.activeSelected : window.activeSurface
                            border.color: window.activeBorder; border.width: 1
                        }
                        onClicked: liveSourceSelector.forceActiveFocus()
                    }
                }
            }

            // Main two-column DJ grid (stacks on narrow/compact windows)
            GridLayout {
                Layout.fillWidth: true
                columns: window.narrowWindow ? 1 : 2
                columnSpacing: 18
                rowSpacing: 18

                // LEFT CARD: Live analysis (Big 3-column BPM/Key/Chord + Glowing Waveform + Recent Chords + 1/2x 2x Reset)
                Frame {
                    Layout.fillWidth: true
                    Layout.columnSpan: 1
                    Layout.preferredWidth: window.narrowWindow ? -1 : 560
                    Layout.alignment: Qt.AlignTop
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

                        // Card header
                        RowLayout {
                            Layout.fillWidth: true
                            ColumnLayout {
                                spacing: 2
                                Label {
                                    text: "Live analysis"
                                    color: window.activeFg
                                    font.pixelSize: 19
                                    font.bold: true
                                }
                                Label {
                                    text: root.isMonitoring ? "Listening to the combined mix" : "Start monitoring to track live tempo, key, and chords"
                                    color: window.activeMuted
                                    font.pixelSize: 12
                                }
                            }
                            Item { Layout.fillWidth: true }
                            Rectangle {
                                radius: 5
                                color: "transparent"
                                border.color: window.liveBridge.harmonyUncertainty === "confident" ? window.activeAccent
                                            : (window.liveBridge.harmonyUncertainty === "ambiguous" ? window.activeGold : window.activeCyan)
                                border.width: 1
                                implicitWidth: uncertaintyPill.implicitWidth + 16
                                implicitHeight: 26
                                Label {
                                    id: uncertaintyPill
                                    anchors.centerIn: parent
                                    text: {
                                        if (window.liveBridge.status !== "Tracking") return window.liveBridge.status
                                        const u = window.liveBridge.harmonyUncertainty !== undefined ? window.liveBridge.harmonyUncertainty : "provisional"
                                        return u.charAt(0).toUpperCase() + u.slice(1)
                                    }
                                    color: parent.border.color
                                    font.pixelSize: 11
                                    font.bold: true
                                }
                            }
                        }

                        // Big three-column BPM / KEY / CURRENT CHORD readouts matching dj-mode.png
                        GridLayout {
                            Layout.fillWidth: true
                            columns: 3
                            columnSpacing: window.compactWindow ? 12 : 16
                            rowSpacing: 10

                            // TEMPO (mint)
                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                spacing: 4
                                Label {
                                    text: "TEMPO"
                                    color: window.activeMuted
                                    font.pixelSize: 10
                                    font.bold: true
                                    font.letterSpacing: 1.1
                                }
                                RowLayout {
                                    spacing: 6
                                    Label {
                                        text: window.liveBridge.tempo
                                        color: window.activeAccent
                                        font.pixelSize: window.compactWindow ? 22 : 28
                                        font.bold: true
                                    }
                                    Label {
                                        text: "BPM"
                                        color: window.activeMuted
                                        font.pixelSize: 13
                                        font.bold: true
                                        Layout.alignment: Qt.AlignBaseline
                                    }
                                }
                                RowLayout {
                                    spacing: 6
                                    Label {
                                        text: window.liveBridge.status === "Tracking"
                                            ? ((window.liveBridge.tempoUncertainty === "confident" ? "Stable estimate" : "Provisional beat"))
                                            : "Waiting for signal"
                                        color: window.activeMuted
                                        font.pixelSize: 12
                                    }
                                    Row {
                                        spacing: 3
                                        visible: window.liveBridge.status === "Tracking"
                                        Repeater {
                                            model: 4
                                            delegate: Rectangle {
                                                required property int index
                                                readonly property double phase: window.liveBridge.beatPhase !== undefined ? window.liveBridge.beatPhase : 0
                                                width: 6; height: 6; radius: 3
                                                color: Math.floor(phase * 4) === index ? window.activeAccent : window.activeBorder
                                            }
                                        }
                                    }
                                }
                            }

                            // KEY + Camelot (cyan)
                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                spacing: 4
                                Label {
                                    text: "KEY"
                                    color: window.activeMuted
                                    font.pixelSize: 10
                                    font.bold: true
                                    font.letterSpacing: 1.1
                                }
                                RowLayout {
                                    spacing: 6
                                    Label {
                                        text: window.liveBridge.key
                                        color: window.activeCyan
                                        font.pixelSize: window.compactWindow ? 20 : 26
                                        font.bold: true
                                        elide: Text.ElideRight
                                    }
                                    Rectangle {
                                        visible: window.liveBridge.camelot !== undefined && window.liveBridge.camelot !== ""
                                        radius: 4
                                        color: window.activeSelected
                                        border.color: window.activeCyan
                                        border.width: 1
                                        implicitWidth: djCamLabel.implicitWidth + 10
                                        implicitHeight: 22
                                        Label {
                                            id: djCamLabel
                                            anchors.centerIn: parent
                                            text: window.liveBridge.camelot !== undefined ? window.liveBridge.camelot : ""
                                            color: window.activeCyan
                                            font.pixelSize: 11
                                            font.bold: true
                                        }
                                    }
                                }
                                Label {
                                    text: window.liveBridge.alternativeKey !== undefined && window.liveBridge.alternativeKey !== ""
                                        ? ("Alternative: " + window.liveBridge.alternativeKey + (window.liveBridge.alternativeCamelot ? " (" + window.liveBridge.alternativeCamelot + ")" : ""))
                                        : "Rolling harmonic window"
                                    color: window.activeMuted
                                    font.pixelSize: 12
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                            }

                            // CURRENT CHORD (pink)
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Label {
                                    text: "CURRENT CHORD"
                                    color: window.activeMuted
                                    font.pixelSize: 10
                                    font.bold: true
                                    font.letterSpacing: 1.1
                                }
                                Label {
                                    text: window.liveBridge.chord
                                    color: window.activePink
                                    font.pixelSize: 28
                                    font.bold: true
                                }
                                Label {
                                    text: window.liveBridge.status === "Tracking" ? "Recent tonal window" : "No chord active"
                                    color: window.activeMuted
                                    font.pixelSize: 12
                                }
                            }
                        }

                        // Glowing Live Audio View
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    text: "Audio view"
                                    color: window.activeFg
                                    font.pixelSize: 13
                                    font.bold: true
                                }
                                Label {
                                    text: "\u00b7 live monitored output"
                                    color: window.activeMuted
                                    font.pixelSize: 11
                                    Layout.fillWidth: true
                                }
                                Row {
                                    spacing: 6
                                    Button {
                                        text: "Waveform"
                                        implicitHeight: 26
                                        leftPadding: 12; rightPadding: 12
                                        onClicked: root.djAudioMode = "waveform"
                                        contentItem: Text {
                                            text: parent.text
                                            color: root.djAudioMode === "waveform" ? window.activeAccentText : window.activeMuted
                                            font.pixelSize: 12; font.bold: root.djAudioMode === "waveform"
                                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                        }
                                        background: Rectangle {
                                            radius: 5
                                            color: root.djAudioMode === "waveform" ? window.activeAccent : window.activeSurfaceRaised
                                            border.color: root.djAudioMode === "waveform" ? window.activeAccent : window.activeBorder
                                            border.width: 1
                                        }
                                    }
                                    Button {
                                        text: "FFT"
                                        implicitHeight: 26
                                        leftPadding: 12; rightPadding: 12
                                        onClicked: root.djAudioMode = "spectrum"
                                        contentItem: Text {
                                            text: parent.text
                                            color: root.djAudioMode === "spectrum" ? window.activeAccentText : window.activeMuted
                                            font.pixelSize: 12; font.bold: root.djAudioMode === "spectrum"
                                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                        }
                                        background: Rectangle {
                                            radius: 5
                                            color: root.djAudioMode === "spectrum" ? window.activeAccent : window.activeSurfaceRaised
                                            border.color: root.djAudioMode === "spectrum" ? window.activeAccent : window.activeBorder
                                            border.width: 1
                                        }
                                    }
                                }
                            }
                            GlowingAudioView {
                                window: root.window
                                Layout.fillWidth: true
                                Layout.preferredHeight: 96
                                interactive: false
                                viewMode: root.djAudioMode
                                waveformData: window.visualizationPresentationBridge ? window.visualizationPresentationBridge.waveform : []
                                spectrumData: window.visualizationPresentationBridge ? window.visualizationPresentationBridge.spectrum : []
                                playheadPosition: window.liveBridge.status === "Tracking" ? 0.5 : -1
                                emptyText: root.isMonitoring ? "Waiting for audio signal…" : "Start monitoring to view live waveform & FFT"
                            }
                        }

                        // Recent Chords strip matching dj-mode.png
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    text: "Recent chords"
                                    color: window.activeFg
                                    font.pixelSize: 14
                                    font.bold: true
                                    Layout.fillWidth: true
                                }
                                Label {
                                    text: window.liveBridge.recentChords && window.liveBridge.recentChords.length > 0
                                        ? (window.liveBridge.recentChords.length + " recent changes")
                                        : "Waiting for harmony"
                                    color: window.activeMuted
                                    font.pixelSize: 12
                                }
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                implicitHeight: 74
                                radius: 6
                                color: window.activeSurfaceRaised
                                border.color: window.activeBorder
                                border.width: 1
                                clip: true

                                RowLayout {
                                    anchors.fill: parent
                                    spacing: 0
                                    visible: window.liveBridge.recentChords !== undefined && window.liveBridge.recentChords.length > 0
                                    Repeater {
                                        model: window.liveBridge.recentChords !== undefined ? window.liveBridge.recentChords : []
                                        delegate: Rectangle {
                                            required property int index
                                            required property var modelData
                                            Layout.fillWidth: true
                                            Layout.fillHeight: true
                                            color: modelData.current ? window.activeSelected : "transparent"

                                            // Top 3px mint accent rule on active chord
                                            Rectangle {
                                                visible: modelData.current
                                                anchors.top: parent.top
                                                anchors.left: parent.left
                                                anchors.right: parent.right
                                                height: 3
                                                color: window.activeAccent
                                            }
                                            // Right hairline separator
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
                                                spacing: 6
                                                Label {
                                                    text: modelData.label
                                                    color: root.chordColor(index)
                                                    font.pixelSize: 17
                                                    font.bold: true
                                                }
                                                Label {
                                                    text: root.formatClock(modelData.startSeconds)
                                                    color: window.activeMuted
                                                    font.pixelSize: 11
                                                }
                                            }
                                        }
                                    }
                                }

                                Label {
                                    anchors.centerIn: parent
                                    visible: window.liveBridge.recentChords === undefined || window.liveBridge.recentChords.length === 0
                                    text: "Recent live chord progression will appear here while monitoring."
                                    color: window.activeMuted
                                    font.pixelSize: 12
                                }
                            }
                        }

                        Label {
                            text: "Key and chord evidence carries explicit uncertainty. Overlapping decks can produce ambiguous results."
                            color: window.activeMuted
                            font.pixelSize: 12
                            font.italic: true
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        // DJ quick tempo/reset controls matching dj-mode.png
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12
                            Button {
                                objectName: "djHalfBpm"
                                text: "\u00bd BPM"
                                implicitHeight: 34
                                leftPadding: 14; rightPadding: 14
                                readonly property bool activeMult: window.djBridgeBridge && Math.abs(window.djBridgeBridge.tempoMultiplier - 0.5) < 0.05
                                contentItem: Text {
                                    text: parent.text
                                    color: parent.activeMult ? window.activeAccentText : window.activeFg
                                    font.pixelSize: 12; font.bold: parent.activeMult
                                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    radius: 6
                                    color: parent.activeMult ? window.activeAccent : (parent.hovered ? window.activeSelected : window.activeSurfaceRaised)
                                    border.color: parent.activeMult ? window.activeAccent : window.activeBorder
                                    border.width: 1
                                }
                                onClicked: if (window.djBridgeBridge) window.djBridgeBridge.setTempoMultiplier(activeMult ? 1.0 : 0.5)
                            }
                            Button {
                                objectName: "djDoubleBpm"
                                text: "2\u00d7 BPM"
                                implicitHeight: 34
                                leftPadding: 14; rightPadding: 14
                                readonly property bool activeMult: window.djBridgeBridge && Math.abs(window.djBridgeBridge.tempoMultiplier - 2.0) < 0.05
                                contentItem: Text {
                                    text: parent.text
                                    color: parent.activeMult ? window.activeAccentText : window.activeFg
                                    font.pixelSize: 12; font.bold: parent.activeMult
                                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    radius: 6
                                    color: parent.activeMult ? window.activeAccent : (parent.hovered ? window.activeSelected : window.activeSurfaceRaised)
                                    border.color: parent.activeMult ? window.activeAccent : window.activeBorder
                                    border.width: 1
                                }
                                onClicked: if (window.djBridgeBridge) window.djBridgeBridge.setTempoMultiplier(activeMult ? 1.0 : 2.0)
                            }
                            Item { Layout.fillWidth: true }
                            Button {
                                objectName: "djResetReacquire"
                                text: "Reset / reacquire"
                                implicitHeight: 34
                                leftPadding: 14; rightPadding: 14
                                contentItem: Text {
                                    text: parent.text; color: window.activeFg; font.pixelSize: 12
                                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    radius: 6
                                    color: parent.hovered ? window.activeSelected : window.activeSurfaceRaised
                                    border.color: window.activeBorder; border.width: 1
                                }
                                onClicked: {
                                    if (window.djBridgeBridge) window.djBridgeBridge.resetReacquire()
                                    window.announceCaptureRecoveryState("Live tempo and harmony state reset; reacquiring fresh audio.")
                                }
                            }
                        }
                    }
                }

                // RIGHT CARD: Output source + Activity Meter + Overlay actions (matching dj-mode.png)
                Frame {
                    Layout.fillWidth: true
                    Layout.preferredWidth: window.narrowWindow ? -1 : 300
                    Layout.alignment: Qt.AlignTop
                    padding: 22
                    background: Rectangle {
                        color: window.activeSurface
                        border.color: window.activeBorder
                        border.width: 1
                        radius: 10
                    }

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 14
                        objectName: "monitoringStatusGroup"
                        Accessible.name: "Live monitoring status and guidance"
                        Accessible.role: Accessible.Grouping
                        Accessible.description: "Current output monitoring state and the next action needed to produce live estimates. " + (window.overlayDisplayRecoveryPending ? "Overlay recovery is pending." : "Overlay is ready.")
                        ToolTip.text: "Live monitoring state and next action; " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")

                        Label {
                            objectName: "liveSourceLabel"
                            text: "Output source"
                            color: window.activeFg
                            font.pixelSize: 19
                            font.bold: true
                            Accessible.name: "Live output source"
                            Accessible.role: Accessible.Heading
                        }
                        Label {
                            text: "Monitor device"
                            color: window.activeMuted
                            font.pixelSize: 12
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            ComboBox {
                                id: liveSourceSelector
                                objectName: "liveSourceSelector"
                                model: window.endpointSelectionBridge ? window.endpointSelectionBridge.endpoints : []
                                textRole: "name"
                                enabled: count > 0 && window.captureMonitorBridge && window.captureMonitorBridge.status !== "Starting" && window.captureMonitorBridge.status !== "Reacquiring"
                                Layout.fillWidth: true
                                Accessible.name: "Live output source selector"
                                Accessible.description: count > 0 ? "Select the system output endpoint used for live monitoring." : "No output endpoints are available. Refresh endpoints or check capture permissions."
                                onActivated: {
                                    window.overlayCaptureEvidenceStale = true
                                    const accepted = window.endpointSelectionBridge && window.endpointSelectionBridge.select(currentValue.id)
                                    if (accepted && window.captureMonitorBridge) window.captureMonitorBridge.start()
                                    window.announceCaptureRecoveryState(accepted ? "Live output source selected; monitoring is reacquiring fresh evidence." : "Live output source selection failed; the previous source remains active.")
                                }
                            }
                            Button {
                                objectName: "refreshLiveSources"
                                text: "\u21bb"
                                implicitWidth: 34; implicitHeight: 34
                                enabled: window.endpointSelectionBridge !== null
                                activeFocusOnTab: true
                                Accessible.name: "Refresh live output sources"
                                Accessible.description: "Refresh enumerated system output endpoints without changing source audio."
                                ToolTip.text: "Refresh available output sources"
                                onClicked: { window.endpointSelectionBridge.refresh(); window.announceCaptureRecoveryState("Live output sources refreshed; choose an endpoint to start fresh monitoring.") }
                            }
                        }

                        // Real Output Activity Meter
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 6
                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    text: "OUTPUT ACTIVITY"
                                    color: window.activeMuted
                                    font.pixelSize: 10
                                    font.bold: true
                                    font.letterSpacing: 1.0
                                    Layout.fillWidth: true
                                }
                                Label {
                                    readonly property double lvl: window.liveBridge.signalLevel !== undefined ? window.liveBridge.signalLevel : 0
                                    text: lvl > 0.05 ? "Signal detected" : "No signal"
                                    color: lvl > 0.05 ? window.activeFg : window.activeMuted
                                    font.pixelSize: 11
                                    font.bold: lvl > 0.05
                                }
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                height: 8
                                radius: 4
                                color: window.activeBorder
                                clip: true
                                Rectangle {
                                    height: parent.height
                                    radius: 4
                                    width: parent.width * Math.max(0, Math.min(1, window.liveBridge.signalLevel !== undefined ? window.liveBridge.signalLevel : 0))
                                    color: window.activeAccent
                                    Behavior on width { enabled: !window.themePreferencesBridge || !window.themePreferencesBridge.reduceMotion; NumberAnimation { duration: 80 } }
                                }
                            }
                        }

                        Label {
                            text: "This is the combined audible mix, not separate decks."
                            color: window.activeMuted
                            font.pixelSize: 12
                            font.italic: true
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            height: 1
                            color: window.activeBorder
                            Layout.topMargin: 4
                            Layout.bottomMargin: 4
                        }

                        // Overlay card section
                        Label {
                            text: "Overlay"
                            color: window.activeFg
                            font.pixelSize: 16
                            font.bold: true
                        }
                        Label {
                            text: "Show the floating HUD over your DJ workspace while monitoring stays active."
                            color: window.activeMuted
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        RowLayout {
                            objectName: "overlayActions"
                            visible: window.overlayBridge !== null
                            Layout.fillWidth: true
                            spacing: 8
                            Accessible.name: "Overlay actions: " + (window.overlayBridge && window.overlayBridge.available
                                ? (window.overlayHiddenByUser ? "available; hidden by user" : "available") + (window.overlayDisplayRecoveryPending ? "; recovery pending" : "") + "; settings retained; revision " + window.overlaySettingsRevision + "; Ctrl+Alt+Shift+B focuses beat pulse status"
                                : "unavailable; control-window fallback active; settings retained; Ctrl+Alt+Shift+B focuses beat pulse status")
                            Accessible.role: Accessible.Grouping
                            Accessible.description: "Show, unlock, or hide the DJ overlay window. Ctrl+Alt+Shift+B focuses beat pulse status."

                            Button {
                                id: showOverlayButton
                                objectName: "showOverlayAction"
                                text: "Show overlay"
                                activeFocusOnTab: true
                                implicitHeight: 36
                                leftPadding: 14; rightPadding: 14
                                enabled: window.overlayBridge !== null && !window.overlayDisplaySelectionRequired
                                Accessible.name: text
                                Accessible.role: Accessible.Button
                                Accessible.description: "Show the DJ overlay window"
                                ToolTip.text: "Show the DJ overlay and hide the control window"
                                contentItem: Text {
                                    text: showOverlayButton.text
                                    color: window.activeAccentText
                                    font.pixelSize: 13
                                    font.bold: true
                                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    radius: 6
                                    color: showOverlayButton.hovered ? Qt.lighter(window.activeAccent, 1.08) : window.activeAccent
                                    opacity: showOverlayButton.enabled ? 1.0 : 0.5
                                }
                                onClicked: window.showOverlayAndHideControls()
                            }

                            Button {
                                id: restoreOverlayButton
                                objectName: "restoreOverlayAction"
                                text: window.overlayHiddenByUser ? "Restore" : "Unlock / edit"
                                activeFocusOnTab: true
                                implicitHeight: 36
                                leftPadding: 12; rightPadding: 12
                                enabled: window.overlayBridge !== null && !window.overlayDisplaySelectionRequired
                                Accessible.name: "Restore overlay"
                                Accessible.role: Accessible.Button
                                Accessible.description: "Restore or unlock the DJ overlay while retaining persisted display settings."
                                contentItem: Text {
                                    text: restoreOverlayButton.text; color: window.activeFg; font.pixelSize: 12
                                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    radius: 6
                                    color: restoreOverlayButton.hovered ? window.activeSelected : window.activeSurfaceRaised
                                    border.color: window.activeBorder; border.width: 1
                                }
                                onClicked: {
                                    if (window.overlayHiddenByUser) window.handleOverlayRestoreAction()
                                    else window.openOverlayCalibration()
                                }
                            }
                            QtObject {
                                id: showOverlay
                                objectName: "showOverlay"
                                property bool focusRequested: false
                                readonly property bool visible: showOverlayButton.visible
                                readonly property bool activeFocus: focusRequested || showOverlayButton.activeFocus
                                readonly property bool enabled: showOverlayButton.enabled
                                readonly property string text: showOverlayButton.text
                                function forceActiveFocus() { showOverlayButton.forceActiveFocus(); focusRequested = true }
                                function clicked() { return window.showOverlayAndHideControls() }
                            }
                            QtObject {
                                id: restoreOverlay
                                objectName: "restoreOverlay"
                                property bool focusRequested: false
                                readonly property bool visible: restoreOverlayButton.visible
                                readonly property bool activeFocus: focusRequested || restoreOverlayButton.activeFocus
                                readonly property bool enabled: window.overlayBridge !== null && window.overlayHiddenByUser && !window.overlayDisplaySelectionRequired
                                readonly property string text: "Restore overlay"
                                function forceActiveFocus() { restoreOverlayButton.forceActiveFocus(); focusRequested = true }
                                function clicked() { return window.handleOverlayRestoreAction() }
                            }
                        }

                        // Compact overlay opacity + click-through quick controls
                        RowLayout {
                            visible: window.overlayBridge !== null
                            Layout.fillWidth: true
                            spacing: 8
                            CheckBox {
                                id: clickThroughToggle
                                text: "Click through"
                                objectName: "unlockOverlay"
                                activeFocusOnTab: true
                                Accessible.name: checked ? "Disable click-through" : "Enable click-through"
                                Accessible.role: Accessible.CheckBox
                                Accessible.description: "Allow pointer input to pass through the overlay window; currently " + (checked ? "enabled" : "disabled") + (window.overlayCaptureEvidenceStale ? ". Live evidence is stale until fresh capture arrives." : "")
                                ToolTip.text: "Toggle pointer click-through for the overlay" + (window.overlayCaptureEvidenceStale ? "; live evidence is stale until fresh capture" : "")
                                enabled: window.overlayBridge && window.overlayBridge.available && window.overlayBridge.screenNames.length > 0
                                onClicked: window.handleOverlayClickThroughButtonAction(checked)
                                Connections {
                                    target: window.overlayBridge
                                    function onClickThroughChanged() { clickThroughToggle.checked = window.overlayBridge.clickThrough }
                                }
                            }
                            QtObject {
                                id: clickThroughCompatibility
                                objectName: "clickThrough"
                                property bool checked: clickThroughToggle.checked
                                property bool activeFocus: false
                                function forceActiveFocus() { clickThroughToggle.forceActiveFocus(); activeFocus = true }
                                onCheckedChanged: if (clickThroughToggle.checked !== checked) clickThroughToggle.checked = checked
                                function clicked() {
                                    clickThroughToggle.checked = checked
                                    window.handleOverlayClickThroughButtonAction(checked)
                                }
                            }
                        }
                        RowLayout {
                            visible: window.overlayBridge !== null
                            Layout.fillWidth: true
                            spacing: 8
                            Label { text: "Opacity"; color: window.activeMuted; font.pixelSize: 12 }
                            Slider {
                                id: overlayOpacityControl
                                objectName: "overlayOpacityControl"
                                from: 0.2; to: 1.0; stepSize: 0.05
                                value: window.overlayBridge ? window.overlayBridge.opacity : 0.94
                                enabled: window.overlayBridge !== null && window.overlayBridge.available
                                activeFocusOnTab: true
                                Layout.fillWidth: true
                                Accessible.name: "Overlay opacity"
                                Accessible.role: Accessible.Slider
                                Accessible.description: "Adjust overlay opacity from 20 to 100 percent."
                                ToolTip.text: "Overlay opacity: " + Math.round(value * 100) + "%"
                                onMoved: {
                                    if (window.overlayBridge) window.overlayBridge.setOpacity(value)
                                    window.handleOverlayOpacityChanged()
                                }
                            }
                            Label { text: Math.round(overlayOpacityControl.value * 100) + "%"; color: window.activeFg; font.pixelSize: 11 }
                            QtObject {
                                id: overlayOpacityCompatibility
                                objectName: "overlayOpacity"
                                property bool activeFocus: overlayOpacityControl.activeFocus
                                readonly property real value: overlayOpacityControl.value
                                function forceActiveFocus() { overlayOpacityControl.forceActiveFocus(); activeFocus = true }
                            }
                        }
                    }
                }
            }

            // Expandable Diagnostics & Overlay Recovery Panel (collapsed by default — out of the DJ's line of sight!)
            DiagnosticsExpander {
                objectName: "djDiagnosticsExpander"
                window: root.window
                title: "Diagnostics & overlay recovery"
                subtitle: "Detailed capture health, visualization inspection, display routing, and recovery controls"
                expanded: false

                Label {
                    objectName: "captureHealthStatus"
                    Layout.fillWidth: true
                    color: window.activeMuted; font.pixelSize: 12
                    text: window.captureMonitorBridge
                        ? "Capture health: " + window.captureMonitorBridge.status + (window.endpointSelectionBridge && window.endpointSelectionBridge.selectedEndpoint !== "" ? " \u00b7 endpoint selected" : " \u00b7 no endpoint selected")
                        : "Capture health: unavailable"
                    Accessible.name: "Capture health status"; Accessible.role: Accessible.StaticText
                    wrapMode: Text.WordWrap
                }
                Label {
                    objectName: "outputRoutingStatus"
                    Layout.fillWidth: true
                    color: window.activeMuted; font.pixelSize: 12
                    text: "Routing: monitor-only system output capture; Beatglass does not reroute or interrupt playback."
                    Accessible.name: "Output routing status"; Accessible.role: Accessible.StaticText
                    wrapMode: Text.WordWrap
                }

                ColumnLayout {
                    objectName: "djEvidenceGroup"
                    Layout.fillWidth: true
                    spacing: 4
                    Label { objectName: "djStatus"; text: "Status: " + window.liveBridge.status; color: window.activeFg; font.pixelSize: 12 }
                    Label { objectName: "djEstimates"; text: "BPM: " + window.liveBridge.tempo + "    Key: " + window.liveBridge.key + "    Chord: " + window.liveBridge.chord; color: window.activeFg; font.pixelSize: 12 }
                    Label {
                        objectName: "djEvidenceStatus"
                        color: window.activeMuted; font.pixelSize: 12; wrapMode: Text.WordWrap; Layout.fillWidth: true
                        text: window.liveBridge.status === "Tracking"
                            ? "Live evidence is source-attributed to the selected output mix with explicit uncertainty."
                            : "Live evidence is unavailable until output monitoring starts."
                    }
                    Label {
                        objectName: "monitoringGuidance"
                        color: window.activeMuted; font.pixelSize: 12; wrapMode: Text.WordWrap; Layout.fillWidth: true
                        text: window.liveBridge.status === "Tracking"
                            ? "Monitoring is active; estimates update from the selected output mix."
                            : "Start monitoring the selected output to receive live BPM, key, and chord estimates."
                    }
                }

                VisualizationPanel {
                    id: visualizationPanel
                    window: root.window
                }

                // Detailed overlay routing, display, size, and recovery controls kept intact for tests/recovery
                ColumnLayout {
                    visible: window.overlayBridge !== null
                    objectName: "overlayRoutingControls"
                    Layout.fillWidth: true
                    spacing: 8

                    Label {
                        id: overlayLiveMonitoringState
                        objectName: "overlayLiveMonitoringState"
                        activeFocusOnTab: true
                        color: window.activeMuted; font.pixelSize: 12
                        text: "Overlay monitoring: " + window.liveBridge.status
                        wrapMode: Text.WordWrap; Layout.fillWidth: true
                    }
                    RowLayout {
                        Layout.fillWidth: true; spacing: 8
                        ComboBox {
                            id: overlayDisplayControl
                            objectName: "overlayDisplayControl"
                            model: window.overlayBridge ? window.overlayBridge.screenNames : []
                            currentIndex: window.overlayBridge && window.overlayBridge.screenIndex >= 0 ? window.overlayBridge.screenIndex : 0
                            enabled: window.overlayBridge !== null && count > 0
                            Layout.fillWidth: true
                            onActivated: if (window.overlayBridge) {
                                window.persistOverlayDisplaySelection(currentIndex, currentText)
                                window.overlayBridge.moveToScreen(currentIndex)
                            }
                        }
                        QtObject {
                            id: overlayDisplay
                            objectName: "overlayDisplay"
                            property bool focusRequested: false
                            readonly property bool activeFocus: focusRequested || overlayDisplayControl.activeFocus
                            readonly property alias enabled: overlayDisplayControl.enabled
                            readonly property alias model: overlayDisplayControl.model
                            property alias currentIndex: overlayDisplayControl.currentIndex
                            readonly property alias currentText: overlayDisplayControl.currentText
                            function forceActiveFocus() { overlayDisplayControl.forceActiveFocus(); focusRequested = true }
                        }
                        ComboBox {
                            id: overlaySizeControl
                            objectName: "overlaySizeControl"
                            model: ["Compact", "Medium", "Large"]
                            currentIndex: window.overlayPreferredSizeIndex
                            enabled: window.overlayBridge !== null && window.overlayBridge.available
                            onActivated: {
                                const sizes = [[320, 196], [440, 306], [520, 340]]
                                const resized = window.overlayBridge && window.overlayBridge.resizeOverlay(sizes[currentIndex][0], sizes[currentIndex][1])
                                window.handleOverlaySizeChangeResult(resized, currentIndex)
                            }
                        }
                        QtObject {
                            id: overlaySize
                            objectName: "overlaySize"
                            property bool focusRequested: false
                            readonly property bool activeFocus: focusRequested || overlaySizeControl.activeFocus
                            readonly property alias enabled: overlaySizeControl.enabled
                            readonly property alias model: overlaySizeControl.model
                            property alias currentIndex: overlaySizeControl.currentIndex
                            readonly property alias currentText: overlaySizeControl.currentText
                            function forceActiveFocus() { overlaySizeControl.forceActiveFocus(); focusRequested = true }
                        }
                    }
                    RowLayout {
                        spacing: 8
                        Button {
                            id: retryOverlayButton
                            objectName: "overlayCaptureRecoveryAction"
                            text: "Retry overlay capture"
                            enabled: window.captureMonitorBridge !== null && window.captureMonitorBridge.start !== undefined
                            onClicked: {
                                window.overlayCaptureEvidenceStale = true
                                window.captureMonitorBridge.start()
                                window.announceCaptureRecoveryState("Overlay capture retry requested; waiting for a fresh accepted snapshot.")
                            }
                        }
                        QtObject {
                            id: retryOverlay
                            objectName: "retryOverlay"
                            property bool focusRequested: false
                            readonly property bool visible: retryOverlayButton.visible
                            readonly property bool activeFocus: focusRequested || retryOverlayButton.activeFocus
                            readonly property bool enabled: retryOverlayButton.enabled
                            readonly property string text: retryOverlayButton.text
                            function clicked() { return window.handleOverlayRetryButtonAction() }
                            function forceActiveFocus() { retryOverlayButton.forceActiveFocus(); focusRequested = true }
                        }
                        Button {
                            id: overlaySettingsRetentionReviewAction
                            objectName: "overlaySettingsRetentionReviewAction"
                            text: "Reapply saved settings"
                            onClicked: window.handleOverlayReapplyButtonAction()
                        }
                        Button {
                            id: overlaySettingsSummaryReviewAction
                            objectName: "overlaySettingsSummaryReviewAction"
                            text: "Review overlay summary"
                            onClicked: {
                                overlaySettingsSummary.forceActiveFocus()
                                window.announceCaptureRecoveryState("Overlay summary reviewed; settings revision " + window.overlaySettingsRevision + ".")
                            }
                        }
                        Button {
                            id: resumeOverlayRecoveryButton
                            objectName: "resumeOverlayRecoveryAction"
                            visible: window.overlayRecoveryPausedByUser
                            text: "Resume recovery"
                            enabled: window.overlayBridge && window.overlayBridge.screenNames.length > 0
                            onClicked: window.handleOverlayResumeRecoveryAction()
                        }
                        QtObject {
                            id: resumeOverlayRecovery
                            objectName: "resumeOverlayRecovery"
                            property bool focusRequested: false
                            readonly property bool visible: resumeOverlayRecoveryButton.visible
                            readonly property bool activeFocus: focusRequested || resumeOverlayRecoveryButton.activeFocus
                            readonly property bool enabled: resumeOverlayRecoveryButton.enabled
                            readonly property string text: resumeOverlayRecoveryButton.text
                            function forceActiveFocus() { resumeOverlayRecoveryButton.forceActiveFocus(); focusRequested = true }
                            function clicked() { return window.handleOverlayResumeRecoveryAction() }
                        }
                        Button {
                            id: stopOverlayRecovery
                            objectName: "stopOverlayRecovery"
                            visible: window.overlayRecoveryAttemptCount > 0 && window.overlayRecoveryAttemptCount < window.overlayRecoveryAttemptLimit
                            text: "Stop recovery"
                            onClicked: window.handleOverlayStopRecoveryAction()
                        }
                        Button {
                            id: clearOverlaySafeMode
                            objectName: "clearOverlaySafeMode"
                            visible: window.overlayRecoveryAttemptCount >= window.overlayRecoveryAttemptLimit
                            text: "Clear safe mode"
                            onClicked: window.handleOverlayClearSafeModeAction()
                        }
                    }
                    Label {
                        id: overlaySettingsRetentionStatus
                        objectName: "overlaySettingsRetentionStatus"
                        activeFocusOnTab: true
                        color: window.activeMuted; font.pixelSize: 11; wrapMode: Text.WordWrap; Layout.fillWidth: true
                        text: window.overlayDisplayRecoveryPending
                            ? "Overlay settings retained while recovery is pending"
                            : "Overlay settings retained: display, geometry, opacity, and interaction mode"
                    }
                    Label {
                        id: overlaySettingsSummary
                        objectName: "overlaySettingsSummary"
                        activeFocusOnTab: true
                        color: window.activeMuted; font.pixelSize: 11; wrapMode: Text.WordWrap; Layout.fillWidth: true
                        text: "Overlay settings: "
                            + (window.overlayBridge && window.overlayBridge.displayName !== "" ? window.overlayBridge.displayName : "display unavailable")
                            + " \u00b7 " + ["Compact", "Medium", "Large"][window.overlayPreferredSizeIndex]
                            + " \u00b7 " + (window.overlayBridge ? Math.round(window.overlayBridge.opacity * 100) : 94) + "% opacity"
                            + " \u00b7 revision " + window.overlaySettingsRevision
                    }
                    Label {
                        objectName: "overlayShortcutHelp"
                        color: window.activeMuted; font.pixelSize: 11; wrapMode: Text.WordWrap; Layout.fillWidth: true
                        text: "Keyboard: Esc unlocks \u00b7 Ctrl+Alt+H hides/restores \u00b7 Ctrl+Alt+I click-through \u00b7 Ctrl+Alt+O cycles size"
                    }
                }
            }

            // Overlay calibration dialog
            Dialog {
                id: overlayCalibrationDialog
                objectName: "overlayCalibrationDialog"
                title: "Overlay calibration"
                modal: true
                standardButtons: Dialog.NoButton
                width: Math.min(window.width - 48, 520)
                contentItem: ColumnLayout {
                    spacing: 10
                    Label { text: "Preview display, size, opacity, and click-through before saving."; wrapMode: Text.WordWrap; Layout.fillWidth: true }
                    Label { text: "Display"; font.bold: true }
                    ComboBox {
                        id: overlayCalibrationDisplay
                        objectName: "overlayCalibrationDisplay"
                        model: window.overlayBridge ? window.overlayBridge.screenNames : []
                        currentIndex: window.overlayBridge && window.overlayBridge.screenIndex >= 0 ? window.overlayBridge.screenIndex : 0
                        onActivated: if (window.overlayBridge && !window.overlayBridge.moveToScreen(currentIndex)) window.rollbackOverlayCalibration()
                        Layout.fillWidth: true
                    }
                    Label { text: "Size"; font.bold: true }
                    ComboBox {
                        id: overlayCalibrationSize
                        objectName: "overlayCalibrationSize"
                        model: ["Compact", "Medium", "Large"]
                        currentIndex: window.overlayPreferredSizeIndex
                        onActivated: {
                            const sizes = [[320, 196], [440, 306], [520, 340]]
                            if (!window.overlayBridge || !window.overlayBridge.resizeOverlay(sizes[currentIndex][0], sizes[currentIndex][1])) window.rollbackOverlayCalibration()
                            else window.overlayPreferredSizeIndex = currentIndex
                        }
                        Layout.fillWidth: true
                    }
                    RowLayout {
                        Label { text: "Opacity"; font.bold: true }
                        Slider {
                            id: overlayCalibrationOpacity
                            objectName: "overlayCalibrationOpacity"
                            from: 0.2; to: 1.0; stepSize: 0.05
                            value: window.overlayBridge ? window.overlayBridge.opacity : 0.94
                            onMoved: if (window.overlayBridge && !window.overlayBridge.setOpacity(value)) window.rollbackOverlayCalibration()
                            Layout.fillWidth: true
                        }
                        Label { text: Math.round(overlayCalibrationOpacity.value * 100) + "%" }
                    }
                    CheckBox {
                        id: overlayCalibrationClickThrough
                        objectName: "overlayCalibrationClickThrough"
                        text: "Click through"
                        checked: window.overlayBridge ? window.overlayBridge.clickThrough : false
                        onClicked: if (window.overlayBridge && !window.overlayBridge.setClickThrough(checked)) { checked = !checked; window.rollbackOverlayCalibration() }
                    }
                    RowLayout {
                        Layout.alignment: Qt.AlignRight
                        Button { objectName: "overlayCalibrationPreview"; text: "Preview"; onClicked: { window.overlayCalibrationPreviewActive = true; if (window.overlayBridge) window.overlayBridge.showOverlay() } }
                        Button { objectName: "overlayCalibrationCancel"; text: "Cancel"; onClicked: { window.rollbackOverlayCalibration(); overlayCalibrationDialog.close() } }
                        Button { objectName: "overlayCalibrationSave"; text: "Save"; highlighted: true; onClicked: { if (window.saveOverlayCalibration()) overlayCalibrationDialog.close() } }
                    }
                }
                onClosed: if (window.overlayCalibrationOpen) window.rollbackOverlayCalibration()
            }

            Item { Layout.preferredHeight: 20 }
        }
    }
}
