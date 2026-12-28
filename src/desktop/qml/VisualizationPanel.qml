import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root
    required property var window
    Layout.fillWidth: true
    spacing: 14

    property alias waveformView: waveformView
    property alias spectrumView: spectrumView
    property alias visualizationCanvas: visualizationCanvas
    property alias visualizationClearSelectionButton: visualizationClearSelectionButton
    property alias visualizationPositionSlider: visualizationPositionSlider
    property alias clearVisualizationSelection: clearVisualizationSelection
    property alias reopenSelectedPlayback: reopenSelectedPlayback

    RowLayout {
        objectName: "visualizationModeControls"
        Layout.fillWidth: true
        spacing: 8
        Accessible.name: "Visualization mode controls, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
        Accessible.role: Accessible.Grouping
        Accessible.description: "Choose waveform or frequency-domain FFT visualization; " + (window.overlayDisplayRecoveryPending ? "overlay recovery is pending." : "overlay is ready.")
        ToolTip.text: "Visualization mode controls; " + (window.overlayDisplayRecoveryPending ? "overlay recovery is pending" : "overlay is ready") + "; current mode is announced when available"
        Button {
            id: waveformView
            objectName: "waveformView"
            text: "Waveform"
            checkable: true
            checked: visualizationCanvas.viewMode === "waveform"
            activeFocusOnTab: true
            implicitHeight: 32
            leftPadding: 14
            rightPadding: 14
            Accessible.name: "Waveform view, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
            Accessible.description: (checked ? "Waveform view is selected; show the selectable time-domain waveform." : "Show the selectable time-domain waveform.") + (window.overlayDisplayRecoveryPending ? " Overlay recovery is pending." : " Overlay is ready.")
            ToolTip.text: "Show the time-domain waveform (Ctrl+1); " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
            onClicked: visualizationCanvas.viewMode = "waveform"
            Keys.onRightPressed: function(event) { visualizationCanvas.viewMode = "spectrum"; spectrumView.forceActiveFocus(); event.accepted = true }
            Keys.onLeftPressed: function(event) { visualizationCanvas.viewMode = "waveform"; event.accepted = true }
            Keys.onEscapePressed: function(event) { visualizationCanvas.forceActiveFocus(); event.accepted = true }
            contentItem: Text {
                text: waveformView.text
                color: waveformView.checked ? window.activeFg : window.activeMuted
                font.pixelSize: 13
                font.weight: waveformView.checked ? Font.DemiBold : Font.Normal
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            background: Rectangle {
                color: waveformView.checked ? Qt.darker(window.themeAccentColors[window.selectedThemeIndex], 1.8) : window.activeSurfaceRaised
                border.width: waveformView.activeFocus ? 3 : 1
                border.color: waveformView.activeFocus ? window.themeAccentColors[window.selectedThemeIndex] : (waveformView.checked ? window.activeAccent : window.activeBorder)
                radius: 6
            }
        }
        Button {
            id: spectrumView
            objectName: "spectrumView"
            text: "FFT"
            checkable: true
            checked: visualizationCanvas.viewMode === "spectrum"
            activeFocusOnTab: true
            implicitHeight: 32
            leftPadding: 14
            rightPadding: 14
            Accessible.name: "FFT view, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
            Accessible.description: (checked ? "FFT view is selected; show the selectable frequency-domain FFT." : "Show the selectable frequency-domain FFT.") + (window.overlayDisplayRecoveryPending ? " Overlay recovery is pending." : " Overlay is ready.")
            ToolTip.text: "Show the frequency-domain FFT (Ctrl+2); " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
            onClicked: visualizationCanvas.viewMode = "spectrum"
            Keys.onLeftPressed: function(event) { visualizationCanvas.viewMode = "waveform"; waveformView.forceActiveFocus(); event.accepted = true }
            Keys.onRightPressed: function(event) { visualizationCanvas.viewMode = "spectrum"; event.accepted = true }
            Keys.onEscapePressed: function(event) { visualizationCanvas.forceActiveFocus(); event.accepted = true }
            contentItem: Text {
                text: spectrumView.text
                color: spectrumView.checked ? window.activeFg : window.activeMuted
                font.pixelSize: 13
                font.weight: spectrumView.checked ? Font.DemiBold : Font.Normal
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            background: Rectangle {
                color: spectrumView.checked ? Qt.darker(window.themeAccentColors[window.selectedThemeIndex], 1.8) : window.activeSurfaceRaised
                border.width: spectrumView.activeFocus ? 3 : 1
                border.color: spectrumView.activeFocus ? window.themeAccentColors[window.selectedThemeIndex] : (spectrumView.checked ? window.activeAccent : window.activeBorder)
                radius: 6
            }
        }
        Label {
            text: visualizationCanvas.viewMode === "waveform" ? "Time domain" : "Frequency domain"
            objectName: "visualizationModeStatus"
            color: window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            Accessible.name: "Visualization mode, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending: " : "overlay ready: ") + text
            Accessible.role: Accessible.StaticText
            Accessible.description: text + ". Use Left and Right arrows to switch views, or Ctrl+1 and Ctrl+2."
        }
    }

    Canvas {
        id: visualizationCanvas
        objectName: "visualizationCanvas"
        property string viewMode: "waveform"
        property real selectedPosition: -1
        property int selectedSpectrumBin: -1
        property int renderedRevision: -1
        property int acceptedPlaybackEpoch: -1
        property string acceptedPlaybackSource: ""
        property var renderedWaveform: []
        property var renderedSpectrum: []
        readonly property int spectrumPeakIndex: {
            let peak = -1, value = 0
            for (let index = 0; index < renderedSpectrum.length; ++index) {
                const magnitude = Number(renderedSpectrum[index])
                if (isFinite(magnitude) && magnitude > value) { value = magnitude; peak = index }
            }
            return peak
        }
        readonly property real spectrumPeakMagnitude: spectrumPeakIndex >= 0 ? Math.max(0, Number(renderedSpectrum[spectrumPeakIndex])) : 0
        function visualizationBandColor(ratio) {
            if (ratio < 1 / 3) return window.visualizationLowColor
            if (ratio < 2 / 3) return window.visualizationMidColor
            return window.visualizationHighColor
        }
        readonly property string acceptedResultIdentity: window.acceptedAnalysisIdentity
        readonly property bool reducedMotion: window.themePreferencesBridge !== null && window.themePreferencesBridge.reduceMotion
        readonly property bool playbackSnapshotAligned: presentationReady
            && window.playbackBridge !== null
            && window.playbackBridge.state !== "Stopped"
            && window.playbackBridge.epoch >= 0
            && window.playbackMatchesSelection
        activeFocusOnTab: true
        Keys.onLeftPressed: function(event) {
            if (viewMode === "spectrum") {
                selectedSpectrumBin = Math.max(0, (selectedSpectrumBin < 0 ? 0 : selectedSpectrumBin) - 1)
                requestPaint(); event.accepted = true; return
            }
            const step = (event.modifiers & Qt.ShiftModifier) ? 0.05 : 0.01
            selectedPosition = Math.max(0, (selectedPosition < 0 ? 0 : selectedPosition) - step)
            requestPaint()
            event.accepted = true
        }
        Keys.onRightPressed: function(event) {
            if (viewMode === "spectrum") {
                selectedSpectrumBin = Math.min(Math.max(0, renderedSpectrum.length - 1), (selectedSpectrumBin < 0 ? 0 : selectedSpectrumBin) + 1)
                requestPaint(); event.accepted = true; return
            }
            const step = (event.modifiers & Qt.ShiftModifier) ? 0.05 : 0.01
            selectedPosition = Math.min(1, (selectedPosition < 0 ? 0 : selectedPosition) + step)
            requestPaint()
            event.accepted = true
        }
        Keys.onReturnPressed: function(event) { if (selectedPosition >= 0) clearVisualizationSelection.forceActiveFocus(); event.accepted = true }
        Keys.onEnterPressed: function(event) { if (selectedPosition >= 0) clearVisualizationSelection.forceActiveFocus(); event.accepted = true }
        Keys.onSpacePressed: function(event) { if (selectedPosition >= 0) clearVisualizationSelection.forceActiveFocus(); event.accepted = true }
        Keys.onEscapePressed: function(event) { window.clearVisualizationPositionAndFocus(); event.accepted = true }
        Keys.onPressed: function(event) {
            if (event.key === Qt.Key_Home) {
                if (viewMode === "spectrum") selectedSpectrumBin = 0
                else selectedPosition = 0
                requestPaint()
                event.accepted = true
            } else if (event.key === Qt.Key_End) {
                if (viewMode === "spectrum") selectedSpectrumBin = Math.max(0, renderedSpectrum.length - 1)
                else selectedPosition = 1
                requestPaint()
                event.accepted = true
            } else if (event.key === Qt.Key_PageUp) {
                if (viewMode === "spectrum") selectedSpectrumBin = Math.max(0, (selectedSpectrumBin < 0 ? 0 : selectedSpectrumBin) - 10)
                else selectedPosition = Math.max(0, (selectedPosition < 0 ? 0 : selectedPosition) - 0.1)
                requestPaint()
                event.accepted = true
            } else if (event.key === Qt.Key_PageDown) {
                if (viewMode === "spectrum") selectedSpectrumBin = Math.min(Math.max(0, renderedSpectrum.length - 1), (selectedSpectrumBin < 0 ? 0 : selectedSpectrumBin) + 10)
                else selectedPosition = Math.min(1, (selectedPosition < 0 ? 0 : selectedPosition) + 0.1)
                requestPaint()
                event.accepted = true
            } else if ((event.modifiers & Qt.ControlModifier) && event.key === Qt.Key_Left) {
                selectedPosition = 0
                requestPaint()
                event.accepted = true
            } else if ((event.modifiers & Qt.ControlModifier) && event.key === Qt.Key_Right) {
                selectedPosition = 1
                requestPaint()
                event.accepted = true
            } else if ((event.modifiers & Qt.ControlModifier) && event.key === Qt.Key_Up) {
                viewMode = "waveform"
                waveformView.forceActiveFocus()
                event.accepted = true
            } else if ((event.modifiers & Qt.ControlModifier) && event.key === Qt.Key_Down) {
                viewMode = "spectrum"
                spectrumView.forceActiveFocus()
                event.accepted = true
            }
        }
        readonly property bool presentationReady: typeof visualizationPresentation !== "undefined"
            && window.libraryAnalysisResultReady
            && visualizationPresentation.generation >= 0
            && visualizationPresentation.revision >= 0
        readonly property bool modeHasData: presentationReady
            && (viewMode === "waveform"
                ? renderedWaveform.length > 0
                : renderedSpectrum.length > 0)
        Layout.fillWidth: true
        Layout.preferredHeight: window.compactHeader ? 96 : 120
        Layout.minimumHeight: window.compactHeader ? 72 : 96
        Accessible.name: "Live waveform and spectrum"
        Accessible.role: Accessible.Graphic
        Accessible.description: (visualizationCanvas.viewMode === "waveform"
            ? "Bounded time-domain waveform from the current output capture."
            : "Bounded frequency-domain FFT magnitudes from the current output capture.")
            + " Click or scroll to select and scrub; double-click or right-click to clear; hold Shift or Ctrl while scrolling for larger steps. Use Left/Right for fine movement, Shift+Left/Shift+Right for five-percent movement, Page Up/Page Down for larger movement, Ctrl+Left/Ctrl+Right for boundary jumps, Ctrl+Up/Ctrl+Down to change mode, Home/End for boundaries, Enter or Space to reach clear, and Escape to clear. "
            + (visualizationCanvas.selectedPosition < 0 ? "No position selected." : "Selected position " + Math.round(visualizationCanvas.selectedPosition * 100) + " percent.")
        ToolTip.text: "Click or scroll to select a position; double-click or right-click to clear; hold Shift or Ctrl while scrolling for larger steps. Use Left/Right/Shift+Left/Shift+Right/Page Up/Page Down/Ctrl+Left/Ctrl+Right/Ctrl+Up/Ctrl+Down/Home/End to navigate, Enter or Space for clear, or Escape to clear"
        onPaint: {
            var ctx = getContext("2d")
            ctx.reset()
            ctx.fillStyle = window.themeBackgrounds[window.selectedThemeIndex]
            ctx.fillRect(0, 0, width, height)
            ctx.strokeStyle = window.themeForegrounds[window.selectedThemeIndex]
            ctx.globalAlpha = 0.18
            ctx.lineWidth = 1
            ctx.beginPath()
            const gridDivisions = window.compactHeader ? 2 : 4
            for (var grid = 1; grid < gridDivisions; ++grid) {
                var gridY = grid * height / gridDivisions
                ctx.moveTo(0, gridY); ctx.lineTo(width, gridY)
            }
            ctx.stroke()
            ctx.globalAlpha = 1.0
            if (!presentationReady)
                return
            var wave = renderedWaveform
            var spec = renderedSpectrum
            if (viewMode === "waveform") {
                for (var i = 0; i < wave.length; ++i) {
                    if (!wave[i] || wave[i].length < 2 || !isFinite(wave[i][0]) || !isFinite(wave[i][1]))
                        continue
                    var x = i * width / Math.max(1, wave.length - 1)
                    var lo = Math.max(-1, Math.min(1, Number(wave[i][0])))
                    var hi = Math.max(-1, Math.min(1, Number(wave[i][1])))
                    ctx.strokeStyle = visualizationCanvas.visualizationBandColor(i / Math.max(1, wave.length - 1))
                    ctx.beginPath()
                    ctx.moveTo(x, height * (0.5 - hi * 0.4))
                    ctx.lineTo(x, height * (0.5 - lo * 0.4))
                    ctx.stroke()
                }
            } else {
                var bar = width / Math.max(1, spec.length)
                for (var k = 0; k < spec.length; ++k) {
                    if (!isFinite(spec[k]))
                        continue
                    const magnitude = Math.max(0, spec[k])
                    ctx.fillStyle = visualizationCanvas.visualizationBandColor(k / Math.max(1, spec.length - 1))
                    ctx.fillRect(k * bar, height, Math.max(1, bar - 1), -Math.min(height * 0.45, magnitude * height * 2))
                }
                if (selectedSpectrumBin >= 0 && selectedSpectrumBin < spec.length) {
                    ctx.strokeStyle = window.themeForegrounds[window.selectedThemeIndex]
                    ctx.lineWidth = 2
                    ctx.beginPath()
                    ctx.moveTo((selectedSpectrumBin + 0.5) * width / spec.length, 0)
                    ctx.lineTo((selectedSpectrumBin + 0.5) * width / spec.length, height)
                    ctx.stroke()
                }
            }
            if (selectedPosition >= 0) {
                ctx.strokeStyle = window.themeAccentColors[window.selectedThemeIndex]
                ctx.lineWidth = window.compactHeader ? 1 : 2
                ctx.beginPath()
                ctx.moveTo(selectedPosition * width, 0)
                ctx.lineTo(selectedPosition * width, height)
                ctx.stroke()
            }
        }
        MouseArea {
            anchors.fill: parent
            onPressed: function(mouse) {
                if (mouse.button === Qt.RightButton) {
                    window.clearVisualizationPositionAndFocus()
                    mouse.accepted = true
                }
            }
            onClicked: function(mouse) {
                if (!visualizationCanvas.presentationReady)
                    return
                if (visualizationCanvas.viewMode === "spectrum") {
                    visualizationCanvas.selectedSpectrumBin = Math.max(0, Math.min(visualizationCanvas.renderedSpectrum.length - 1, Math.floor(mouse.x * visualizationCanvas.renderedSpectrum.length / visualizationCanvas.width)))
                    visualizationCanvas.forceActiveFocus(); visualizationCanvas.requestPaint(); return
                }
                visualizationCanvas.selectedPosition = Math.max(0, Math.min(1, mouse.x / visualizationCanvas.width))
                visualizationCanvas.forceActiveFocus()
                visualizationCanvas.requestPaint()
            }
            onDoubleClicked: function(mouse) {
                window.clearVisualizationPositionAndFocus()
                mouse.accepted = true
            }
            onWheel: function(wheel) {
                if (!visualizationCanvas.presentationReady) {
                    wheel.accepted = true
                    return
                }
                if (visualizationCanvas.viewMode === "spectrum") {
                    const binStep = (wheel.modifiers & Qt.ControlModifier) ? 10 : ((wheel.modifiers & Qt.ShiftModifier) ? 5 : 1)
                    visualizationCanvas.selectedSpectrumBin = Math.max(0, Math.min(visualizationCanvas.renderedSpectrum.length - 1, (visualizationCanvas.selectedSpectrumBin < 0 ? 0 : visualizationCanvas.selectedSpectrumBin) + Math.sign(wheel.angleDelta.y) * binStep))
                    visualizationCanvas.forceActiveFocus(); visualizationCanvas.requestPaint(); wheel.accepted = true; return
                }
                const stepDivisor = (wheel.modifiers & Qt.ControlModifier) ? 120 : ((wheel.modifiers & Qt.ShiftModifier) ? 240 : 1200)
                const delta = wheel.angleDelta.y / stepDivisor
                visualizationCanvas.selectedPosition = Math.max(0, Math.min(1, (visualizationCanvas.selectedPosition < 0 ? 0 : visualizationCanvas.selectedPosition) + delta))
                visualizationCanvas.forceActiveFocus()
                visualizationCanvas.requestPaint()
                wheel.accepted = true
            }
        }
        Rectangle {
            objectName: "visualizationFocusRing"
            anchors.fill: parent
            color: "transparent"
            border.width: window.compactHeader ? 2 : 3
            border.color: window.themeAccentColors[window.selectedThemeIndex]
            visible: visualizationCanvas.activeFocus
            z: 2
        }
        Connections { target: typeof visualizationPresentation !== "undefined" ? visualizationPresentation : null
            function onChanged() {
                visualizationCanvas.selectedSpectrumBin = -1
                if (visualizationPresentation.revision >= 0) {
                    window.visualizationSelectionResetReason = ""
                    visualizationCanvas.renderedWaveform = visualizationPresentation.waveform.slice()
                    visualizationCanvas.renderedSpectrum = visualizationPresentation.spectrum.slice()
                    visualizationCanvas.acceptedPlaybackEpoch = window.playbackBridge ? window.playbackBridge.epoch : -1
                    visualizationCanvas.acceptedPlaybackSource = window.playbackBridge ? window.playbackBridge.source.toString() : ""
                } else {
                    visualizationCanvas.renderedWaveform = []
                    visualizationCanvas.renderedSpectrum = []
                    visualizationCanvas.acceptedPlaybackEpoch = -1
                    visualizationCanvas.acceptedPlaybackSource = ""
                }
                visualizationCanvas.renderedRevision = visualizationPresentation.revision >= 0 ? visualizationPresentation.revision : -1
                visualizationCanvas.requestPaint()
            }
        }
    }

    Label {
        objectName: "visualizationInteractionHint"
        text: {
            const modeLabel = visualizationCanvas.viewMode === "waveform" ? "waveform" : "FFT"
            if (window.liveBridge.status === "Error")
                return "Capture error; retry monitoring before selecting a " + modeLabel + " position."
            if (visualizationCanvas.selectedPosition < 0)
                return "Select a " + modeLabel + " position with the pointer or keyboard."
            return modeLabel.charAt(0).toUpperCase() + modeLabel.slice(1) + " position " + Math.round(visualizationCanvas.selectedPosition * 100) + "% selected; Enter, Space, right-click, or double-click can clear it."
        }
        Accessible.name: "Visualization interaction hint, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
        Accessible.role: Accessible.StaticText
        Accessible.description: text
        ToolTip.text: "Current visualization selection and recovery hint; " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
        color: window.liveBridge.status === "Error" ? "#fca5a5" : window.themeForegrounds[window.selectedThemeIndex]
        font.pixelSize: window.compactHeader ? 12 : 14
        Layout.fillWidth: true
        Layout.minimumWidth: 0
        Layout.preferredHeight: window.compactHeader ? 36 : 28
        wrapMode: Text.WordWrap
    }

    Button {
        objectName: "visualizationRetryCapture"
        visible: window.liveBridge.status === "Error" && window.captureMonitorBridge && window.captureMonitorBridge.start
        enabled: visible
        text: "Retry monitoring"
        Accessible.name: "Retry visualization capture"
        Accessible.role: Accessible.Button
        Accessible.description: "Retry output monitoring to restore live waveform and FFT data."
        ToolTip.text: "Retry output monitoring for visualization data"
        contentItem: Text { text: parent.text; color: window.themeBackgrounds[window.selectedThemeIndex]; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
        background: Rectangle { color: window.themeAccentColors[window.selectedThemeIndex]; radius: 5 }
        Layout.minimumWidth: window.compactHeader ? 112 : 136
        onClicked: {
            window.overlayCaptureEvidenceStale = true
            window.announceCaptureRecoveryState("Visualization capture retry requested; previous overlay evidence is stale until fresh monitoring data arrives.")
            if (window.captureMonitorBridge) window.captureMonitorBridge.start()
            visualizationCanvas.forceActiveFocus()
        }
    }

    Button {
        id: visualizationClearSelectionButton
        objectName: "visualizationClearSelection"
        enabled: visualizationCanvas.selectedPosition >= 0
        implicitHeight: 32
        leftPadding: 14
        rightPadding: 14
        text: enabled ? (window.compactHeader ? "Clear" : "Clear selection") : "No selection"
        Accessible.name: "Clear visualization selection, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
        Accessible.role: Accessible.Button
        Accessible.description: enabled
            ? "Clear the selected waveform or FFT position; " + (window.overlayDisplayRecoveryPending ? "overlay recovery is pending." : "overlay is ready.")
            : "There is no selected waveform or FFT position to clear; " + (window.overlayDisplayRecoveryPending ? "overlay recovery is pending." : "overlay is ready.")
        ToolTip.text: (enabled ? "Clear the selected visualization position" : "No visualization position is selected") + "; capture: " + window.liveBridge.status + "; " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
        contentItem: Text { text: visualizationClearSelectionButton.text; color: visualizationClearSelectionButton.enabled ? window.activeFg : window.activeMuted; font.pixelSize: 13; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
        background: Rectangle { color: window.activeSurfaceRaised; border.color: visualizationClearSelectionButton.enabled ? window.activeAccent : window.activeBorder; border.width: 1; radius: 6; opacity: visualizationClearSelectionButton.enabled ? 1.0 : 0.65 }
        Layout.preferredWidth: window.compactHeader ? 120 : 156
        onClicked: window.clearVisualizationPositionAndFocus()
    }

    Label {
        objectName: "visualizationSelectionResetFeedback"
        visible: window.visualizationSelectionResetReason !== ""
        text: window.visualizationSelectionResetReason
        Accessible.name: "Visualization selection reset status, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
        Accessible.role: Accessible.StaticText
        Accessible.description: text
        ToolTip.text: "Why the visualization selection was cleared"
        color: window.themeAccentColors[window.selectedThemeIndex]
        font.pixelSize: window.compactHeader ? 12 : 14
        Layout.fillWidth: true
        Layout.preferredHeight: window.compactHeader ? 36 : 28
        wrapMode: Text.WordWrap
    }

    Label {
        objectName: "visualizationRetryFeedback"
        visible: window.liveBridge.status === "Starting" || window.liveBridge.status === "Reacquiring"
        text: window.liveBridge.status === "Reacquiring" ? "Reacquiring capture; visualization will resume when output is available." : "Starting capture; visualization will populate when output is available."
        Accessible.name: "Visualization capture recovery status, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
        Accessible.role: Accessible.StaticText
        Accessible.description: text
        ToolTip.text: "Current visualization capture recovery transition"
        color: window.themeAccentColors[window.selectedThemeIndex]
        font.pixelSize: window.compactHeader ? 12 : 14
        Layout.fillWidth: true
        Layout.minimumWidth: 0
        wrapMode: Text.WordWrap
    }

    ColumnLayout {
        objectName: "visualizationStatusGroup"
        Layout.fillWidth: true
        Layout.minimumWidth: 0
        Layout.alignment: Qt.AlignTop
        spacing: window.compactHeader ? 4 : 8
        Accessible.name: "Visualization data and capture status, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
        Accessible.role: Accessible.Grouping
        Accessible.description: "Current waveform or FFT availability, generation, and capture state; " + (window.overlayDisplayRecoveryPending ? "overlay recovery is pending." : "overlay is ready.")
        ToolTip.text: "Visualization data, generation, and capture status: " + (window.liveBridge.status === "Error" ? "capture error" : (visualizationCanvas.modeHasData ? "ready" : "waiting")) + "; " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
        Label {
            objectName: "visualizationEmptyState"
            visible: !visualizationCanvas.modeHasData
            text: window.liveBridge.status === "Error"
                ? "Capture error; retry monitoring to populate the " + (visualizationCanvas.viewMode === "waveform" ? "waveform" : "FFT") + "."
                : window.liveBridge.status === "Stopped"
                ? "Start monitoring to populate the " + (visualizationCanvas.viewMode === "waveform" ? "waveform" : "FFT") + "."
                : "Waiting for captured audio data to populate the " + (visualizationCanvas.viewMode === "waveform" ? "waveform" : "FFT") + "."
            color: window.liveBridge.status === "Error" ? "#fca5a5" : window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Accessible.name: "Visualization empty state, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending: " : "overlay ready: ") + text
            Accessible.role: Accessible.StaticText
            Accessible.description: text + " " + (window.overlayDisplayRecoveryPending ? "Overlay recovery is pending." : "Overlay is ready.")
            ToolTip.text: "Visualization data availability and next action; " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
        }
        Label {
            objectName: "visualizationLoadState"
            text: typeof visualizationPresentation === "undefined"
                ? "Unavailable"
                : (visualizationCanvas.modeHasData ? (visualizationCanvas.reducedMotion ? "Ready · static snapshot" : "Ready") : (window.liveBridge.status === "Tracking" ? "Waiting for capture data" : "Idle"))
            Accessible.name: "Visualization load state, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending: " : "overlay ready: ") + text
            Accessible.role: Accessible.StaticText
            Accessible.description: text
            ToolTip.text: "Current waveform/FFT presentation load state; " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
            color: window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "visualizationAnalysisHandoff"
            text: typeof visualizationPresentation === "undefined" || !visualizationCanvas.presentationReady
                ? (window.visualizationSelectionResetReason !== "" ? "Waiting for replacement analysis result; " + window.visualizationSelectionResetReason : "Waiting for an accepted analysis result")
                : "Accepted analysis generation " + visualizationPresentation.generation + " · revision " + visualizationPresentation.revision
            Accessible.name: "Visualization analysis handoff, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending: " : "overlay ready: ") + text
            Accessible.role: Accessible.StaticText
            Accessible.description: "Status of the generation-gated analysis result consumed by waveform and FFT rendering."
            ToolTip.text: "Accepted analysis generation and revision consumed by the visualization; " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
            color: window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "visualizationAnalysisQueueHandoff"
            text: window.analysisJobBridge === null
                ? "Analysis queue unavailable"
                : (window.analysisJobBridge.status === "Queued" || window.analysisJobBridge.status === "Running"
                   ? "Analysis handoff queued · " + window.analysisJobBridge.status
                   : (window.analysisJobBridge.result !== "" ? "Analysis handoff accepted · result ready" : "Analysis handoff " + window.analysisJobBridge.status))
            Accessible.name: "Visualization analysis queue handoff: " + text
            Accessible.role: Accessible.StaticText
            Accessible.description: "Queue and cached-result status adjacent to the generation-gated visualization handoff."
            ToolTip.text: "Cached, queued, and accepted analysis handoff status"
            color: window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "selectedAnalysisActionStatus"
            visible: window.selectedName !== ""
            text: window.analysisJobBridge === null
                ? "Selected track · analysis unavailable"
                : (window.analysisJobBridge.status === "Queued" || window.analysisJobBridge.status === "Running"
                   ? "Selected track · analysis in progress"
                   : (window.libraryAnalysisResultReady ? "Selected track · analysis ready" : "Selected track · analysis needs retry"))
            Accessible.name: "Selected track analysis action status: " + text
            Accessible.role: Accessible.StaticText
            Accessible.description: "Action-oriented status for the selected Library track analysis."
            ToolTip.text: "Selected Library track analysis action status"
            color: window.themeForegrounds[window.selectedThemeIndex]
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "visualizationMotionState"
            text: visualizationCanvas.reducedMotion
                ? "Reduced motion · static accepted snapshot"
                : "Full motion · static accepted snapshot"
            Accessible.name: "Visualization motion state: " + text
            Accessible.role: Accessible.StaticText
            Accessible.description: "Reduced motion changes presentation animation only; accepted waveform and FFT snapshots remain available for selection and seek."
            ToolTip.text: "Motion preference for visualization presentation"
            color: window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            wrapMode: Text.WordWrap
        }
        Button {
            objectName: "selectedAnalysisRetry"
            visible: window.selectedName !== "" && window.analysisJobBridge !== null && window.analysisJobBridge.canRetry
            enabled: visible
            text: "Retry selected analysis"
            Accessible.name: "Retry selected track analysis"
            Accessible.role: Accessible.Button
            Accessible.description: "Retry analysis for the selected Library track and replace stale visualization data when accepted."
            ToolTip.text: "Retry analysis for the selected Library track"
            onClicked: window.retryVisualizationAnalysis()
        }
        Label {
            objectName: "visualizationPlaybackFeedback"
            text: visualizationCanvas.selectedPosition < 0
                ? (visualizationCanvas.reducedMotion ? "Playback seek ready after selecting a static snapshot position" : "Playback seek ready after selecting a position")
                : (window.playbackBridge && window.playbackBridge.state !== "Stopped"
                   ? "Selected " + Math.round(visualizationCanvas.selectedPosition * 100) + "% · seek uses accepted snapshot"
                   : "Selected " + Math.round(visualizationCanvas.selectedPosition * 100) + "% · start playback to seek")
            Accessible.name: "Visualization playback feedback, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending: " : "overlay ready: ") + text
            Accessible.role: Accessible.StaticText
            Accessible.description: "Playback and seek readiness for the accepted waveform or FFT snapshot; " + (window.overlayDisplayRecoveryPending ? "overlay recovery is pending." : "overlay is ready.")
            ToolTip.text: "Playback seek feedback for the accepted visualization snapshot; " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
            color: window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "visualizationSpectrumReadout"
            visible: visualizationCanvas.viewMode === "spectrum"
            text: visualizationCanvas.selectedSpectrumBin < 0
                ? "FFT bin: none selected"
                : "FFT bin " + visualizationCanvas.selectedSpectrumBin + " · magnitude " + Number(visualizationCanvas.renderedSpectrum[visualizationCanvas.selectedSpectrumBin]).toFixed(3)
            Accessible.name: "FFT selection readout, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending: " : "overlay ready: ") + text
            Accessible.role: Accessible.StaticText
            Accessible.description: "Selected FFT bin and its accepted spectrum magnitude; wheel and keyboard selection update this readout."
            ToolTip.text: "Selected FFT bin and accepted magnitude"
            color: window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "visualizationRecoveryAnnouncement"
            text: window.visualizationRecoveryAnnouncement
            visible: text !== ""
            Accessible.name: "Visualization recovery announcement, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending: " : "overlay ready: ") + text
            Accessible.role: Accessible.StaticText
            Accessible.description: "Live announcement for keyboard or pointer playback recovery actions; " + (window.overlayDisplayRecoveryPending ? "overlay recovery is pending." : "overlay is ready.")
            ToolTip.text: "Latest visualization playback recovery action"
            color: window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "visualizationDeviceRecoveryState"
            text: window.endpointSelectionBridge !== null && window.endpointSelectionBridge.endpoints.length === 0
                ? "No output device detected · connect a device and refresh endpoints"
                : (window.captureMonitorBridge === null
                   ? "Capture permission/device bridge unavailable"
                   : (window.captureMonitorBridge.status === "Error"
                      ? "Capture retry failed · check permission and selected device"
                      : (window.captureMonitorBridge.status === "Reacquiring" ? "Capture reacquiring after a device transition" : "Capture device ready")))
            Accessible.name: "Visualization device recovery state, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending: " : "overlay ready: ") + text
            Accessible.role: Accessible.StaticText
            Accessible.description: "Visible no-device, permission, retry-failure, and reacquisition guidance for visualization capture. " + (window.overlayDisplayRecoveryPending ? "Overlay recovery is pending." : "Overlay is ready.")
            ToolTip.text: "Capture device and permission recovery state; " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
            color: window.captureMonitorBridge && window.captureMonitorBridge.status === "Error" ? "#fca5a5" : window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "visualizationPlaybackEpochFeedback"
            text: visualizationCanvas.playbackSnapshotAligned
                ? "Playback aligned · epoch " + window.playbackBridge.epoch + " · accepted snapshot seek available"
                : (window.visualizationSelectionResetReason !== ""
                   ? "Playback snapshot cleared · " + window.visualizationSelectionResetReason
                   : "Playback source/epoch is not aligned with the accepted snapshot")
            Accessible.name: "Visualization playback epoch feedback, " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending: " : "overlay ready: ") + text
            Accessible.role: Accessible.StaticText
            Accessible.description: "Live playback source and epoch alignment for the accepted visualization snapshot; " + (window.overlayDisplayRecoveryPending ? "overlay recovery is pending." : "overlay is ready.")
            ToolTip.text: "Playback source and epoch alignment for visualization seek; " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
            color: window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "visualizationAcceptedIdentity"
            text: visualizationCanvas.acceptedResultIdentity === ""
                ? "No accepted result identity"
                : "Accepted result identity: " + visualizationCanvas.acceptedResultIdentity
            Accessible.name: "Visualization accepted result identity: " + text
            Accessible.role: Accessible.StaticText
            Accessible.description: "The source, generation, and revision that selection and seek controls currently target."
            ToolTip.text: "Source identity and accepted analysis revision targeted by selection controls"
            color: window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "visualizationStatus"
            text: typeof visualizationPresentation === "undefined"
                  ? "Visualization unavailable"
                  : (visualizationCanvas.renderedWaveform.length === 0 && visualizationCanvas.renderedSpectrum.length === 0
                     ? "Waiting for captured audio data"
                     : "Waveform samples: " + visualizationCanvas.renderedWaveform.length + " · Spectrum bins: " + visualizationCanvas.renderedSpectrum.length)
            Accessible.name: "Visualization data status"
            Accessible.role: Accessible.StaticText
            Accessible.description: text
            color: window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "visualizationDataStatus"
            text: visualizationCanvas.renderedWaveform.length + " waveform samples · " + visualizationCanvas.renderedSpectrum.length + " spectrum bins"
            Accessible.name: "Visualization data status: " + text
            Accessible.role: Accessible.StaticText
            Accessible.description: text
            color: window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            Layout.fillWidth: true
            Layout.preferredHeight: window.compactHeader ? 36 : 28
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "visualizationSelectedDataStatus"
            text: visualizationCanvas.viewMode === "waveform"
                ? (visualizationCanvas.renderedWaveform.length + " samples in selected waveform view")
                : (visualizationCanvas.renderedSpectrum.length + " bins in selected FFT view")
            Accessible.name: "Selected visualization data status: " + text
            Accessible.role: Accessible.StaticText
            Accessible.description: text
            ToolTip.text: "Data available in the selected waveform or FFT view"
            color: window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
        }
        ColumnLayout {
            objectName: "visualizationSelectionControls"
            Layout.fillWidth: true
            spacing: 8
            Accessible.name: "Visualization position selection"
            Accessible.role: Accessible.Grouping
            Accessible.description: "Review or clear the selected waveform or FFT position."
            ToolTip.text: "Visualization position selection and reset"
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Label {
                    objectName: "visualizationSelectionStatus"
                    text: visualizationCanvas.selectedPosition < 0 ? "No visualization position selected" : "Selected visualization position " + Math.round(visualizationCanvas.selectedPosition * 100) + "%"
                    Accessible.name: "Visualization selection status: " + text
                    Accessible.role: Accessible.StaticText
                    Accessible.description: "Click the canvas or use Left/Right/Home/End to select a presentation position. " + text
                    ToolTip.text: "Current selected waveform/FFT position"
                    color: window.themeForegrounds[window.selectedThemeIndex]
                    font.pixelSize: window.compactHeader ? 12 : 14
                    Layout.preferredWidth: 240
                    wrapMode: Text.WordWrap
                }
                Slider {
                    id: visualizationPositionSlider
                    objectName: "visualizationPositionSlider"
                    from: 0
                    to: 1
                    value: visualizationCanvas.selectedPosition < 0 ? 0 : visualizationCanvas.selectedPosition
                    enabled: visualizationCanvas.presentationReady && visualizationCanvas.viewMode === "waveform"
                    activeFocusOnTab: true
                    Accessible.name: "Visualization playhead position"
                    Accessible.role: Accessible.Slider
                    Accessible.description: "Choose a time-aligned waveform position before seeking playback."
                    ToolTip.text: "Choose the waveform playhead position"
                    onMoved: { visualizationCanvas.selectedPosition = value; visualizationCanvas.requestPaint() }
                    Layout.fillWidth: true
                }
            }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                Button {
                    id: clearVisualizationSelection
                    objectName: "clearVisualizationSelection"
                    activeFocusOnTab: true
                    text: "Clear position"
                    ToolTip.text: enabled ? "Clear the selected waveform or FFT position; Escape, Enter, Space, right-click, or double-click also clear" : "No visualization position selected"
                    enabled: visualizationCanvas.selectedPosition >= 0
                    Accessible.name: "Clear visualization position"
                    Accessible.role: Accessible.Button
                    Accessible.description: "Remove the selected waveform or FFT position. Escape, Enter, Space, right-click, and double-click provide equivalent recovery paths."
                    contentItem: Text { text: parent.text; color: window.themeBackgrounds[window.selectedThemeIndex]; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; opacity: parent.enabled ? 1 : 0.65 }
                    background: Rectangle { color: window.themeForegrounds[window.selectedThemeIndex]; radius: 5; opacity: parent.enabled ? 1 : 0.35 }
                    implicitWidth: window.compactHeader ? 104 : 128
                    onClicked: window.clearVisualizationPositionAndFocus()
                }
                Button {
                    objectName: "seekVisualizationSelection"
                    activeFocusOnTab: true
                    text: "Seek to position"
                    enabled: visualizationCanvas.selectedPosition >= 0
                        && visualizationCanvas.acceptedResultIdentity !== ""
                        && visualizationCanvas.playbackSnapshotAligned
                        && typeof visualizationPresentation !== "undefined"
                        && visualizationCanvas.renderedWaveform.length > 0
                    Accessible.name: "Seek playback to visualization position"
                    Accessible.role: Accessible.Button
                    Accessible.description: enabled
                        ? "Seek playback to the selected waveform position using the available waveform sample span."
                        : "Select a waveform position and start playback before seeking."
                    ToolTip.text: enabled ? "Seek playback to the selected waveform position" : "Seeking requires an active playback source and waveform data"
                    onClicked: window.seekPlaybackToVisualizationPosition(visualizationCanvas.selectedPosition, visualizationCanvas.renderedWaveform.length)
                }
                Button {
                    id: reopenSelectedPlayback
                    objectName: "reopenSelectedPlayback"
                    activeFocusOnTab: true
                    text: "Reopen selected"
                    enabled: window.playbackBridge !== null && window.selectedAudioUrl.toString() !== ""
                    Accessible.name: "Reopen selected Library track"
                    Accessible.role: Accessible.Button
                    Accessible.description: enabled
                        ? "Start or replace playback with the currently selected Library track at frame zero."
                        : "Select a Library track before reopening playback."
                    ToolTip.text: enabled ? "Reopen the selected Library track from the beginning" : "Select a Library track first"
                    onClicked: { window.reopenSelectedPlayback(); reopenSelectedPlayback.forceActiveFocus() }
                }
                Button {
                    objectName: "resumeVisualizationPlayback"
                    activeFocusOnTab: true
                    text: "Resume playback"
                    enabled: window.playbackBridge !== null && window.playbackBridge.state === "Paused"
                    Accessible.name: "Resume playback for visualization"
                    Accessible.role: Accessible.Button
                    Accessible.description: enabled ? "Resume playback while retaining the accepted visualization snapshot." : "Playback must be paused to resume it."
                    ToolTip.text: enabled ? "Resume playback without clearing the accepted snapshot" : "Resume is available when playback is paused"
                    onClicked: window.togglePlaybackPause()
                }
                Button {
                    objectName: "stopVisualizationPlayback"
                    activeFocusOnTab: true
                    text: "Stop playback"
                    enabled: window.playbackBridge !== null && window.playbackBridge.state !== "Stopped"
                    Accessible.name: "Stop playback and clear visualization"
                    Accessible.role: Accessible.Button
                    Accessible.description: enabled ? "Stop playback and clear the accepted visualization snapshot." : "Playback is already stopped."
                    ToolTip.text: enabled ? "Stop playback and clear the accepted visualization snapshot" : "Playback is already stopped"
                    onClicked: window.stopPlaybackWithRecovery("Playback stopped; accepted snapshot cleared.")
                }
            }
        }
        Label {
            objectName: "visualizationRevisionStatus"
            text: typeof visualizationPresentation === "undefined"
                ? "No visualization generation is active"
                : "Visualization generation " + visualizationPresentation.generation + " · revision " + visualizationPresentation.revision
            Accessible.name: "Visualization generation status: " + text
            Accessible.role: Accessible.StaticText
            Accessible.description: text
            ToolTip.text: "Current accepted visualization generation and revision"
            color: window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "visualizationCaptureStatus"
            text: window.liveBridge.status === "Stopped" ? "Capture is stopped; start monitoring to populate the visualization." : "Capture is active; visualization updates from the current output stream."
            Accessible.name: "Visualization capture status: " + text
            Accessible.role: Accessible.StaticText
            Accessible.description: text
            ToolTip.text: "Current capture state feeding waveform and FFT data"
            color: window.liveBridge.status === "Error" ? "#fca5a5" : window.themeForegrounds[window.selectedThemeIndex]
            font.pixelSize: window.compactHeader ? 12 : 14
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            wrapMode: Text.WordWrap
        }
    }
}
