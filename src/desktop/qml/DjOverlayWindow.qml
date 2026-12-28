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

    title: "Beatglass overlay"
    onClosing: function(close) { djOverlay.window.handleOverlayWindowClosing(close) }
    visible: false
    width: 368
    height: 206
    minimumWidth: 264
    minimumHeight: 172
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
        radius: djOverlay.window.v2Tokens.radiusLg
        color: djOverlay.window.activeSurface
        opacity: djOverlay.window.overlayBridge ? Math.max(0.2, Math.min(1.0, djOverlay.window.overlayBridge.opacity)) : 0.94
        property color pulseColor: (djOverlay.window.selectedTheme === "Light" || djOverlay.window.selectedTheme === "Yellow")
            ? Qt.darker(djOverlay.window.activeAccent, 1.25)
            : Qt.lighter(djOverlay.window.activeAccent, 1.2)
        border.color: pulseOpacity > 0 ? pulseColor : djOverlay.window.activeBorder
        property real pulseOpacity: 0.0
        Accessible.name: "Overlay beat pulse"
        Accessible.role: Accessible.StaticText
        Accessible.description: "Beat-synchronized visual metronome; " + (djOverlay.window.liveBridge.status === "Tracking" && isFinite(Number(djOverlay.window.liveBridge.tempo)) && Number(djOverlay.window.liveBridge.tempo) > 0 ? "tracking at " + djOverlay.window.liveBridge.tempo + " BPM" : "waiting for valid live BPM") + (djOverlay.window.themePreferencesBridge && djOverlay.window.themePreferencesBridge.reduceMotion ? "; reduced motion disables pulsing" : ".")
        border.width: 1.5 + pulseOpacity * 2.5
        Behavior on pulseOpacity { enabled: !djOverlay.window.themePreferencesBridge || !djOverlay.window.themePreferencesBridge.reduceMotion; NumberAnimation { duration: 120; easing.type: Easing.OutQuad } }
        Behavior on border.width { enabled: !djOverlay.window.themePreferencesBridge || !djOverlay.window.themePreferencesBridge.reduceMotion; NumberAnimation { duration: 100 } }

        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.topMargin: 1
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            height: 2
            radius: 1
            color: djOverlay.window.activeAccent
            opacity: 0.75 + overlaySurface.pulseOpacity * 0.25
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
                    beatPulse.stop()
                    pulseFade.stop()
                    overlaySurface.pulseOpacity = 0.0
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
            function onChanged() {
                const bpm = Number(djOverlay.window.liveBridge.tempo)
                const tracking = djOverlay.window.liveBridge.status === "Tracking" && !djOverlay.window.overlayCaptureEvidenceStale && djOverlay.window.captureMonitorBridge && djOverlay.window.captureMonitorBridge.status === "Monitoring" && isFinite(bpm) && bpm > 0
                if (tracking && (!djOverlay.window.themePreferencesBridge || !djOverlay.window.themePreferencesBridge.reduceMotion))
                    beatPulse.restart()
                else {
                    beatPulse.stop()
                    pulseFade.stop()
                    overlaySurface.pulseOpacity = 0.0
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
                    beatPulse.stop()
                    pulseFade.stop()
                    overlaySurface.pulseOpacity = 0.0
                    djOverlay.window.overlayPulseAnnouncement = "Beat pulse paused while capture monitoring is unavailable or reacquiring."
                }
            }
        }
        Connections {
            target: djOverlay
            function onVisibleChanged() {
                if (!djOverlay.visible) {
                    beatPulse.stop()
                    pulseFade.stop()
                    overlaySurface.pulseOpacity = 0.0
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
            anchors.margins: 12
            anchors.topMargin: 11
            spacing: 5
            Accessible.name: "Overlay live evidence; Ctrl+Alt+Shift+B focuses beat pulse status"
            Accessible.role: Accessible.Grouping
            Accessible.description: "Capture-only DJ overlay: current live status, tempo, harmony, beat-pulse period, capture state, and recovery action. Live tempo, key, and chord estimates are provisional evidence, not calibrated certainty. Track and deck metadata are unavailable without an explicitly configured DJ-app integration. The selected output may also include system notifications and other routed audio; selecting one endpoint does not capture every device or bypassed audio path. Combined output may contain overlapping decks, so tempo, key, and chord evidence can be ambiguous. Ctrl+Alt+Shift+B focuses the beat pulse status." + (djOverlay.window.overlayCaptureEvidenceStale ? " Previously displayed evidence is stale until fresh capture arrives." : "")
            ToolTip.text: "Overlay live evidence and capture recovery"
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
                    text: "Beatglass · " + djOverlay.window.liveBridge.status
                    color: djOverlay.window.activeFg
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    Accessible.name: "Beatglass status: " + text
                    Accessible.role: Accessible.StaticText
                    Accessible.description: text
                }
                Button {
                    id: hideOverlay
                    text: "×"
                    objectName: "hideOverlay"
                    implicitWidth: 24
                    implicitHeight: 24
                    Layout.preferredWidth: 24
                    Layout.preferredHeight: 24
                    padding: 0
                    Accessible.name: "Hide overlay"
                    Accessible.role: Accessible.Button
                    Accessible.description: "Hide the overlay window and restore the control window"
                    ToolTip.text: "Hide the overlay and restore the control window"
                    visible: djOverlay.window.overlayBridge && !djOverlay.window.overlayBridge.clickThrough
                    contentItem: Text {
                        text: hideOverlay.text
                        color: hideOverlay.hovered ? djOverlay.window.activeAccentText : djOverlay.window.activeFg
                        font.pixelSize: 15
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        radius: 6
                        color: hideOverlay.hovered ? djOverlay.window.activeAccent : djOverlay.window.activeSurfaceRaised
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
            Label {
                text: "Live evidence stale until fresh capture arrives"
                objectName: "overlayStaleEvidenceBanner"
                visible: djOverlay.window.overlayCaptureEvidenceStale
                color: djOverlay.window.v2Tokens.warning
                font.pixelSize: 11
                font.weight: Font.DemiBold
                elide: Text.ElideRight
                Accessible.name: "Live evidence stale"
                Accessible.role: Accessible.StaticText
                Accessible.description: "Previously displayed tempo, key, and chord values are stale until fresh capture arrives."
                ToolTip.text: "Previously displayed live estimates are stale until fresh capture arrives"
                Layout.fillWidth: true
            }
            Label {
                text: "Capture-only · " + (djOverlay.window.captureMonitorBridge ? djOverlay.window.captureMonitorBridge.status : "unavailable") + " · combined output; track/deck metadata unavailable"
                objectName: "overlayCaptureScope"
                color: djOverlay.window.activeMuted
                font.pixelSize: 11
                elide: Text.ElideRight
                Accessible.name: "Capture-only overlay scope"
                Accessible.role: Accessible.StaticText
                Accessible.description: "This overlay analyzes the selected output mix; capture lifecycle is " + (djOverlay.window.captureMonitorBridge ? djOverlay.window.captureMonitorBridge.status : "unavailable") + ". It does not provide track or deck metadata without an explicitly configured DJ-app integration."
                ToolTip.text: "The overlay analyzes selected output audio; current capture state: " + (djOverlay.window.captureMonitorBridge ? djOverlay.window.captureMonitorBridge.status : "unavailable")
                Layout.fillWidth: true
            }
            Label {
                objectName: "overlayEscapeHint"
                visible: djOverlay.window.overlayBridge && djOverlay.window.overlayBridge.clickThrough
                text: "Press Escape to unlock overlay controls"
                color: djOverlay.window.activeAccent
                font.pixelSize: 11
                Accessible.name: "Overlay recovery hint"
                Accessible.role: Accessible.StaticText
                ToolTip.text: "Press Escape to restore overlay keyboard and pointer controls"
                Accessible.description: text
                Layout.fillWidth: true
            }
            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: djOverlay.window.activeBorder
                opacity: 0.65
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Label {
                    text: "BPM " + djOverlay.window.liveBridge.tempo
                    objectName: "overlayTempo"
                    color: djOverlay.window.activeFg
                    font.pixelSize: 26
                    font.bold: true
                    Accessible.name: "Overlay tempo: " + text
                    Accessible.role: Accessible.StaticText
                    Accessible.description: text + ". " + (djOverlay.window.overlayCaptureEvidenceStale ? "This estimate is stale until fresh capture arrives." : djOverlay.window.overlayDisplayRecoveryPending ? "Overlay recovery is pending." : "Overlay is ready.")
                    ToolTip.text: "Current live tempo estimate; " + (djOverlay.window.overlayCaptureEvidenceStale ? "stale until fresh capture" : djOverlay.window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
                }
                Item { Layout.fillWidth: true }
                Label {
                    text: "Key " + djOverlay.window.liveBridge.key + "  ·  Chord " + djOverlay.window.liveBridge.chord
                    objectName: "overlayHarmony"
                    color: djOverlay.window.activeAccent
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    Layout.alignment: Qt.AlignVCenter
                    Accessible.name: "Overlay harmony: " + text
                    Accessible.role: Accessible.StaticText
                    Accessible.description: text + ". " + (djOverlay.window.overlayCaptureEvidenceStale ? "This estimate is stale until fresh capture arrives." : djOverlay.window.overlayDisplayRecoveryPending ? "Overlay recovery is pending." : "Overlay is ready.")
                    ToolTip.text: "Current live key and chord estimate; " + (djOverlay.window.overlayCaptureEvidenceStale ? "stale until fresh capture" : djOverlay.window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
                }
            }
            Label {
                id: overlayPulseStatus
                text: "Beat pulse " + (beatPulse.running ? "active · " + beatPulse.interval + " ms · " + ((djOverlay.window.selectedTheme === "Light" || djOverlay.window.selectedTheme === "Yellow") ? "darkening" : "lightening") : (djOverlay.window.overlayCaptureEvidenceStale ? "idle · stale" : "idle") + " · " + (djOverlay.window.captureMonitorBridge ? djOverlay.window.captureMonitorBridge.status : "capture unavailable") + (djOverlay.window.themePreferencesBridge && djOverlay.window.themePreferencesBridge.reduceMotion ? " · reduced" : ""))
                objectName: "overlayPulseStatus"
                color: djOverlay.window.activeMuted
                font.pixelSize: 11
                Layout.fillWidth: true
                elide: Text.ElideRight
                activeFocusOnTab: true
                padding: 2
                background: Rectangle { color: "transparent"; border.width: overlayPulseStatus.activeFocus ? 2 : 0; border.color: djOverlay.window.activeAccent; radius: 4 }
                Accessible.name: "Overlay beat pulse status"
                Accessible.role: Accessible.StaticText
                Accessible.focusable: true
                Accessible.description: "Beat-synchronized visual metronome status; " + djOverlay.window.overlayPulseAnnouncement + " " + (beatPulse.running ? "Active for valid live BPM with a " + beatPulse.interval + " millisecond period and " + ((djOverlay.window.selectedTheme === "Light" || djOverlay.window.selectedTheme === "Yellow") ? "darkening" : "lightening") + " contrast" : "Idle until a Monitoring capture bridge, valid live BPM, and full motion are available") + ". Keyboard shortcut Ctrl+Alt+Shift+B focuses this status."
                ToolTip.text: "Beat-synchronized visual pulse status; Ctrl+Alt+Shift+B focuses this status"
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Label {
                    id: overlayCaptureStatus
                    text: djOverlay.window.captureMonitorBridge ? (djOverlay.window.captureMonitorBridge.status === "Error" ? "Capture error — retry monitoring" : "Capture " + djOverlay.window.captureMonitorBridge.status) : "Capture unavailable"
                    color: djOverlay.window.captureMonitorBridge && djOverlay.window.captureMonitorBridge.status === "Error" ? "#fca5a5" : djOverlay.window.activeMuted
                    font.pixelSize: 11
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    objectName: "overlayCaptureStatus"
                    Accessible.name: "Overlay capture status"
                    Accessible.role: Accessible.StaticText
                    Accessible.description: text + ". " + (djOverlay.window.overlayCaptureEvidenceStale ? "Previously displayed evidence is stale until fresh capture arrives." : djOverlay.window.overlayDisplayRecoveryPending ? "Overlay recovery is pending." : "Overlay is ready.")
                    ToolTip.visible: false
                    ToolTip.text: "Current output capture status"
                }
                Item {
                    objectName: "captureStatus"
                    visible: false
                    readonly property string text: overlayCaptureStatus.text
                    Accessible.name: "Capture monitor status"
                    Accessible.role: Accessible.StaticText
                    Accessible.description: "Current output capture monitoring status."
                }
                Button {
                    objectName: "overlayRetryCapture"
                    visible: djOverlay.window.captureMonitorBridge && djOverlay.window.captureMonitorBridge.status === "Error" && djOverlay.window.captureMonitorBridge.start
                    text: "Retry capture"
                    ToolTip.visible: false
                    ToolTip.text: "Retry monitoring the selected output source"
                    Accessible.name: "Retry overlay capture"
                    Accessible.role: Accessible.Button
                    Accessible.description: "Retry monitoring the selected output source; " + (djOverlay.window.overlayCaptureEvidenceStale ? "previous evidence is stale until fresh capture arrives." : djOverlay.window.overlayDisplayRecoveryPending ? "overlay recovery is pending." : "overlay is ready.")
                    onClicked: if (djOverlay.window.captureMonitorBridge) djOverlay.window.captureMonitorBridge.start()
                }
            }
        }
    }
}
