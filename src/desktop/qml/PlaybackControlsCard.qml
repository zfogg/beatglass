import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Frame {
    id: root
    required property var appWindow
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
        color: root.appWindow.activeSurface
        border.color: root.appWindow.activeBorder
        border.width: 1
        radius: root.appWindow.v2Tokens.radiusLg
    }

    Binding { target: seekBackPlayback; property: "enabled"; value: root.appWindow.playbackBridge !== null && root.appWindow.playbackBridge.state !== "Stopped" && root.appWindow.playbackMatchesSelection }
    Binding { target: seekForwardPlayback; property: "enabled"; value: root.appWindow.playbackBridge !== null && root.appWindow.playbackBridge.state !== "Stopped" && root.appWindow.playbackMatchesSelection }
    Binding { target: seekToFrame; property: "enabled"; value: root.appWindow.playbackBridge !== null && root.appWindow.playbackBridge.state !== "Stopped" && root.appWindow.playbackMatchesSelection }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10
        objectName: "playbackControls"
        Accessible.name: "Playback controls"
        Accessible.role: Accessible.Grouping
        Accessible.description: "Open, configure, and control playback for the selected audio source."
        ToolTip.text: root.appWindow.playbackBridge ? "Playback controls; current state: " + root.appWindow.playbackBridge.state : "Playback controls are unavailable"
        Label {
            text: "Playback"
            color: root.appWindow.activeFg
            font.pixelSize: 15
            font.bold: true
        }
        Flow {
            Layout.fillWidth: true
            spacing: 8
            Button {
                id: openPlayback
                text: "Open"
                objectName: "openPlayback"
                activeFocusOnTab: true
                Accessible.name: "Open selected playback source"
                Accessible.role: Accessible.Button
                Accessible.description: root.appWindow.selectedAudioUrl.toString() === "" ? "Select an audio source before opening playback" : "Open the selected audio source for playback"
                ToolTip.text: "Open the selected audio source for playback"
                enabled: root.appWindow.selectedAudioUrl.toString() !== "" && root.appWindow.playbackBridge
                onClicked: {
                    const accepted = root.appWindow.playbackBridge.openSource(root.appWindow.selectedAudioUrl, root.appWindow.playbackBridge.epoch + 1)
                    if (accepted) root.appWindow.clearVisualizationForCaptureState("Playback source opened; previous visualization evidence is stale until fresh accepted analysis.")
                    root.appWindow.announceCaptureRecoveryState(accepted ? "Selected Library playback source opened." : "Selected Library playback source could not be opened.")
                    openPlayback.forceActiveFocus()
                }
            }
            Button {
                id: playSelectedTrack
                text: "Play selected"
                objectName: "playSelectedTrack"
                activeFocusOnTab: true
                Accessible.name: "Play selected Library track"
                Accessible.role: Accessible.Button
                Accessible.description: root.appWindow.selectedAudioUrl.toString() === "" ? "Select an audio source before starting playback" : "Open and play the selected Library source"
                ToolTip.text: "Play the selected Library track"
                enabled: root.appWindow.selectedAudioUrl.toString() !== "" && root.appWindow.playbackBridge
                onClicked: { root.appWindow.playSelectedLibraryTrack(); playSelectedTrack.forceActiveFocus() }
            }
            Button {
                id: reopenSelectedPlayback
                text: "Reopen selected"
                objectName: "reopenSelectedPlayback"
                visible: root.appWindow.selectedAudioUrl.toString() !== "" && root.appWindow.playbackBridge && !root.appWindow.playbackMatchesSelection
                enabled: visible
                Accessible.name: "Reopen selected playback source"
                Accessible.role: Accessible.Button
                Accessible.description: "Replace the current playback source with the selected audio source: " + root.appWindow.selectedName
                ToolTip.text: "Replace playback with the selected audio source"
                onClicked: { root.appWindow.reopenSelectedLibraryTrack(); reopenSelectedPlayback.forceActiveFocus() }
            }
            Button {
                id: pausePlayback
                text: root.appWindow.playbackBridge && root.appWindow.playbackBridge.state === "Paused" ? "Resume" : "Pause"
                objectName: "pausePlayback"
                Accessible.name: text + " playback"
                Accessible.role: Accessible.Button
                Accessible.description: root.appWindow.playbackBridge && root.appWindow.playbackBridge.state === "Paused" ? "Resume the selected audio source." : "Pause the selected audio source."
                ToolTip.text: "Pause or resume playback"
                enabled: root.appWindow.playbackBridge && (root.appWindow.playbackBridge.state === "Playing" || root.appWindow.playbackBridge.state === "Paused")
                onClicked: { root.appWindow.togglePlaybackPause(); pausePlayback.forceActiveFocus() }
            }
            Button {
                id: stopPlayback
                text: "Stop"
                objectName: "stopPlayback"
                Accessible.name: "Stop playback"
                Accessible.role: Accessible.Button
                Accessible.description: "Stop playback and clear the current source."
                ToolTip.text: "Stop playback and clear the current source"
                enabled: root.appWindow.playbackBridge && root.appWindow.playbackBridge.state !== "Stopped"
                onClicked: { root.appWindow.stopPlaybackWithRecovery("Playback stopped; the source is ready to reopen or select another file."); stopPlayback.forceActiveFocus() }
            }
            Button {
                id: seekBackPlayback
                text: "−" + seekSeconds.value + " s"
                objectName: "seekBackPlayback"
                Accessible.name: seekSeconds.value === 5 ? "Seek backward five seconds" : "Seek backward " + seekSeconds.value + " seconds"
                Accessible.role: Accessible.Button
                Accessible.description: "Move playback backward by the selected number of seconds at the selected sample rate"
                ToolTip.text: "Seek backward " + seekSeconds.value + " seconds"
                enabled: root.appWindow.playbackBridge && root.appWindow.playbackBridge.state !== "Stopped"
                onClicked: {
                    if (root.appWindow.playbackBridge && root.appWindow.playbackBridge.state !== "Stopped") {
                        root.appWindow.playbackBridge.seek(Math.max(0, root.appWindow.playbackBridge.currentFrame - seekSeconds.value * playbackSampleRate.value), root.appWindow.playbackBridge.epoch + 1)
                        root.appWindow.announceCaptureRecoveryState("Playback sought backward " + seekSeconds.value + " seconds.")
                        seekBackPlayback.forceActiveFocus()
                    } else {
                        root.appWindow.announceCaptureRecoveryState("Seek backward is no longer available because playback stopped.")
                    }
                }
            }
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
            Button {
                id: seekForwardPlayback
                text: "+" + seekSeconds.value + " s"
                objectName: "seekForwardPlayback"
                Accessible.name: seekSeconds.value === 5 ? "Seek forward five seconds" : "Seek forward " + seekSeconds.value + " seconds"
                Accessible.role: Accessible.Button
                Accessible.description: "Move playback forward by the selected number of seconds at the selected sample rate"
                ToolTip.text: "Seek forward " + seekSeconds.value + " seconds"
                enabled: root.appWindow.playbackBridge && root.appWindow.playbackBridge.state !== "Stopped"
                onClicked: {
                    if (root.appWindow.playbackBridge && root.appWindow.playbackBridge.state !== "Stopped") {
                        root.appWindow.playbackBridge.seek(root.appWindow.playbackBridge.currentFrame + seekSeconds.value * playbackSampleRate.value, root.appWindow.playbackBridge.epoch + 1)
                        root.appWindow.announceCaptureRecoveryState("Playback sought forward " + seekSeconds.value + " seconds.")
                        seekForwardPlayback.forceActiveFocus()
                    } else {
                        root.appWindow.announceCaptureRecoveryState("Seek forward is no longer available because playback stopped.")
                    }
                }
            }
            SpinBox {
                id: seekFrame
                objectName: "seekFrame"
                from: 0
                to: 2147483647
                value: root.appWindow.playbackBridge ? Math.min(seekFrame.to, root.appWindow.playbackBridge.currentFrame) : 0
                editable: true
                implicitWidth: 130
                enabled: root.appWindow.playbackBridge && root.appWindow.playbackBridge.state !== "Stopped"
                Accessible.name: "Seek target frame"
                Accessible.role: Accessible.SpinBox
                Accessible.description: "Enter an audio frame and apply it as the playback position"
                ToolTip.text: "Enter a source frame, then choose Seek"
            }
            Button {
                id: seekToFrame
                text: "Seek"
                objectName: "seekToFrame"
                enabled: seekFrame.enabled
                Accessible.name: "Seek to entered frame"
                Accessible.role: Accessible.Button
                Accessible.description: "Seek playback to the entered audio frame"
                ToolTip.text: "Seek playback to the entered source frame"
                onClicked: {
                    if (root.appWindow.playbackBridge && root.appWindow.playbackBridge.state !== "Stopped") {
                        root.appWindow.playbackBridge.seek(seekFrame.value, root.appWindow.playbackBridge.epoch + 1)
                        root.appWindow.announceCaptureRecoveryState("Playback seek requested to frame " + seekFrame.value + ".")
                        seekToFrame.forceActiveFocus()
                    } else {
                        root.appWindow.announceCaptureRecoveryState("Seek is no longer available because playback stopped.")
                    }
                }
            }
        }
        Flow {
            Layout.fillWidth: true
            spacing: 8
            ComboBox {
                id: playbackDevice
                objectName: "playbackDevice"
                implicitWidth: 220
                model: root.appWindow.playbackBridge ? root.appWindow.playbackBridge.devices : []
                activeFocusOnTab: true
                enabled: root.appWindow.playbackBridge
                Accessible.name: "Playback output device"
                Accessible.role: Accessible.ComboBox
                Accessible.description: currentText !== "" ? "Current output device: " + currentText + ". Choose the native playback output device." : "No output device selected. Choose the native playback output device."
                ToolTip.text: "Choose the output device used for native playback"
                onActivated: if (root.appWindow.playbackBridge) root.appWindow.playbackBridge.deviceId = root.appWindow.playbackDeviceIdAt(currentIndex, currentText)
            }
            Button {
                text: "Refresh outputs"
                objectName: "refreshPlaybackDevices"
                activeFocusOnTab: true
                enabled: root.appWindow.playbackBridge
                Accessible.name: "Refresh playback outputs"
                Accessible.role: Accessible.Button
                Accessible.description: "Refresh native playback output devices"
                ToolTip.text: "Refresh the available playback output devices"
                onClicked: { root.appWindow.refreshPlaybackOutputs(); playbackDevice.forceActiveFocus() }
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
            Button {
                id: startNativePlayback
                text: "Start native"
                objectName: "startNativePlayback"
                enabled: root.appWindow.playbackBridge && playbackDevice.currentIndex >= 0
                Accessible.name: "Start native playback"
                Accessible.role: Accessible.Button
                Accessible.description: root.appWindow.playbackBridge ? "Start native playback at " + playbackSampleRate.value + " hertz with " + playbackChannels.value + " channels on the selected output device" : "Native playback is unavailable in this build"
                ToolTip.text: "Start native playback using the selected format"
                onClicked: { root.appWindow.startNativePlaybackOutput(); startNativePlayback.forceActiveFocus() }
            }
            Button {
                id: retryNativePlayback
                text: "Retry native"
                objectName: "retryNativePlayback"
                visible: root.appWindow.playbackBridge && root.appWindow.playbackBridge.nativeError !== ""
                enabled: visible
                Accessible.name: "Retry native playback"
                Accessible.role: Accessible.Button
                Accessible.description: "Retry starting native playback after an output error"
                ToolTip.text: "Retry native playback after the output error"
                onClicked: { root.appWindow.retryNativePlaybackOutput(); retryNativePlayback.forceActiveFocus() }
            }
        }
        Flow {
            Layout.fillWidth: true
            spacing: 14
            Label { text: root.appWindow.playbackBridge ? "Playback: " + root.appWindow.playbackBridge.state : "Playback unavailable"; color: root.appWindow.activeFg; font.pixelSize: 12; objectName: "playbackState"; Accessible.name: "Playback state: " + text; Accessible.role: Accessible.StaticText; Accessible.description: text; ToolTip.text: "Current native playback state" }
            Label { text: root.appWindow.playbackBridge && root.appWindow.playbackBridge.nativeRunning ? "Native output active" : "Native output stopped"; color: root.appWindow.activeMuted; font.pixelSize: 12; objectName: "nativePlaybackState"; Accessible.name: "Native playback state: " + text; Accessible.role: Accessible.StaticText; Accessible.description: text; ToolTip.text: "Current native output running state" }
            Label { text: root.appWindow.playbackBridge && root.appWindow.playbackBridge.source.toString() !== "" ? "Source: " + root.appWindow.playbackBridge.source.fileName : "No source opened"; color: root.appWindow.activeMuted; font.pixelSize: 12; objectName: "playbackSource"; Accessible.name: "Playback source: " + text; Accessible.role: Accessible.StaticText; Accessible.description: text; ToolTip.text: "Current playback source"; elide: Text.ElideMiddle }
            Label { text: root.appWindow.playbackBridge ? "Frame " + root.appWindow.playbackBridge.currentFrame + " · Epoch " + root.appWindow.playbackBridge.epoch : ""; color: root.appWindow.activeMuted; font.pixelSize: 12; objectName: "playbackPosition"; Accessible.name: "Playback position: " + text; Accessible.role: Accessible.StaticText; Accessible.description: text; ToolTip.text: "Current source frame and playback epoch" }
            Label { text: root.appWindow.playbackMatchesSelection ? "Playing selected source" : (root.appWindow.selectedAudioUrl.toString() !== "" && root.appWindow.playbackBridge && root.appWindow.playbackBridge.source.toString() !== "" ? "Playback is on another source" : ""); color: root.appWindow.activeAccent; font.pixelSize: 12; objectName: "playbackSelectionStatus"; Accessible.name: "Playback selection status: " + text; Accessible.role: Accessible.StaticText; Accessible.description: text; ToolTip.text: "Whether playback matches the selected library source"; visible: text !== "" }
        }
        Label { text: root.appWindow.playbackBridge ? root.appWindow.playbackBridge.nativeError : ""; color: root.appWindow.v2Tokens.danger; font.pixelSize: 12; objectName: "nativePlaybackError"; Accessible.name: "Native playback error: " + text; Accessible.role: Accessible.StaticText; Accessible.description: text; ToolTip.text: "Native playback error details"; visible: text !== ""; wrapMode: Text.WordWrap; Layout.fillWidth: true }
        Label { text: root.appWindow.playbackBridge && root.appWindow.playbackBridge.state !== "Stopped" ? "Seek uses audio frames; track duration is not available yet." : ""; color: root.appWindow.activeMuted; font.pixelSize: 12; objectName: "playbackSeekLimitation"; Accessible.name: "Playback seek limitation: " + text; Accessible.role: Accessible.StaticText; Accessible.description: text; ToolTip.text: "Playback seek currently uses source audio frames"; visible: text !== ""; wrapMode: Text.WordWrap; Layout.fillWidth: true }
        Label { text: root.appWindow.playbackBridge === null ? "Seek unavailable until playback is connected" : (root.appWindow.playbackBridge.state === "Stopped" ? "Seek unavailable while playback is stopped" : (!root.appWindow.playbackMatchesSelection ? "Seek unavailable until the selected source is reopened" : "Seek ready for the selected source")); color: root.appWindow.activeMuted; font.pixelSize: 12; objectName: "playbackSeekActionStatus"; Accessible.name: "Playback seek action status: " + text; Accessible.role: Accessible.StaticText; Accessible.description: text + ". Seek operates on source audio frames and does not modify the source file."; ToolTip.text: "Current playback seek availability"; Layout.fillWidth: true; wrapMode: Text.WordWrap }
        Label {
            objectName: "playbackSourceIdentityStatus"
            visible: root.appWindow.playbackBridge !== null && root.appWindow.playbackBridge.source.toString() !== ""
            color: root.appWindow.activeMuted
            font.pixelSize: 12
            text: visible ? (root.appWindow.playbackMatchesSelection ? "Playback source identity: selected Library source" : "Playback source identity: differs from selected Library source") : ""
            Accessible.name: "Playback source identity: " + text
            Accessible.role: Accessible.StaticText
            Accessible.description: visible ? text + ". Reopen selected playback when the identities differ; source audio remains unchanged." : "No playback source identity is available."
            ToolTip.text: "Playback source identity compared with Library selection"
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "playbackRecoveryStatus"
            visible: root.appWindow.playbackBridge !== null && (root.appWindow.playbackBridge.nativeError !== "" || !root.appWindow.playbackMatchesSelection)
            color: root.appWindow.v2Tokens.warning
            font.pixelSize: 12
            text: visible && root.appWindow.playbackBridge.nativeError !== "" ? "Playback recovery: " + root.appWindow.playbackBridge.nativeError : visible ? "Playback recovery: reopen the selected source to align playback with the Library selection" : ""
            Accessible.name: "Playback recovery status: " + text
            Accessible.role: Accessible.StaticText
            Accessible.description: visible ? text + ". The selected audio source remains unchanged." : "Playback recovery is not required."
            ToolTip.text: "Playback recovery and source alignment status"
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
        }
        Label {
            objectName: "playbackUnavailable"
            color: root.appWindow.activeMuted
            font.pixelSize: 12
            text: "Playback controls are unavailable in this build; metadata and analysis details remain read-only."
            visible: !root.appWindow.playbackBridge
            Accessible.name: "Playback availability: " + text
            Accessible.role: Accessible.StaticText
            Accessible.description: text + " Treat this as provisional evidence until source-linked analysis is accepted."
            ToolTip.text: "Playback controls unavailable; metadata remains read-only"
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
    }
}
