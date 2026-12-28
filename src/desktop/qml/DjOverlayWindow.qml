import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Window {
    id: djOverlay
    objectName: "djOverlay"
    required property var window
    property alias overlaySurface: overlaySurface
    property alias beatPulse: beatPulse
    property alias hideOverlay: hideOverlay
    property alias overlayPulseStatus: overlayPulseStatus
    property alias overlayCaptureStatus: overlayCaptureStatus

    property string overlayAudioMode: "waveform"
    readonly property bool compactOverlay: width < 360 || height < 235

    title: "Beatglass overlay"
    onClosing: function(close) { djOverlay.window.handleOverlayWindowClosing(close) }
    visible: false
    width: 440
    height: 306
    minimumWidth: 280
    minimumHeight: 176
    color: "transparent"
    palette.window: djOverlay.window.activeBg
    palette.windowText: djOverlay.window.activeFg
    palette.base: djOverlay.window.activeSurface
    palette.text: djOverlay.window.activeFg
    palette.button: djOverlay.window.activeSurfaceRaised
    palette.buttonText: djOverlay.window.activeFg
    palette.highlight: djOverlay.window.activeAccent
    palette.highlightedText: djOverlay.window.activeAccentText

    Rectangle {
        id: overlaySurface
        objectName: "overlaySurface"
        anchors.fill: parent
        radius: 12
        color: djOverlay.window.selectedTheme === "Light" ? djOverlay.window.activeSurface : "#111b21"
        opacity: djOverlay.window.overlayBridge ? Math.max(0.2, Math.min(1.0, djOverlay.window.overlayBridge.opacity)) : 0.94
        property color pulseColor: (djOverlay.window.selectedTheme === "Light" || djOverlay.window.selectedTheme === "Yellow")
            ? Qt.darker(djOverlay.window.activeAccent, 1.25)
            : Qt.lighter(djOverlay.window.activeAccent, 1.2)
        border.color: pulseOpacity > 0 ? pulseColor : (djOverlay.window.selectedTheme === "Light" ? djOverlay.window.activeBorder : "#526c6f")
        property real pulseOpacity: 0.0
        Accessible.name: "Overlay beat pulse"
        Accessible.role: Accessible.StaticText
        Accessible.description: "Beat-synchronized visual metronome; " + (djOverlay.window.liveBridge.status === "Tracking" && isFinite(Number(djOverlay.window.liveBridge.tempo)) && Number(djOverlay.window.liveBridge.tempo) > 0 ? "tracking at " + djOverlay.window.liveBridge.tempo + " BPM" : "waiting for valid live BPM") + (djOverlay.window.themePreferencesBridge && djOverlay.window.themePreferencesBridge.reduceMotion ? "; reduced motion disables pulsing" : ".")
        border.width: 1.5 + pulseOpacity * 2.0
        Behavior on pulseOpacity { enabled: !djOverlay.window.themePreferencesBridge || !djOverlay.window.themePreferencesBridge.reduceMotion; NumberAnimation { duration: 120; easing.type: Easing.OutQuad } }
        Behavior on border.width { enabled: !djOverlay.window.themePreferencesBridge || !djOverlay.window.themePreferencesBridge.reduceMotion; NumberAnimation { duration: 100 } }

        // Top glowing mint hairline
        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.topMargin: 1
            anchors.leftMargin: 16
            anchors.rightMargin: 16
            height: 2
            radius: 1
            color: djOverlay.window.activeAccent
            opacity: 0.55 + overlaySurface.pulseOpacity * 0.45
        }

        Timer {
            id: beatPulse
            objectName: "beatPulse"
            repeat: true
            interval: { var bpm = Number(djOverlay.window.liveBridge.tempo); return isFinite(bpm) && bpm > 0 ? Math.max(120, 60000 / bpm) : 1000 }
            running: djOverlay.visible && (!djOverlay.window.themePreferencesBridge || !djOverlay.window.themePreferencesBridge.reduceMotion) && !djOverlay.window.overlayCaptureEvidenceStale && djOverlay.window.captureMonitorBridge && djOverlay.window.captureMonitorBridge.status === "Monitoring" && djOverlay.window.liveBridge.status === "Tracking" && isFinite(Number(djOverlay.window.liveBridge.tempo)) && Number(djOverlay.window.liveBridge.tempo) > 0
            onTriggered: { overlaySurface.pulseOpacity = 1.0; pulseFade.restart() }
        }
        Timer {
            id: pulseFade
            interval: Math.min(180, Math.max(80, beatPulse.interval * 0.2))
            onTriggered: overlaySurface.pulseOpacity = 0.0
        }
        Connections {
            target: djOverlay.window.themePreferencesBridge
            function onReduceMotionChanged() {
                if (djOverlay.window.themePreferencesBridge && djOverlay.window.themePreferencesBridge.reduceMotion) {
                    beatPulse.stop(); pulseFade.stop(); overlaySurface.pulseOpacity = 0.0
                    djOverlay.window.overlayPulseAnnouncement = "Beat pulse disabled because reduced motion is enabled."
                    djOverlay.window.themePreferenceAnnouncement = "Reduced motion enabled for " + djOverlay.window.selectedTheme + "; overlay beat pulse disabled."
                } else if (djOverlay.visible && djOverlay.window.liveBridge.status === "Tracking" && !djOverlay.window.overlayCaptureEvidenceStale && djOverlay.window.captureMonitorBridge && djOverlay.window.captureMonitorBridge.status === "Monitoring" && isFinite(Number(djOverlay.window.liveBridge.tempo)) && Number(djOverlay.window.liveBridge.tempo) > 0) {
                    beatPulse.restart()
                    djOverlay.window.overlayPulseAnnouncement = "Beat pulse restored for fresh Monitoring capture."
                    djOverlay.window.themePreferenceAnnouncement = "Reduced motion disabled for " + djOverlay.window.selectedTheme + "; overlay beat pulse restored."
                }
            }
        }
        Connections {
            target: djOverlay.window.liveBridge
            ignoreUnknownSignals: true
            function onChanged() {
                const bpm = Number(djOverlay.window.liveBridge.tempo)
                const tracking = djOverlay.window.liveBridge.status === "Tracking" && !djOverlay.window.overlayCaptureEvidenceStale && djOverlay.window.captureMonitorBridge && djOverlay.window.captureMonitorBridge.status === "Monitoring" && isFinite(bpm) && bpm > 0
                if (tracking && (!djOverlay.window.themePreferencesBridge || !djOverlay.window.themePreferencesBridge.reduceMotion))
                    beatPulse.restart()
                else {
                    beatPulse.stop(); pulseFade.stop(); overlaySurface.pulseOpacity = 0.0
                    djOverlay.window.overlayPulseAnnouncement = "Beat pulse paused until fresh Monitoring capture and valid BPM are available."
                }
            }
        }
        Connections {
            target: djOverlay.window.captureMonitorBridge
            function onChanged() {
                const bpm = Number(djOverlay.window.liveBridge.tempo)
                const tracking = djOverlay.window.captureMonitorBridge && djOverlay.window.captureMonitorBridge.status === "Monitoring" && djOverlay.window.liveBridge.status === "Tracking" && !djOverlay.window.overlayCaptureEvidenceStale && isFinite(bpm) && bpm > 0
                if (tracking && (!djOverlay.window.themePreferencesBridge || !djOverlay.window.themePreferencesBridge.reduceMotion))
                    beatPulse.restart()
                else {
                    beatPulse.stop(); pulseFade.stop(); overlaySurface.pulseOpacity = 0.0
                    djOverlay.window.overlayPulseAnnouncement = "Beat pulse paused while capture monitoring is unavailable or reacquiring."
                }
            }
        }
        Connections {
            target: djOverlay
            function onVisibleChanged() {
                if (!djOverlay.visible) {
                    beatPulse.stop(); pulseFade.stop(); overlaySurface.pulseOpacity = 0.0
                    djOverlay.window.overlayPulseAnnouncement = "Beat pulse cleared while the overlay is hidden."
                } else if (djOverlay.window.themePreferencesBridge && djOverlay.window.themePreferencesBridge.reduceMotion) {
                    djOverlay.window.overlayPulseAnnouncement = "Overlay restored; beat pulse remains disabled because reduced motion is enabled."
                } else if (djOverlay.window.overlayCaptureEvidenceStale || !djOverlay.window.captureMonitorBridge || djOverlay.window.captureMonitorBridge.status !== "Monitoring") {
                    djOverlay.window.overlayPulseAnnouncement = "Overlay restored; beat pulse is waiting for fresh Monitoring capture."
                } else if (djOverlay.window.liveBridge.status !== "Tracking" || !isFinite(Number(djOverlay.window.liveBridge.tempo)) || Number(djOverlay.window.liveBridge.tempo) <= 0) {
                    djOverlay.window.overlayPulseAnnouncement = "Overlay restored; beat pulse is waiting for valid live BPM."
                } else {
                    djOverlay.window.overlayPulseAnnouncement = "Overlay restored; beat pulse is ready for fresh live evidence."
                }
            }
        }
        Connections {
            target: overlayPulseStatus
            function onActiveFocusChanged() {
                if (overlayPulseStatus.activeFocus)
                    djOverlay.window.overlayPulseAnnouncement = "Beat pulse status focused; " + (beatPulse.running ? "pulse is active." : "pulse is idle.")
            }
        }

        // Drag-to-move anywhere on the overlay surface
        MouseArea {
            anchors.fill: parent
            property bool fallbackMove: false
            property point lastGlobal: Qt.point(0, 0)
            onPressed: function(mouse) {
                fallbackMove = typeof djOverlay.startSystemMove !== "function"
                if (fallbackMove) lastGlobal = mapToGlobal(mouse.x, mouse.y)
                else djOverlay.startSystemMove()
            }
            onPositionChanged: function(mouse) {
                if (!pressed || !fallbackMove) return
                const current = mapToGlobal(mouse.x, mouse.y)
                djOverlay.x += current.x - lastGlobal.x
                djOverlay.y += current.y - lastGlobal.y
                lastGlobal = current
            }
        }

        ColumnLayout {
            objectName: "overlayLiveEvidenceGroup"
            anchors.fill: parent
            anchors.margins: djOverlay.compactOverlay ? 11 : 14
            anchors.topMargin: djOverlay.compactOverlay ? 10 : 12
            spacing: djOverlay.compactOverlay ? 5 : 6
            Accessible.name: "Overlay live evidence; Ctrl+Alt+Shift+B focuses beat pulse status"
            Accessible.role: Accessible.Grouping
            Accessible.description: "Capture-only DJ overlay: current live status, tempo, harmony, beat-pulse period, capture state, and recovery action. Live tempo, key, and chord estimates are provisional evidence, not calibrated certainty. Track and deck metadata are unavailable without an explicitly configured DJ-app integration. Ctrl+Alt+Shift+B focuses the beat pulse status." + (djOverlay.window.overlayCaptureEvidenceStale ? " Previously displayed evidence is stale until fresh capture arrives." : "")
            ToolTip.text: "Overlay live evidence and capture recovery"

            // Row 1: Top status bar matching overlay-context.png (LIVE · AUDIO on left, uncertainty + × on right)
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Rectangle {
                    width: 8
                    height: 8
                    radius: 4
                    color: djOverlay.window.liveBridge.status === "Tracking" ? djOverlay.window.activeAccent
                         : (djOverlay.window.liveBridge.status === "Error" ? djOverlay.window.v2Tokens.danger : djOverlay.window.activeMuted)
                    Layout.alignment: Qt.AlignVCenter
                }
                Label {
                    text: (djOverlay.window.liveBridge.status === "Tracking" ? "LIVE \u00b7 SYSTEM AUDIO" : ("BEATGLASS \u00b7 " + djOverlay.window.liveBridge.status.toUpperCase()))
                    color: djOverlay.window.activeMuted
                    font.pixelSize: 10
                    font.bold: true
                    font.letterSpacing: 1.1
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    Accessible.name: "Beatglass status: " + text
                    Accessible.role: Accessible.StaticText
                    Accessible.description: text
                }
                Label {
                    text: {
                        if (djOverlay.window.overlayCaptureEvidenceStale) return "STALE"
                        if (djOverlay.window.liveBridge.status !== "Tracking") return djOverlay.window.liveBridge.status.toUpperCase()
                        const u = djOverlay.window.liveBridge.harmonyUncertainty !== undefined ? djOverlay.window.liveBridge.harmonyUncertainty : "provisional"
                        return u.toUpperCase()
                    }
                    color: djOverlay.window.overlayCaptureEvidenceStale ? djOverlay.window.v2Tokens.warning
                         : (djOverlay.window.liveBridge.harmonyUncertainty === "confident" ? djOverlay.window.activeAccent
                         : (djOverlay.window.liveBridge.harmonyUncertainty === "ambiguous" ? djOverlay.window.activeGold : djOverlay.window.activeMuted))
                    font.pixelSize: 10
                    font.bold: true
                    font.letterSpacing: 1.1
                }
                Button {
                    id: hideOverlay
                    text: "\u00d7"
                    objectName: "hideOverlay"
                    implicitWidth: 22
                    implicitHeight: 22
                    Layout.preferredWidth: 22
                    Layout.preferredHeight: 22
                    padding: 0
                    Accessible.name: "Hide overlay"
                    Accessible.role: Accessible.Button
                    Accessible.description: "Hide the overlay window and restore the control window"
                    ToolTip.text: "Hide the overlay and restore the control window"
                    visible: djOverlay.window.overlayBridge && !djOverlay.window.overlayBridge.clickThrough
                    contentItem: Text {
                        text: hideOverlay.text
                        color: hideOverlay.hovered ? djOverlay.window.activeAccentText : djOverlay.window.activeMuted
                        font.pixelSize: 14
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        radius: 5
                        color: hideOverlay.hovered ? djOverlay.window.activeAccent : "transparent"
                        border.color: hideOverlay.activeFocus ? djOverlay.window.activeAccent : djOverlay.window.activeBorder
                        border.width: hideOverlay.activeFocus ? 2 : 1
                    }
                    onClicked: djOverlay.window.hideOverlayAndRestoreControls()
                }
                QtObject {
                    objectName: "overlayWindowHide"
                    readonly property bool visible: hideOverlay.visible
                    function clicked() { hideOverlay.clicked() }
                }
            }

            // Stale or escape banner only when active
            Label {
                text: "Live evidence stale until fresh capture arrives"
                objectName: "overlayStaleEvidenceBanner"
                visible: djOverlay.window.overlayCaptureEvidenceStale
                color: djOverlay.window.v2Tokens.warning
                font.pixelSize: 10
                font.weight: Font.DemiBold
                elide: Text.ElideRight
                Layout.fillWidth: true
                Accessible.name: "Live evidence stale"
                Accessible.role: Accessible.StaticText
            }
            Label {
                objectName: "overlayEscapeHint"
                visible: djOverlay.window.overlayBridge && djOverlay.window.overlayBridge.clickThrough
                text: "Press Escape to unlock overlay controls"
                color: djOverlay.window.activeAccent
                font.pixelSize: 10
                Layout.fillWidth: true
                Accessible.name: "Overlay recovery hint"
                Accessible.role: Accessible.StaticText
                ToolTip.text: "Press Escape to restore overlay keyboard and pointer controls"
            }

            // Row 2: Big three-column BPM / KEY / CHORD readout matching overlay-context.png
            GridLayout {
                Layout.fillWidth: true
                Layout.topMargin: djOverlay.compactOverlay ? 2 : 2
                columns: 3
                columnSpacing: 14

                // Column 1: BPM
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    spacing: 2
                    Label {
                        objectName: "overlayTempo"
                        text: {
                            const t = djOverlay.window.liveBridge.tempo
                            if (!t || t === "\u2014") return "\u2014"
                            const n = Number(t)
                            return isFinite(n) && n > 0 ? Math.round(n).toString() : t
                        }
                        color: djOverlay.window.activeFg
                        font.pixelSize: djOverlay.compactOverlay ? 28 : 34
                        font.bold: true
                        Accessible.name: "Overlay tempo: BPM " + djOverlay.window.liveBridge.tempo
                        Accessible.role: Accessible.StaticText
                        ToolTip.text: "Current live tempo estimate"
                    }
                    RowLayout {
                        spacing: 6
                        Label {
                            text: "BPM"
                            color: djOverlay.window.activeMuted
                            font.pixelSize: 10
                            font.bold: true
                            font.letterSpacing: 1.0
                        }
                        // 4-step beat phase bar
                        Row {
                            spacing: 3
                            visible: djOverlay.window.liveBridge.status === "Tracking"
                            Repeater {
                                model: 4
                                delegate: Rectangle {
                                    required property int index
                                    readonly property double phase: djOverlay.window.liveBridge.beatPhase !== undefined ? djOverlay.window.liveBridge.beatPhase : 0
                                    readonly property bool activeStep: Math.floor(phase * 4) === index
                                    width: 6
                                    height: 3
                                    radius: 1.5
                                    color: activeStep ? djOverlay.window.activeAccent : djOverlay.window.activeBorder
                                }
                            }
                        }
                    }
                }

                // Column 2: KEY + Camelot
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    spacing: 2
                    Label {
                        objectName: "overlayHarmony"
                        text: djOverlay.window.liveBridge.shortKey !== undefined && djOverlay.window.liveBridge.shortKey !== ""
                            ? djOverlay.window.liveBridge.shortKey
                            : djOverlay.window.liveBridge.key
                        color: djOverlay.window.activeCyan
                        font.pixelSize: djOverlay.compactOverlay ? 28 : 34
                        font.bold: true
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                        Accessible.name: "Overlay harmony: Key " + djOverlay.window.liveBridge.key + " Chord " + djOverlay.window.liveBridge.chord
                        Accessible.role: Accessible.StaticText
                        ToolTip.text: "Current live key and chord estimate"
                    }
                    Label {
                        text: {
                            const cam = djOverlay.window.liveBridge.camelot !== undefined ? djOverlay.window.liveBridge.camelot : ""
                            const alt = djOverlay.window.liveBridge.alternativeKey !== undefined ? djOverlay.window.liveBridge.alternativeKey : ""
                            if (cam !== "" && alt !== "") return "KEY \u00b7 " + cam + " \u00b7 ALT " + alt.split(" ")[0]
                            if (cam !== "") return "KEY \u00b7 " + cam
                            return "KEY"
                        }
                        color: djOverlay.window.activeMuted
                        font.pixelSize: 10
                        font.bold: true
                        font.letterSpacing: 0.8
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }

                // Column 3: CURRENT CHORD
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    spacing: 2
                    Label {
                        objectName: "overlayChord"
                        text: djOverlay.window.liveBridge.chord
                        color: djOverlay.window.activePink
                        font.pixelSize: djOverlay.compactOverlay ? 28 : 34
                        font.bold: true
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                        Accessible.name: "Overlay current chord: " + text
                        Accessible.role: Accessible.StaticText
                    }
                    Label {
                        text: "CHORD"
                        color: djOverlay.window.activeMuted
                        font.pixelSize: 10
                        font.bold: true
                        font.letterSpacing: 1.0
                    }
                }
            }

            // Row 3: Glowing Audio View (Waveform / FFT) matching overlay-context.png
            ColumnLayout {
                visible: !djOverlay.compactOverlay
                Layout.fillWidth: true
                spacing: 6

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "Audio view"
                        color: djOverlay.window.activeFg
                        font.pixelSize: 12
                        font.bold: true
                    }
                    Label {
                        text: "\u00b7 live output"
                        color: djOverlay.window.activeMuted
                        font.pixelSize: 11
                        Layout.fillWidth: true
                    }
                    Row {
                        spacing: 4
                        Button {
                            text: "Waveform"
                            implicitHeight: 24
                            leftPadding: 10; rightPadding: 10
                            onClicked: djOverlay.overlayAudioMode = "waveform"
                            contentItem: Text {
                                text: parent.text
                                color: djOverlay.overlayAudioMode === "waveform" ? djOverlay.window.activeAccentText : djOverlay.window.activeMuted
                                font.pixelSize: 11
                                font.bold: djOverlay.overlayAudioMode === "waveform"
                                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                radius: 5
                                color: djOverlay.overlayAudioMode === "waveform" ? djOverlay.window.activeAccent : djOverlay.window.activeSurfaceRaised
                                border.color: djOverlay.overlayAudioMode === "waveform" ? djOverlay.window.activeAccent : djOverlay.window.activeBorder
                                border.width: 1
                            }
                        }
                        Button {
                            text: "FFT"
                            implicitHeight: 24
                            leftPadding: 10; rightPadding: 10
                            onClicked: djOverlay.overlayAudioMode = "spectrum"
                            contentItem: Text {
                                text: parent.text
                                color: djOverlay.overlayAudioMode === "spectrum" ? djOverlay.window.activeAccentText : djOverlay.window.activeMuted
                                font.pixelSize: 11
                                font.bold: djOverlay.overlayAudioMode === "spectrum"
                                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                radius: 5
                                color: djOverlay.overlayAudioMode === "spectrum" ? djOverlay.window.activeAccent : djOverlay.window.activeSurfaceRaised
                                border.color: djOverlay.overlayAudioMode === "spectrum" ? djOverlay.window.activeAccent : djOverlay.window.activeBorder
                                border.width: 1
                            }
                        }
                    }
                }

                GlowingAudioView {
                    window: djOverlay.window
                    Layout.fillWidth: true
                    Layout.preferredHeight: 62
                    compact: true
                    interactive: false
                    viewMode: djOverlay.overlayAudioMode
                    waveformData: djOverlay.window.visualizationPresentationBridge ? djOverlay.window.visualizationPresentationBridge.waveform : []
                    spectrumData: djOverlay.window.visualizationPresentationBridge ? djOverlay.window.visualizationPresentationBridge.spectrum : []
                    playheadPosition: djOverlay.window.liveBridge.status === "Tracking" ? 0.5 : -1
                    emptyText: djOverlay.window.liveBridge.status === "Tracking" ? "Listening for audio waveform…" : "Start monitoring to view live audio"
                }
            }

            // Row 4: Recent chord trail (Am › F › C › G) matching overlay-context.png
            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: djOverlay.window.activeBorder
                opacity: 0.65
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: {
                        const list = djOverlay.window.liveBridge.recentChords !== undefined ? djOverlay.window.liveBridge.recentChords : []
                        return list.length > 5 ? list.slice(list.length - 5) : list
                    }
                    delegate: RowLayout {
                        required property int index
                        required property var modelData
                        spacing: 8
                        Label {
                            visible: index > 0
                            text: "\u203a"
                            color: djOverlay.window.activeMuted
                            font.pixelSize: 13
                        }
                        Label {
                            text: modelData.label
                            color: modelData.current ? djOverlay.window.activeAccent : djOverlay.window.activeFg
                            font.pixelSize: 13
                            font.bold: modelData.current
                            opacity: modelData.current ? 1.0 : 0.72
                        }
                    }
                }
                Label {
                    visible: djOverlay.window.liveBridge.recentChords === undefined || djOverlay.window.liveBridge.recentChords.length === 0
                    text: "Track info unavailable \u00b7 combined output"
                    objectName: "overlayCaptureScope"
                    color: djOverlay.window.activeMuted
                    font.pixelSize: 11
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
                Item { Layout.fillWidth: true }
                Button {
                    objectName: "overlayRetryCapture"
                    visible: djOverlay.window.captureMonitorBridge && djOverlay.window.captureMonitorBridge.status === "Error" && djOverlay.window.captureMonitorBridge.start
                    text: "Retry"
                    implicitHeight: 24
                    Accessible.name: "Retry overlay capture"
                    Accessible.role: Accessible.Button
                    onClicked: if (djOverlay.window.captureMonitorBridge) djOverlay.window.captureMonitorBridge.start()
                }
            }

            // Row 5: Clean monitor/status footer matching overlay-context.png
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Label {
                    id: overlayCaptureStatus
                    objectName: "overlayCaptureStatus"
                    text: "MONITOR  Combined system mix"
                    color: djOverlay.window.activeMuted
                    font.pixelSize: 10
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                    Accessible.name: "Overlay capture status"
                    Accessible.role: Accessible.StaticText
                    ToolTip.text: "Current output capture status"
                }
                Label {
                    id: overlayPulseStatus
                    objectName: "overlayPulseStatus"
                    activeFocusOnTab: true
                    text: djOverlay.window.overlayBridge && djOverlay.window.overlayBridge.clickThrough
                        ? "Click-through enabled"
                        : (beatPulse.running ? ("Pulse " + beatPulse.interval + " ms") : (djOverlay.window.captureMonitorBridge ? djOverlay.window.captureMonitorBridge.status : "Idle"))
                    color: djOverlay.window.activeFg
                    font.pixelSize: 10
                    font.weight: Font.DemiBold
                    Accessible.name: "Overlay beat pulse status"
                    Accessible.role: Accessible.StaticText
                    Accessible.focusable: true
                    Accessible.description: "Beat-synchronized visual metronome status; " + djOverlay.window.overlayPulseAnnouncement
                    ToolTip.text: "Beat-synchronized visual pulse status; Ctrl+Alt+Shift+B focuses this status"
                }
                Item {
                    objectName: "captureStatus"
                    visible: false
                    readonly property string text: overlayCaptureStatus.text
                }
            }
        }
    }
}
