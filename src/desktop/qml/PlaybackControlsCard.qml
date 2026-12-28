import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Frame {
    id: root
    required property var window
    property alias openPlayback: openPlayback
    property alias playSelectedTrack: playSelectedTrack
    property alias reopenSelectedPlayback: reopenSelectedPlayback
    property alias pausePlayback: pausePlayback
    property alias stopPlayback: stopPlayback
    property alias seekBackPlayback: seekBackPlayback
    property alias seekSeconds: seekSeconds
    property alias seekForwardPlayback: seekForwardPlayback
    property alias seekFrame: seekFrame
    property alias seekToFrame: seekToFrame
    property alias playbackDevice: playbackDevice
    property alias playbackSampleRate: playbackSampleRate
    property alias playbackChannels: playbackChannels
    property alias startNativePlayback: startNativePlayback
    property alias retryNativePlayback: retryNativePlayback

    Layout.fillWidth: true
    padding: 14
    background: Rectangle {
        color: window.activeSurface
        border.color: window.activeBorder
        border.width: 1
        radius: window.v2Tokens.radiusLg
    }

    Binding { target: seekBackPlayback; property: "enabled"; value: window.playbackBridge !== null && window.playbackBridge.state !== "Stopped" && window.playbackMatchesSelection }
    Binding { target: seekForwardPlayback; property: "enabled"; value: window.playbackBridge !== null && window.playbackBridge.state !== "Stopped" && window.playbackMatchesSelection }
    Binding { target: seekToFrame; property: "enabled"; value: window.playbackBridge !== null && window.playbackBridge.state !== "Stopped" && window.playbackMatchesSelection }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10
        objectName: "playbackControls"
        Accessible.name: "Playback controls"
        Accessible.role: Accessible.Grouping
        Accessible.description: "Open, configure, and control playback for the selected audio source."
        ToolTip.text: window.playbackBridge ? "Playback controls; current state: " + window.playbackBridge.state : "Playback controls are unavailable"
        Label {
            text: "Playback"
            color: window.activeFg
            font.pixelSize: 15
            font.bold: true
        }
        Flow {
            Layout.fillWidth: true
            spacing: 8
            Button { id: openPlayback; text: "Open"; objectName: "openPlayback"; activeFocusOnTab: true; Accessible.name: "Open selected playback source"; Accessible.role: Accessible.Button; Accessible.description: window.selectedAudioUrl.toString() === "" ? "Select an audio source before opening playback" : "Open the selected audio source for playback"; ToolTip.text: "Open the selected audio source for playback"; enabled: window.selectedAudioUrl.toString() !== "" && window.playbackBridge; onClicked: { const accepted = window.playbackBridge.openSource(window.selectedAudioUrl, window.playbackBridge.epoch + 1); if (accepted) window.clearVisualizationForCaptureState("Playback source opened; previous visualization evidence is stale until fresh accepted analysis."); window.announceCaptureRecoveryState(accepted ? "Selected Library playback source opened." : "Selected Library playback source could not be opened."); openPlayback.forceActiveFocus() } }
            Button {
                id: playSelectedTrack
                text: "Play selected"
                objectName: "playSelectedTrack"
                activeFocusOnTab: true
                Accessible.name: "Play selected Library track"
                Accessible.role: Accessible.Button
                Accessible.description: window.selectedAudioUrl.toString() === "" ? "Select an audio source before starting playback" : "Open and play the selected Library source"
                ToolTip.text: "Play the selected Library track"
                enabled: window.selectedAudioUrl.toString() !== "" && window.playbackBridge
                onClicked: { window.playSelectedLibraryTrack(); playSelectedTrack.forceActiveFocus() }
            }
            Button {
                id: reopenSelectedPlayback
                text: "Reopen selected"
                objectName: "reopenSelectedPlayback"
                visible: window.selectedAudioUrl.toString() !== "" && window.playbackBridge && !window.playbackMatchesSelection
                enabled: visible
                Accessible.name: "Reopen selected playback source"
                Accessible.role: Accessible.Button
                Accessible.description: "Replace the current playback source with the selected audio source: " + window.selectedName
                ToolTip.text: "Replace playback with the selected audio source"
                onClicked: { window.reopenSelectedLibraryTrack(); reopenSelectedPlayback.forceActiveFocus() }
            }
            Button { id: pausePlayback; text: window.playbackBridge && window.playbackBridge.state === "Paused" ? "Resume" : "Pause"; objectName: "pausePlayback"; Accessible.name: text + " playback"; Accessible.role: Accessible.Button; Accessible.description: window.playbackBridge && window.playbackBridge.state === "Paused" ? "Resume the selected audio source." : "Pause the selected audio source."; ToolTip.text: "Pause or resume playback"; enabled: window.playbackBridge && (window.playbackBridge.state === "Playing" || window.playbackBridge.state === "Paused"); onClicked: { window.togglePlaybackPause(); pausePlayback.forceActiveFocus() } }
            Button { id: stopPlayback; text: "Stop"; objectName: "stopPlayback"; Accessible.name: "Stop playback"; Accessible.role: Accessible.Button; Accessible.description: "Stop playback and clear the current source."; ToolTip.text: "Stop playback and clear the current source"; enabled: window.playbackBridge && window.playbackBridge.state !== "Stopped"; onClicked: { window.stopPlaybackWithRecovery("Playback stopped; the source is ready to reopen or select another file."); stopPlayback.forceActiveFocus() } }
            Button { id: seekBackPlayback; text: "−" + seekSeconds.value + " s"; objectName: "seekBackPlayback"; Accessible.name: seekSeconds.value === 5 ? "Seek backward five seconds" : "Seek backward " + seekSeconds.value + " seconds"; Accessible.role: Accessible.Button; Accessible.description: "Move playback backward by the selected number of seconds at the selected sample rate"; ToolTip.text: "Seek backward " + seekSeconds.value + " seconds"; enabled: window.playbackBridge && window.playbackBridge.state !== "Stopped"; onClicked: { if (window.playbackBridge && window.playbackBridge.state !== "Stopped") { window.playbackBridge.seek(Math.max(0, window.playbackBridge.currentFrame - seekSeconds.value * playbackSampleRate.value), window.playbackBridge.epoch + 1); window.announceCaptureRecoveryState("Playback sought backward " + seekSeconds.value + " seconds."); seekBackPlayback.forceActiveFocus() } else { window.announceCaptureRecoveryState("Seek backward is no longer available because playback stopped.") } } }
            SpinBox {
                id: seekSeconds
                objectName: "seekSeconds"
                from: 1
                to: 60
                value: 5
                editable: true
                activeFocusOnTab: true
                implicitWidth: 110
                Accessible.name: "Seek step seconds"
                Accessible.role: Accessible.SpinBox
                Accessible.description: "Choose the number of seconds moved by the backward and forward seek buttons"
                ToolTip.text: "Choose the playback seek step in seconds"
            }
            Button { id: seekForwardPlayback; text: "+" + seekSeconds.value + " s"; objectName: "seekForwardPlayback"; Accessible.name: seekSeconds.value === 5 ? "Seek forward five seconds" : "Seek forward " + seekSeconds.value + " seconds"; Accessible.role: Accessible.Button; Accessible.description: "Move playback forward by the selected number of seconds at the selected sample rate"; ToolTip.text: "Seek forward " + seekSeconds.value + " seconds"; enabled: window.playbackBridge && window.playbackBridge.state !== "Stopped"; onClicked: { if (window.playbackBridge && window.playbackBridge.state !== "Stopped") { window.playbackBridge.seek(window.playbackBridge.currentFrame + seekSeconds.value * playbackSampleRate.value, window.playbackBridge.epoch + 1); window.announceCaptureRecoveryState("Playback sought forward " + seekSeconds.value + " seconds."); seekForwardPlayback.forceActiveFocus() } else { window.announceCaptureRecoveryState("Seek forward is no longer available because playback stopped.") } } }
            SpinBox {
                id: seekFrame
                objectName: "seekFrame"
                from: 0
                to: 2147483647
                value: window.playbackBridge ? Math.min(seekFrame.to, window.playbackBridge.currentFrame) : 0
                editable: true
                implicitWidth: 130
                enabled: window.playbackBridge && window.playbackBridge.state !== "Stopped"
                Accessible.name: "Seek target frame"
                Accessible.role: Accessible.SpinBox
                Accessible.description: "Enter an audio frame and apply it as the playback position"
                ToolTip.text: "Enter a source frame, then choose Seek"
            }
            Button { id: seekToFrame; text: "Seek"; objectName: "seekToFrame"; enabled: seekFrame.enabled; Accessible.name: "Seek to entered frame"; Accessible.role: Accessible.Button; Accessible.description: "Seek playback to the entered audio frame"; ToolTip.text: "Seek playback to the entered source frame"; onClicked: { if (window.playbackBridge && window.playbackBridge.state !== "Stopped") { window.playbackBridge.seek(seekFrame.value, window.playbackBridge.epoch + 1); window.announceCaptureRecoveryState("Playback seek requested to frame " + seekFrame.value + "."); seekToFrame.forceActiveFocus() } else { window.announceCaptureRecoveryState("Seek is no longer available because playback stopped.") } } }
        }
        Flow {
            Layout.fillWidth: true
            spacing: 8
            ComboBox {
                id: playbackDevice
                objectName: "playbackDevice"
                implicitWidth: 220
                model: window.playbackBridge ? window.playbackBridge.devices : []
                activeFocusOnTab: true
                enabled: window.playbackBridge
                Accessible.name: "Playback output device"
                Accessible.role: Accessible.ComboBox
                Accessible.description: currentText !== "" ? "Current output device: " + currentText + ". Choose the native playback output device." : "No output device selected. Choose the native playback output device."
                ToolTip.text: "Choose the output device used for native playback"
                onActivated: if (window.playbackBridge) window.playbackBridge.deviceId = window.playbackDeviceIdAt(currentIndex, currentText)
            }
            Button {
                text: "Refresh outputs"
                objectName: "refreshPlaybackDevices"
                activeFocusOnTab: true
                enabled: window.playbackBridge
                Accessible.name: "Refresh playback outputs"
                Accessible.role: Accessible.Button
                Accessible.description: "Refresh native playback output devices"
                ToolTip.text: "Refresh the available playback output devices"
                onClicked: { window.refreshPlaybackOutputs(); playbackDevice.forceActiveFocus() }
            }
            SpinBox {
                id: playbackSampleRate
                objectName: "playbackSampleRate"
                activeFocusOnTab: true
                from: 8000
                to: 192000
                value: 44100
                editable: true
                implicitWidth: 130
                Accessible.name: "Playback sample rate"
                Accessible.role: Accessible.SpinBox
                Accessible.description: "Native playback sample rate in hertz"
                ToolTip.text: "Choose the native playback sample rate in hertz"
            }
            SpinBox {
                id: playbackChannels
                objectName: "playbackChannels"
                activeFocusOnTab: true
                from: 1
                to: 8
                value: 2
                editable: true
                implicitWidth: 100
                Accessible.name: "Playback channels"
                Accessible.role: Accessible.SpinBox
                Accessible.description: "Native playback channel count"
                ToolTip.text: "Choose the native playback channel count"
            }
            Button { id: startNativePlayback; text: "Start native"; objectName: "startNativePlayback"; enabled: window.playbackBridge && playbackDevice.currentIndex >= 0; Accessible.name: "Start native playback"; Accessible.role: Accessible.Button; Accessible.description: window.playbackBridge ? "Start native playback at " + playbackSampleRate.value + " hertz with " + playbackChannels.value + " channels on the selected output device" : "Native playback is unavailable in this build"; ToolTip.text: "Start native playback using the selected format"; onClicked: { window.startNativePlaybackOutput(); startNativePlayback.forceActiveFocus() } }
            Button { id: retryNativePlayback; text: "Retry native"; objectName: "retryNativePlayback"; visible: window.playbackBridge && window.playbackBridge.nativeError !== ""; enabled: visible; Accessible.name: "Retry native playback"; Accessible.role: Accessible.Button; Accessible.description: "Retry starting native playback after an output error"; ToolTip.text: "Retry native playback after the output error"; onClicked: { window.retryNativePlaybackOutput(); retryNativePlayback.forceActiveFocus() } }
        }
        Flow {
            Layout.fillWidth: true
            spacing: 14
            Label { text: window.playbackBridge ? "Playback: " + window.playbackBridge.state : "Playback unavailable"; color: window.activeFg; font.pixelSize: 12; objectName: "playbackState"; Accessible.name: "Playback state: " + text; Accessible.role: Accessible.StaticText; Accessible.description: text; ToolTip.text: "Current native playback state" }
            Label { text: window.playbackBridge && window.playbackBridge.nativeRunning ? "Native output active" : "Native output stopped"; color: window.activeMuted; font.pixelSize: 12; objectName: "nativePlaybackState"; Accessible.name: "Native playback state: " + text; Accessible.role: Accessible.StaticText; Accessible.description: text; ToolTip.text: "Current native output running state" }
            Label { text: window.playbackBridge && window.playbackBridge.source.toString() !== "" ? "Source: " + window.playbackBridge.source.fileName : "No source opened"; color: window.activeMuted; font.pixelSize: 12; objectName: "playbackSource"; Accessible.name: "Playback source: " + text; Accessible.role: Accessible.StaticText; Accessible.description: text; ToolTip.text: "Current playback source"; elide: Text.ElideMiddle }
            Label { text: window.playbackBridge ? "Frame " + window.playbackBridge.currentFrame + " · Epoch " + window.playbackBridge.epoch : ""; color: window.activeMuted; font.pixelSize: 12; objectName: "playbackPosition"; Accessible.name: "Playback position: " + text; Accessible.role: Accessible.StaticText; Accessible.description: text; ToolTip.text: "Current source frame and playback epoch" }
            Label { text: window.playbackMatchesSelection ? "Playing selected source" : (window.selectedAudioUrl.toString() !== "" && window.playbackBridge && window.playbackBridge.source.toString() !== "" ? "Playback is on another source" : ""); color: window.activeAccent; font.pixelSize: 12; objectName: "playbackSelectionStatus"; Accessible.name: "Playback selection status: " + text; Accessible.role: Accessible.StaticText; Accessible.description: text; ToolTip.text: "Whether playback matches the selected library source"; visible: text !== "" }
        }
        Label { text: window.playbackBridge ? window.playbackBridge.nativeError : ""; color: window.v2Tokens.danger; font.pixelSize: 12; objectName: "nativePlaybackError"; Accessible.name: "Native playback error: " + text; Accessible.role: Accessible.StaticText; Accessible.description: text; ToolTip.text: "Native playback error details"; visible: text !== ""; wrapMode: Text.WordWrap; Layout.fillWidth: true }
        Label { text: window.playbackBridge && window.playbackBridge.state !== "Stopped" ? "Seek uses audio frames; track duration is not available yet." : ""; color: window.activeMuted; font.pixelSize: 12; objectName: "playbackSeekLimitation"; Accessible.name: "Playback seek limitation: " + text; Accessible.role: Accessible.StaticText; Accessible.description: text; ToolTip.text: "Playback seek currently uses source audio frames"; visible: text !== ""; wrapMode: Text.WordWrap; Layout.fillWidth: true }
        Label { text: window.playbackBridge === null ? "Seek unavailable until playback is connected" : (window.playbackBridge.state === "Stopped" ? "Seek unavailable while playback is stopped" : (!window.playbackMatchesSelection ? "Seek unavailable until the selected source is reopened" : "Seek ready for the selected source")); color: window.activeMuted; font.pixelSize: 12; objectName: "playbackSeekActionStatus"; Accessible.name: "Playback seek action status: " + text; Accessible.role: Accessible.StaticText; Accessible.description: text + ". Seek operates on source audio frames and does not modify the source file."; ToolTip.text: "Current playback seek availability"; Layout.fillWidth: true; wrapMode: Text.WordWrap }
        Label {
            objectName: "playbackSourceIdentityStatus"
            visible: window.playbackBridge !== null && window.playbackBridge.source.toString() !== ""
            color: window.activeMuted
            font.pixelSize: 12
            text: visible ? (window.playbackMatchesSelection ? "Playback source identity: selected Library source" : "Playback source identity: differs from selected Library source") : ""
            Accessible.name: "Playback source identity: " + text
            Accessible.role: Accessible.StaticText
            Accessible.description: visible ? text + ". Reopen selected playback when the identities differ; source audio remains unchanged." : "No playback source identity is available."
            ToolTip.text: "Playback source identity compared with Library selection"
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "playbackRecoveryStatus"
            visible: window.playbackBridge !== null && (window.playbackBridge.nativeError !== "" || !window.playbackMatchesSelection)
            color: window.v2Tokens.warning
            font.pixelSize: 12
            text: visible && window.playbackBridge.nativeError !== "" ? "Playback recovery: " + window.playbackBridge.nativeError : visible ? "Playback recovery: reopen the selected source to align playback with the Library selection" : ""
            Accessible.name: "Playback recovery status: " + text
            Accessible.role: Accessible.StaticText
            Accessible.description: visible ? text + ". The selected audio source remains unchanged." : "Playback recovery is not required."
            ToolTip.text: "Playback recovery and source alignment status"
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "playbackUnavailable"
            color: window.activeMuted
            font.pixelSize: 12
            text: "Playback controls are unavailable in this build; metadata and analysis details remain read-only."
            visible: !window.playbackBridge
            Accessible.name: "Playback availability: " + text
            Accessible.role: Accessible.StaticText
            Accessible.description: text + " Treat this as provisional evidence until source-linked analysis is accepted."
            ToolTip.text: "Playback controls unavailable; metadata remains read-only"
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
    }
}
