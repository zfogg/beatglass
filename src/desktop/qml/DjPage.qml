import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    required property var appWindow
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

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true
        ColumnLayout {
            width: parent.width - 48
            x: 24
            y: 20
            spacing: 14
            Label {
                text: "DJ"
                color: root.appWindow.activeFg
                font.pixelSize: 26
                font.bold: true
                Accessible.name: "DJ monitoring"
                Accessible.role: Accessible.Heading
                ToolTip.text: "Live output monitoring and visualization"
            }
            RowLayout {
                objectName: "monitoringControls"
                Layout.fillWidth: true
                spacing: 12
                Accessible.name: "Live monitoring controls"
                Accessible.role: Accessible.Grouping
                Accessible.description: "Start, stop, or retry live output monitoring."
                ToolTip.text: "Live monitoring controls; current state is announced when available"
                Button {
                    id: toggleMonitoringButton
                    text: root.appWindow.captureMonitorBridge && root.appWindow.captureMonitorBridge.status === "Monitoring" ? "Stop monitoring" : (root.appWindow.captureMonitorBridge && root.appWindow.captureMonitorBridge.status === "Error" ? "Retry monitoring" : (root.appWindow.captureMonitorBridge && root.appWindow.captureMonitorBridge.status === "Starting" ? "Starting…" : (root.appWindow.captureMonitorBridge && root.appWindow.captureMonitorBridge.status === "Reacquiring" ? "Reacquiring…" : "Start monitoring")))
                    objectName: "toggleMonitoring"
                    activeFocusOnTab: true
                    implicitHeight: 36
                    leftPadding: 18
                    rightPadding: 18
                    enabled: !!root.appWindow.captureMonitorBridge && root.appWindow.captureMonitorBridge.status !== "Starting" && root.appWindow.captureMonitorBridge.status !== "Reacquiring"
                    Accessible.name: text
                    Accessible.role: Accessible.Button
                    Accessible.description: "Start monitoring, or retry after a capture error."
                    ToolTip.text: root.appWindow.captureMonitorBridge && root.appWindow.captureMonitorBridge.status === "Monitoring" ? "Stop live output monitoring" : root.appWindow.captureMonitorBridge && root.appWindow.captureMonitorBridge.status === "Error" ? "Retry live output monitoring" : "Start live output monitoring"
                    contentItem: Text {
                        text: toggleMonitoringButton.text
                        color: root.appWindow.activeAccentText
                        font.pixelSize: 13
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        radius: 7
                        color: toggleMonitoringButton.hovered ? Qt.lighter(root.appWindow.activeAccent, 1.08) : root.appWindow.activeAccent
                        border.width: toggleMonitoringButton.activeFocus ? 2 : 0
                        border.color: root.appWindow.activeFg
                        opacity: toggleMonitoringButton.enabled ? 1.0 : 0.5
                    }
                    onClicked: if (root.appWindow.captureMonitorBridge) { if (root.appWindow.captureMonitorBridge.status === "Monitoring") root.appWindow.captureMonitorBridge.stop(); else root.appWindow.captureMonitorBridge.start() }
                }
            }
            Frame {
                Layout.fillWidth: true
                padding: 14
                background: Rectangle {
                    color: root.appWindow.activeSurface
                    border.color: root.appWindow.activeBorder
                    border.width: 1
                    radius: root.appWindow.v2Tokens.radiusLg
                }
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    objectName: "monitoringStatusGroup"
                    Accessible.name: "Live monitoring status and guidance"
                    Accessible.role: Accessible.Grouping
                    Accessible.description: "Current output monitoring state and the next action needed to produce live estimates. " + (root.appWindow.overlayDisplayRecoveryPending ? "Overlay recovery is pending." : "Overlay is ready.")
                    ToolTip.text: "Live monitoring state and next action; " + (root.appWindow.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
                    Label { objectName: "liveSourceLabel"; text: "Output source"; font.bold: true; Accessible.name: "Live output source"; Accessible.role: Accessible.Heading }
                    RowLayout {
                        Layout.fillWidth: true
                        ComboBox {
                            id: liveSourceSelector
                            objectName: "liveSourceSelector"
                            model: root.appWindow.endpointSelectionBridge ? root.appWindow.endpointSelectionBridge.endpoints : []
                            textRole: "name"
                            enabled: count > 0 && root.appWindow.captureMonitorBridge && root.appWindow.captureMonitorBridge.status !== "Starting" && root.appWindow.captureMonitorBridge.status !== "Reacquiring"
                            Layout.fillWidth: true
                            Accessible.name: "Live output source selector"
                            Accessible.description: count > 0 ? "Select the system output endpoint used for live monitoring." : "No output endpoints are available. Refresh endpoints or check capture permissions."
                            onActivated: {
                                root.appWindow.overlayCaptureEvidenceStale = true
                                const accepted = root.appWindow.endpointSelectionBridge && root.appWindow.endpointSelectionBridge.select(currentValue.id)
                                if (accepted && root.appWindow.captureMonitorBridge) root.appWindow.captureMonitorBridge.start()
                                root.appWindow.announceCaptureRecoveryState(accepted ? "Live output source selected; monitoring is reacquiring fresh evidence." : "Live output source selection failed; the previous source remains active.")
                            }
                        }
                        Button {
                            objectName: "refreshLiveSources"
                            text: "Refresh"
                            enabled: root.appWindow.endpointSelectionBridge !== null
                            activeFocusOnTab: true
                            Accessible.name: "Refresh live output sources"
                            Accessible.description: "Refresh enumerated system output endpoints without changing source audio."
                            ToolTip.text: Accessible.description
                            onClicked: { root.appWindow.endpointSelectionBridge.refresh(); root.appWindow.announceCaptureRecoveryState("Live output sources refreshed; choose an endpoint to start fresh monitoring.") }
                        }
                    }
                    Label {
                        objectName: "captureHealthStatus"
                        Layout.fillWidth: true
                        text: root.appWindow.captureMonitorBridge
                            ? "Capture health: " + root.appWindow.captureMonitorBridge.status + (root.appWindow.endpointSelectionBridge && root.appWindow.endpointSelectionBridge.selectedEndpoint !== "" ? " · endpoint selected" : " · no endpoint selected")
                            : "Capture health: unavailable"
                        Accessible.name: "Capture health status"
                        Accessible.role: Accessible.StaticText
                        Accessible.description: text + (root.appWindow.overlayCaptureEvidenceStale ? ". Live visualization evidence is stale until fresh capture arrives." : ".")
                        ToolTip.text: Accessible.description
                        wrapMode: Text.WordWrap
                    }
                    Label {
                        objectName: "outputRoutingStatus"
                        Layout.fillWidth: true
                        color: root.appWindow.activeMuted
                        font.pixelSize: 12
                        text: "Routing: monitor-only system output capture; Beatglass does not reroute or interrupt playback."
                        Accessible.name: "Output routing status"
                        Accessible.role: Accessible.StaticText
                        Accessible.description: "The selected render endpoint is observed for analysis; playback remains owned by the source application."
                        ToolTip.text: Accessible.description
                        wrapMode: Text.WordWrap
                    }
                }
            }
            VisualizationPanel {
                id: visualizationPanel
                appWindow: root.appWindow
            }
            ColumnLayout {
                objectName: "djEvidenceGroup"
                Layout.fillWidth: true
                Accessible.name: "DJ monitoring evidence"
                Accessible.role: Accessible.Grouping
                Accessible.description: "Current DJ monitoring state, estimates, and evidence-quality guidance."
                ToolTip.text: "DJ monitoring state, estimates, and evidence quality"
                Label {
                    objectName: "djStatus"
                    text: "Status: " + root.appWindow.liveBridge.status
                    Accessible.name: "DJ monitoring status"
                    Accessible.role: Accessible.StaticText
                    Accessible.description: text
                    ToolTip.text: "Current DJ monitoring status"
                }
                Label {
                    objectName: "djEstimates"
                    text: "BPM: " + root.appWindow.liveBridge.tempo + "    Key: " + root.appWindow.liveBridge.key + "    Chord: " + root.appWindow.liveBridge.chord
                    Accessible.name: "DJ estimates"
                    Accessible.role: Accessible.StaticText
                    Accessible.description: text
                    ToolTip.text: "Current BPM, key, and chord estimates"
                }
                Label {
                    objectName: "djEvidenceStatus"
                    text: {
                        const state = root.appWindow.liveBridge.status
                        if (state === "Tracking") return "Live evidence is provisional and source-attributed to the selected output mix. Overlapping decks or notifications may make key/chord labels ambiguous."
                        if (state === "Reacquiring") return "Reacquiring the selected output source; previous BPM, key, and chord evidence has been cleared."
                        if (state === "Silent") return "No active output evidence; BPM, key, and chord labels are unavailable until audio resumes."
                        if (state === "Error") return "Output capture error; live evidence is unavailable. Check the selected endpoint and retry monitoring."
                        return "Live evidence is unavailable until output monitoring starts."
                    }
                    Accessible.name: "DJ evidence status"
                    Accessible.role: Accessible.StaticText
                    Accessible.description: text
                    ToolTip.text: "Live evidence quality and recovery status"
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                Label {
                    objectName: "monitoringGuidance"
                    text: root.appWindow.liveBridge.status === "Tracking"
                        ? "Monitoring is active; estimates update from the selected output mix."
                        : "Start monitoring the selected output to receive live BPM, key, and chord estimates."
                    Accessible.name: "Monitoring guidance"
                    Accessible.role: Accessible.StaticText
                    Accessible.description: text
                    ToolTip.text: "Monitoring guidance and next action"
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
            RowLayout {
                objectName: "overlayActions"
                visible: root.appWindow.overlayBridge !== null
                Accessible.name: "Overlay actions: " + (root.appWindow.overlayBridge && root.appWindow.overlayBridge.available
                    ? (root.appWindow.overlayHiddenByUser ? "available; hidden by user" : "available") + (root.appWindow.overlayDisplayRecoveryPending ? "; recovery pending" : "") + "; settings retained; revision " + root.appWindow.overlaySettingsRevision + "; Ctrl+Alt+Shift+B focuses beat pulse status"
                    : "unavailable; control-window fallback active; settings retained; Ctrl+Alt+Shift+B focuses beat pulse status")
                Accessible.role: Accessible.Grouping
                Accessible.description: root.appWindow.overlayLaunchFallbackActive
                    ? "Show, unlock, or hide the DJ overlay window; native overlay launch fallback is active, the control window remains available, and overlay settings are retained. Ctrl+Alt+Shift+B focuses beat pulse status."
                    : root.appWindow.overlayDisplayRecoveryPending
                    ? "Show, unlock, or hide the DJ overlay window; recovery is pending, the control-window fallback remains available, and persisted settings are retained. Ctrl+Alt+Shift+B focuses beat pulse status."
                    : "Show, unlock, or hide the DJ overlay window. Ctrl+Alt+Shift+B focuses beat pulse status."
                ToolTip.text: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available
                    ? (root.appWindow.overlayHiddenByUser ? "Overlay actions are available; hidden by user" : (root.appWindow.overlayDisplayRecoveryPending ? "Overlay actions are available; recovery is pending" : "Overlay window actions are available")) + "; Ctrl+Alt+Shift+B focuses beat pulse status"
                    : "Overlay window actions are unavailable; control-window fallback is active; overlay settings are retained; Ctrl+Alt+Shift+B focuses beat pulse status"
                Button {
                    id: showOverlayButton
                    objectName: "showOverlayAction"
                    text: "Show overlay"
                    activeFocusOnTab: true
                    enabled: root.appWindow.overlayBridge !== null && !root.appWindow.overlayDisplaySelectionRequired
                    Accessible.name: text
                    Accessible.role: Accessible.Button
                    Accessible.description: "Show the DJ overlay window"
                    ToolTip.text: "Show the DJ overlay and hide the control window"
                    onClicked: root.appWindow.showOverlayAndHideControls()
                }
                Button {
                    id: restoreOverlayButton
                    objectName: "restoreOverlayAction"
                    text: "Restore overlay"
                    activeFocusOnTab: true
                    enabled: root.appWindow.overlayBridge !== null && root.appWindow.overlayHiddenByUser && !root.appWindow.overlayDisplaySelectionRequired
                    Accessible.name: text
                    Accessible.role: Accessible.Button
                    Accessible.description: "Restore the user-hidden DJ overlay while retaining persisted display settings."
                    ToolTip.text: Accessible.description
                    onClicked: root.appWindow.handleOverlayRestoreAction()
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
                    function clicked() { return root.appWindow.showOverlayAndHideControls() }
                }
                QtObject {
                    id: restoreOverlay
                    objectName: "restoreOverlay"
                    property bool focusRequested: false
                    readonly property bool activeFocus: focusRequested || restoreOverlayButton.activeFocus
                    readonly property bool enabled: restoreOverlayButton.enabled
                    readonly property string text: restoreOverlayButton.text
                    function forceActiveFocus() { restoreOverlayButton.forceActiveFocus(); focusRequested = true }
                    function clicked() { return root.appWindow.handleOverlayRestoreAction() }
                }
            }
            Button {
                objectName: "overlayCalibrationButton"
                visible: root.appWindow.overlayBridge !== null
                enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available && root.appWindow.overlayBridge.screenNames.length > 0
                text: "Calibrate overlay…"
                activeFocusOnTab: true
                Accessible.name: "Open overlay calibration"
                Accessible.description: "Preview display, size, opacity, position, and click-through changes before saving. Shortcut Ctrl+Alt+Shift+Enter."
                ToolTip.text: Accessible.description
                onClicked: root.appWindow.openOverlayCalibration()
            }
            Dialog {
                id: overlayCalibrationDialog
                objectName: "overlayCalibrationDialog"
                title: "Overlay calibration"
                modal: true
                standardButtons: Dialog.NoButton
                width: Math.min(root.appWindow.width - 48, 560)
                contentItem: ColumnLayout {
                    spacing: 10
                    Label { text: "Preview changes, then Save or Cancel. Invalid native settings are rolled back automatically."; wrapMode: Text.WordWrap; Layout.fillWidth: true }
                    Label { text: "Display"; font.bold: true }
                    ComboBox {
                        id: overlayCalibrationDisplay
                        objectName: "overlayCalibrationDisplay"
                        model: root.appWindow.overlayBridge ? root.appWindow.overlayBridge.screenNames : []
                        currentIndex: root.appWindow.overlayBridge && root.appWindow.overlayBridge.screenIndex >= 0 ? root.appWindow.overlayBridge.screenIndex : 0
                        onActivated: if (root.appWindow.overlayBridge && !root.appWindow.overlayBridge.moveToScreen(currentIndex)) root.appWindow.rollbackOverlayCalibration()
                        Layout.fillWidth: true
                    }
                    Label { text: "Size"; font.bold: true }
                    ComboBox {
                        id: overlayCalibrationSize
                        objectName: "overlayCalibrationSize"
                        model: ["Compact", "Medium", "Large"]
                        currentIndex: root.appWindow.overlayPreferredSizeIndex
                        onActivated: {
                            const sizes = [[280, 180], [368, 206], [440, 232]]
                            if (!root.appWindow.overlayBridge || !root.appWindow.overlayBridge.resizeOverlay(sizes[currentIndex][0], sizes[currentIndex][1])) root.appWindow.rollbackOverlayCalibration()
                            else root.appWindow.overlayPreferredSizeIndex = currentIndex
                        }
                        Layout.fillWidth: true
                    }
                    RowLayout {
                        Label { text: "Opacity"; font.bold: true }
                        Slider {
                            id: overlayCalibrationOpacity
                            objectName: "overlayCalibrationOpacity"
                            from: 0.2
                            to: 1.0
                            stepSize: 0.05
                            value: root.appWindow.overlayBridge ? root.appWindow.overlayBridge.opacity : 0.9
                            onMoved: if (root.appWindow.overlayBridge && !root.appWindow.overlayBridge.setOpacity(value)) root.appWindow.rollbackOverlayCalibration()
                            Layout.fillWidth: true
                        }
                        Label { text: Math.round(overlayCalibrationOpacity.value * 100) + "%" }
                    }
                    CheckBox {
                        id: overlayCalibrationClickThrough
                        objectName: "overlayCalibrationClickThrough"
                        text: "Click through"
                        checked: root.appWindow.overlayBridge ? root.appWindow.overlayBridge.clickThrough : false
                        onClicked: if (root.appWindow.overlayBridge && !root.appWindow.overlayBridge.setClickThrough(checked)) { checked = !checked; root.appWindow.rollbackOverlayCalibration() }
                    }
                    Label { text: "Position: use the native overlay drag handle while preview is active; the selected display and clamped position are retained."; wrapMode: Text.WordWrap; Layout.fillWidth: true }
                    RowLayout {
                        Layout.alignment: Qt.AlignRight
                        Button { objectName: "overlayCalibrationPreview"; text: "Preview"; onClicked: { root.appWindow.overlayCalibrationPreviewActive = true; if (root.appWindow.overlayBridge) root.appWindow.overlayBridge.showOverlay() } }
                        Button { objectName: "overlayCalibrationCancel"; text: "Cancel"; onClicked: { root.appWindow.rollbackOverlayCalibration(); overlayCalibrationDialog.close() } }
                        Button { objectName: "overlayCalibrationSave"; text: "Save"; highlighted: true; onClicked: { if (root.appWindow.saveOverlayCalibration()) overlayCalibrationDialog.close() } }
                    }
                }
                onClosed: if (root.appWindow.overlayCalibrationOpen) root.appWindow.rollbackOverlayCalibration()
            }
            Label {
                objectName: "overlayShortcutHelp"
                text: "Keyboard: Esc unlocks · Ctrl+Alt+U focuses unlock · Ctrl+Alt+I toggles click-through · Ctrl+Alt+H hides/restores · Ctrl+Alt+J focuses hide · Ctrl+Alt+W focuses show · Ctrl+Alt+Shift+W focuses restore · Ctrl+Alt+D focuses display · Ctrl+Alt+Y retries overlay · Ctrl+Alt+Shift+Y focuses retry · Ctrl+Alt+O cycles size · Ctrl+Alt+Z focuses size · Ctrl+Alt+Shift+O resets opacity · Ctrl+Alt+L focuses opacity · Ctrl+Alt+Shift+R reapplies saved settings · Ctrl+Alt+Shift+P focuses reapply · Ctrl+Alt+Shift+S reviews retained settings · Ctrl+Alt+Shift+M reviews overlay summary · Ctrl+Alt+Shift+B focuses beat pulse status"
                Accessible.name: "Overlay keyboard shortcuts"
                Accessible.role: Accessible.StaticText
                Accessible.description: "Keyboard shortcuts for unlocking, hiding, restoring, reapplying retained settings, reviewing the overlay summary, and focusing beat pulse status." + (root.appWindow.overlayCaptureEvidenceStale ? " Live evidence is stale until fresh capture arrives." : "")
                ToolTip.text: text
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            ColumnLayout {
                visible: root.appWindow.overlayBridge !== null
                objectName: "overlayRoutingControls"
                Layout.fillWidth: true
                spacing: 8
                Accessible.name: root.appWindow.overlayBridge
                    ? "Overlay interaction and opacity controls: " + (root.appWindow.overlayBridge.clickThrough ? "click-through" : "interactive") + ", " + Math.round(root.appWindow.overlayBridge.opacity * 100) + "% opacity, settings revision " + root.appWindow.overlaySettingsRevision + (root.appWindow.overlayCaptureEvidenceStale ? ", live evidence stale until fresh capture" : root.appWindow.overlayDisplayRecoveryPending ? ", recovery pending" : "")
                    : "Overlay interaction and opacity controls: unavailable; control-window fallback active"
                Accessible.role: Accessible.Grouping
                Accessible.description: "Configure pointer click-through and overlay opacity." + (root.appWindow.overlayCaptureEvidenceStale ? " Live evidence is stale until fresh capture arrives." : root.appWindow.overlayDisplayRecoveryPending ? " Recovery is pending." : "")
                ToolTip.text: "Overlay interaction mode and opacity; current value is announced when available"
                CheckBox {
                    id: clickThroughToggle
                    text: "Click through"
                    objectName: "unlockOverlay"
                    activeFocusOnTab: true
                    Accessible.name: checked ? "Disable click-through" : "Enable click-through"
                    Accessible.role: Accessible.CheckBox
                    Accessible.description: "Allow pointer input to pass through the overlay window; currently " + (checked ? "enabled" : "disabled") + (root.appWindow.overlayCaptureEvidenceStale ? ". Live evidence is stale until fresh capture arrives." : "")
                    ToolTip.text: "Toggle pointer click-through for the overlay" + (root.appWindow.overlayCaptureEvidenceStale ? "; live evidence is stale until fresh capture" : "")
                    enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available && root.appWindow.overlayBridge.screenNames.length > 0
                    onClicked: root.appWindow.handleOverlayClickThroughButtonAction(checked)
                    Connections {
                        target: root.appWindow.overlayBridge
                        function onClickThroughChanged() { clickThroughToggle.checked = root.appWindow.overlayBridge.clickThrough }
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
                        root.appWindow.handleOverlayClickThroughButtonAction(checked)
                    }
                }
                Slider {
                    id: overlayOpacityControl
                    objectName: "overlayOpacityControl"
                    from: 0.2
                    to: 1.0
                    stepSize: 0.05
                    value: root.appWindow.overlayBridge ? root.appWindow.overlayBridge.opacity : 0.9
                    enabled: root.appWindow.overlayBridge !== null && root.appWindow.overlayBridge.available
                    activeFocusOnTab: true
                    Accessible.name: "Overlay opacity"
                    Accessible.role: Accessible.Slider
                    Accessible.description: "Adjust overlay opacity from 20 to 100 percent."
                    ToolTip.text: "Overlay opacity: " + Math.round(value * 100) + "%"
                    onMoved: {
                        if (root.appWindow.overlayBridge) root.appWindow.overlayBridge.setOpacity(value)
                        root.appWindow.handleOverlayOpacityChanged()
                    }
                }
                QtObject {
                    id: overlayOpacityCompatibility
                    objectName: "overlayOpacity"
                    property bool activeFocus: overlayOpacityControl.activeFocus
                    readonly property real value: overlayOpacityControl.value
                    function forceActiveFocus() { overlayOpacityControl.forceActiveFocus(); activeFocus = true }
                }
                Label {
                    objectName: "overlayKeyboardRecoveryStatus"
                    visible: root.appWindow.overlayBridge !== null
                    text: visible
                        ? (root.appWindow.overlayBridge.clickThrough ? "Keyboard recovery: press Escape to unlock overlay (Ctrl+Alt+U focuses Unlock)" : "Keyboard recovery: overlay controls are interactive")
                        : "Keyboard recovery unavailable"
                    Accessible.name: "Overlay keyboard recovery status"
                    Accessible.role: Accessible.StaticText
                    Accessible.description: visible && root.appWindow.overlayBridge.clickThrough
                        ? text + ". Ctrl+Alt+U also focuses Unlock overlay from the control window. Ctrl+Alt+Shift+B focuses beat pulse status."
                        : visible ? text + ". Click-through can be enabled or disabled from the overlay controls." : text
                    ToolTip.text: visible ? Accessible.description : "Overlay keyboard recovery"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Label {
                    objectName: "overlayEndpointStatus"
                    visible: root.appWindow.overlayBridge !== null
                    text: visible && root.appWindow.endpointSelectionBridge && root.appWindow.endpointSelectionBridge.selectedEndpoint !== ""
                        ? "Overlay endpoint: " + root.appWindow.endpointSelectionBridge.selectedEndpoint
                        : "Overlay endpoint: none selected"
                    Accessible.name: "Overlay capture endpoint status, " + (root.appWindow.overlayDisplayRecoveryPending ? "recovery pending" : "ready")
                    Accessible.role: Accessible.StaticText
                    Accessible.description: visible && root.appWindow.endpointSelectionBridge && root.appWindow.endpointSelectionBridge.selectedEndpoint !== ""
                        ? text + ". The overlay monitors the selected system output endpoint; it does not identify individual decks." + (root.appWindow.overlayDisplayRecoveryPending ? " The selected endpoint remains retained while recovery is pending." : "") + (root.appWindow.captureMonitorBridge && (root.appWindow.captureMonitorBridge.status === "Error" || root.appWindow.captureMonitorBridge.status === "Reacquiring") ? " Live overlay evidence is stale until fresh capture arrives." : "")
                        : text + ". Choose an output endpoint before starting monitoring." + (root.appWindow.overlayDisplayRecoveryPending ? " The last endpoint selection remains retained while recovery is pending." : "")
                    ToolTip.text: visible ? Accessible.description : "Overlay capture endpoint"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Button {
                    objectName: "overlayEndpointRefreshAction"
                    visible: root.appWindow.overlayBridge !== null
                    text: "Refresh overlay endpoint"
                    enabled: visible && root.appWindow.endpointSelectionBridge !== null
                    Accessible.name: text
                    Accessible.role: Accessible.Button
                    Accessible.description: enabled ? "Refresh available output endpoints before starting or retrying overlay monitoring. " + (root.appWindow.overlayDisplayRecoveryPending ? "Overlay recovery is pending." : "Overlay is ready.") + (root.appWindow.captureMonitorBridge && (root.appWindow.captureMonitorBridge.status === "Error" || root.appWindow.captureMonitorBridge.status === "Reacquiring") ? " Live overlay evidence is stale until fresh capture arrives." : "") : "Output endpoint refresh is unavailable."
                    ToolTip.text: Accessible.description + " Current settings revision: " + root.appWindow.overlaySettingsRevision + "."
                    onClicked: {
                        root.appWindow.endpointSelectionBridge.refresh()
                        root.appWindow.announceCaptureRecoveryState("Overlay endpoint refresh requested; choose an output endpoint before retrying monitoring.")
                        root.appWindow.settingsPage.endpointSelector.forceActiveFocus()
                    }
                }
                Label {
                    id: overlayLiveMonitoringState
                    objectName: "overlayLiveMonitoringState"
                    activeFocusOnTab: true
                    visible: root.appWindow.overlayBridge !== null
                    text: visible ? ("Overlay monitoring: " + root.appWindow.liveBridge.status
                        + (root.appWindow.liveBridge.status === "Tracking" ? " · live estimates updating" : " · waiting for accepted output")) : "Overlay monitoring unavailable"
                    Accessible.name: "Overlay live monitoring state, " + (root.appWindow.overlayCaptureEvidenceStale ? "evidence stale until fresh capture" : root.appWindow.overlayDisplayRecoveryPending ? "recovery pending" : "ready")
                    Accessible.role: Accessible.StaticText
                    Accessible.description: visible && root.appWindow.liveBridge.status === "Tracking"
                        ? text + ". Estimates are attributed to the monitored combined output." + (root.appWindow.overlayCaptureEvidenceStale ? " Previously displayed evidence is stale until fresh capture arrives." : "") + (root.appWindow.overlayDisplayRecoveryPending ? " The selected endpoint remains retained while recovery is pending." : "")
                        : visible ? text + ". The overlay remains available while capture recovers; the selected endpoint remains retained." + (root.appWindow.overlayCaptureEvidenceStale ? " Live overlay evidence is stale until fresh capture arrives." : "") : text
                    ToolTip.text: visible ? Accessible.description : "Overlay monitoring state"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Label {
                    objectName: "overlayCaptureRecoveryStatus"
                    visible: root.appWindow.overlayBridge !== null && root.appWindow.captureMonitorBridge !== null
                        && (root.appWindow.captureMonitorBridge.status === "Error" || root.appWindow.captureMonitorBridge.status === "Reacquiring")
                    text: root.appWindow.captureMonitorBridge && root.appWindow.captureMonitorBridge.status === "Reacquiring"
                        ? "Monitoring paused · reacquiring selected output"
                        : "Monitoring paused · selected output unavailable"
                    Accessible.name: "Overlay capture recovery status"
                    Accessible.role: Accessible.StaticText
                    Accessible.description: text + ". No new estimates are published while the output is unavailable; retry capture after reconnecting or choosing another output."
                    ToolTip.text: Accessible.description
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Button {
                    objectName: "overlayMonitoringAction"
                    visible: root.appWindow.overlayBridge !== null
                    text: visible && root.appWindow.captureMonitorBridge && root.appWindow.captureMonitorBridge.status === "Monitoring" ? "Stop overlay monitoring" : "Start overlay monitoring"
                    enabled: visible && root.appWindow.captureMonitorBridge !== null
                        && root.appWindow.captureMonitorBridge.status !== "Starting"
                        && root.appWindow.captureMonitorBridge.status !== "Reacquiring"
                    Accessible.name: text
                        + (root.appWindow.overlayCaptureEvidenceStale ? "; evidence stale until fresh capture" : root.appWindow.overlayDisplayRecoveryPending ? "; recovery pending" : "; ready")
                    Accessible.role: Accessible.Button
                    Accessible.description: enabled
                        ? (root.appWindow.captureMonitorBridge.status === "Monitoring" ? "Stop live output monitoring while keeping overlay settings available." : "Start live output monitoring for the overlay's combined-output estimates.") + (root.appWindow.overlayDisplayRecoveryPending ? " Overlay recovery is pending." : " Overlay is ready.") + (root.appWindow.overlayCaptureEvidenceStale ? " Live overlay evidence is stale until fresh capture arrives." : "")
                        : "Monitoring is transitioning; live overlay evidence is stale until the current capture state produces a fresh accepted snapshot."
                    ToolTip.text: Accessible.description + " Current settings revision: " + root.appWindow.overlaySettingsRevision + "."
                    onClicked: {
                        if (!root.appWindow.captureMonitorBridge) return
                        const status = root.appWindow.captureMonitorBridge.status
                        if (status === "Monitoring") {
                            root.appWindow.captureMonitorBridge.stop()
                            root.appWindow.overlayCaptureEvidenceStale = true
                            root.appWindow.announceCaptureRecoveryState("Overlay monitoring stopped; overlay settings remain available.")
                        } else if (status === "Starting" || status === "Reacquiring") {
                            root.appWindow.announceCaptureRecoveryState("Overlay monitoring is already transitioning; no duplicate capture request was sent.")
                        } else {
                            root.appWindow.overlayCaptureEvidenceStale = true
                            root.appWindow.captureMonitorBridge.start()
                            root.appWindow.announceCaptureRecoveryState("Overlay monitoring requested; waiting for accepted output data.")
                        }
                        retryOverlay.forceActiveFocus()
                    }
                }
                Button {
                    id: retryOverlayButton
                    objectName: "overlayCaptureRecoveryAction"
                    visible: root.appWindow.overlayBridge !== null && root.appWindow.captureMonitorBridge !== null
                        && (root.appWindow.captureMonitorBridge.status === "Error" || root.appWindow.captureMonitorBridge.status === "Reacquiring"
                            || root.appWindow.overlayDisplayRecoveryPending || root.appWindow.overlayLaunchFallbackActive)
                    text: "Retry overlay capture"
                    enabled: visible && root.appWindow.captureMonitorBridge.start !== undefined
                    Accessible.name: text
                    Accessible.role: Accessible.Button
                    Accessible.description: enabled
                        ? "Retry the selected output capture for the overlay and wait for a fresh accepted snapshot; " + (root.appWindow.overlayCaptureEvidenceStale ? "current evidence is stale; " : "") + "settings revision " + root.appWindow.overlaySettingsRevision + "."
                        : "Overlay capture retry is unavailable; settings revision " + root.appWindow.overlaySettingsRevision + "."
                    ToolTip.text: Accessible.description
                    onClicked: {
                        root.appWindow.overlayCaptureEvidenceStale = true
                        root.appWindow.captureMonitorBridge.start()
                        root.appWindow.announceCaptureRecoveryState("Overlay capture retry requested; waiting for a fresh accepted snapshot.")
                        retryOverlay.forceActiveFocus()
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
                    function clicked() { return root.appWindow.handleOverlayRetryButtonAction() }
                    function forceActiveFocus() { retryOverlayButton.forceActiveFocus(); focusRequested = true }
                }
                Button {
                    objectName: "chooseOverlayOutput"
                    visible: root.appWindow.overlayBridge !== null && root.appWindow.captureMonitorBridge !== null
                        && (root.appWindow.captureMonitorBridge.status === "Error" || root.appWindow.captureMonitorBridge.status === "Reacquiring")
                    text: "Choose output"
                    enabled: visible && root.appWindow.endpointSelectionBridge !== null
                    Accessible.name: "Choose overlay output"
                    Accessible.role: Accessible.Button
                    Accessible.description: enabled
                        ? "Choose another system output for overlay monitoring before retrying capture; current estimates remain unavailable until fresh output is accepted."
                        : "Output selection is unavailable while overlay capture recovers."
                    ToolTip.text: Accessible.description
                    onClicked: {
                        root.appWindow.endpointSelectionBridge.refresh()
                        root.appWindow.announceCaptureRecoveryState("Choose an output endpoint before retrying overlay capture.")
                        root.appWindow.settingsPage.endpointSelector.forceActiveFocus()
                    }
                }
                Label {
                    objectName: "overlayEstimateAttribution"
                    visible: root.appWindow.overlayBridge !== null
                    text: visible ? "Estimate source: selected system output · combined mix" : "Estimate source unavailable"
                    Accessible.name: "Overlay estimate attribution, " + (root.appWindow.overlayCaptureEvidenceStale ? "evidence stale until fresh capture" : root.appWindow.overlayDisplayRecoveryPending ? "recovery pending" : "ready")
                    Accessible.role: Accessible.StaticText
                    Accessible.description: visible
                        ? text + ". Track and deck metadata are unavailable unless a separately supported source provides them." + (root.appWindow.overlayCaptureEvidenceStale ? " Previously displayed estimates are stale until fresh capture arrives." : root.appWindow.overlayDisplayRecoveryPending ? " The selected combined-output source is retained while recovery is pending." : "")
                        : text
                    ToolTip.text: visible ? Accessible.description : "Overlay estimate source"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Label {
                    objectName: "overlayTrackMetadataUnavailable"
                    visible: root.appWindow.overlayBridge !== null
                    text: "Track info unavailable"
                    Accessible.name: "Overlay track information unavailable"
                    Accessible.role: Accessible.StaticText
                    Accessible.description: "The combined system output does not identify individual tracks or decks. Beatglass will not attribute metadata without a separately supported source."
                    ToolTip.text: Accessible.description
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Label {
                    id: overlaySettingsRetentionStatus
                    objectName: "overlaySettingsRetentionStatus"
                    activeFocusOnTab: true
                    visible: root.appWindow.overlayBridge !== null
                    text: visible
                        ? (root.appWindow.overlayDisplayRecoveryPending
                            ? "Overlay settings retained while recovery is pending"
                            : "Overlay settings retained: display, geometry, opacity, and interaction mode")
                        : "Overlay settings retention unavailable"
                    Accessible.name: "Overlay settings retention, " + (root.appWindow.overlayCaptureEvidenceStale ? "evidence stale until fresh capture" : root.appWindow.overlayDisplayRecoveryPending ? "recovery pending" : "ready") + ", revision " + root.appWindow.overlaySettingsRevision
                    Accessible.role: Accessible.StaticText
                    Accessible.description: visible
                        ? text + ". Persisted settings remain available to restore the native overlay or use the control-window fallback."
                        : text
                    ToolTip.text: visible ? Accessible.description : "Overlay settings retention"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Button {
                    id: overlaySettingsRetentionReviewAction
                    objectName: "overlaySettingsRetentionReviewAction"
                    visible: root.appWindow.overlayBridge !== null
                    text: root.appWindow.overlayDisplayRecoveryPending ? "Review recovery settings" : "Review retained settings"
                    activeFocusOnTab: true
                    enabled: visible
                    Accessible.name: text
                    Accessible.role: Accessible.Button
                    Accessible.description: root.appWindow.overlayDisplayRecoveryPending
                        ? "Focus the overlay settings-retention status to review persisted settings while recovery is pending; current settings revision " + root.appWindow.overlaySettingsRevision + (root.appWindow.overlayCaptureEvidenceStale ? ". Previously displayed evidence is stale until fresh capture arrives." : ".")
                        : "Focus the overlay settings-retention status to review persisted display, geometry, opacity, and interaction settings; current settings revision " + root.appWindow.overlaySettingsRevision + "."
                    ToolTip.text: Accessible.description + " Current settings revision: " + root.appWindow.overlaySettingsRevision + "."
                    onClicked: {
                        overlaySettingsRetentionStatus.forceActiveFocus()
                        root.appWindow.announceCaptureRecoveryState(root.appWindow.overlayDisplayRecoveryPending
                            ? "Reviewing retained overlay settings while recovery is pending; settings revision " + root.appWindow.overlaySettingsRevision + "."
                            : "Reviewing retained overlay settings; native overlay recovery is available at settings revision " + root.appWindow.overlaySettingsRevision + ".")
                    }
                }
                Label {
                    objectName: "overlayDataReadiness"
                    visible: root.appWindow.overlayBridge !== null
                    text: visible
                        ? (visualizationPanel.visualizationCanvas.modeHasData ? "Overlay estimates: accepted snapshot ready" : "Overlay estimates: waiting for accepted snapshot")
                        : "Overlay estimates unavailable"
                    Accessible.name: "Overlay estimate readiness, " + (root.appWindow.overlayCaptureEvidenceStale ? "evidence stale until fresh capture" : root.appWindow.overlayDisplayRecoveryPending ? "recovery pending" : "ready")
                    Accessible.role: Accessible.StaticText
                    Accessible.description: visible && visualizationPanel.visualizationCanvas.modeHasData
                        ? text + ". The overlay is showing data from the current accepted visualization snapshot." + (root.appWindow.overlayCaptureEvidenceStale ? " The accepted snapshot is stale until fresh capture arrives." : "") + (root.appWindow.overlayDisplayRecoveryPending ? " The accepted snapshot remains retained while recovery is pending." : "")
                        : visible ? text + ". The overlay will update after monitoring accepts a replacement snapshot." + (root.appWindow.overlayDisplayRecoveryPending ? " The last accepted snapshot remains retained while recovery is pending." : "") : text
                    ToolTip.text: visible ? Accessible.description : "Overlay estimate readiness"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Connections {
                    target: root.appWindow.overlayBridge
                    function onOpacityChanged() {
                        if (root.appWindow.overlayBridge && (!root.appWindow.overlayOpacityEditInFlight || Math.abs(Number(root.appWindow.overlayBridge.opacity) - root.appWindow.overlayPendingOpacity) < 0.001))
                            overlayOpacityControl.value = root.appWindow.overlayBridge.opacity
                    }
                }
            }
            ColumnLayout {
                visible: root.appWindow.overlayBridge !== null
                objectName: "overlayDisplayControls"
                Layout.fillWidth: true
                spacing: 8
                Accessible.name: "Overlay display and size controls"
                Accessible.role: Accessible.Grouping
                Accessible.description: "Choose the overlay destination display and window size." + (root.appWindow.overlayHiddenByUser ? " The overlay is hidden by user request." : "") + (root.appWindow.overlayCaptureEvidenceStale ? " Live overlay evidence is stale until fresh capture arrives." : root.appWindow.overlayDisplayRecoveryPending ? " Recovery is pending and live overlay evidence is stale until a display is confirmed." : "")
                ToolTip.text: "Overlay destination display and window size; current display is announced when available" + (root.appWindow.overlayCaptureEvidenceStale ? "; live evidence is stale until fresh capture" : "")
                Label { text: "Display"; Accessible.name: "Overlay display control"; Accessible.role: Accessible.Heading; ToolTip.text: "Choose the overlay destination display" }
                ComboBox {
                    id: overlayDisplayControl
                    objectName: "overlayDisplayControl"
                    activeFocusOnTab: true
                    enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available && count > 0
                    model: root.appWindow.overlayBridge ? root.appWindow.overlayBridge.screenNames : []
                    currentIndex: root.appWindow.overlayBridge && root.appWindow.overlayBridge.screenIndex >= 0 ? root.appWindow.overlayBridge.screenIndex : 0
                    onActivated: {
                        const requestedIndex = currentIndex
                        if (root.appWindow.persistOverlayDisplaySelection(requestedIndex, currentText))
                            root.appWindow.focusOverlayDisplaySelectionRecovery("Overlay display selected: " + currentText + ". Display selection is ready for recovery.")
                        else {
                            currentIndex = root.appWindow.overlayBridge && root.appWindow.overlayBridge.screenIndex >= 0 ? root.appWindow.overlayBridge.screenIndex : 0
                            root.appWindow.focusOverlayDisplaySelectionRecovery("Overlay display selection could not be applied; persisted display remains active.")
                        }
                    }
                    Layout.fillWidth: true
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
                Button {
                    objectName: "forgetUnavailableOverlayDisplay"
                    visible: root.appWindow.overlayDisplaySelectionRequired && root.appWindow.overlayPreferredDisplayName !== ""
                    text: "Forget saved display"
                    activeFocusOnTab: true
                    Accessible.name: "Forget saved overlay display"
                    Accessible.role: Accessible.Button
                    Accessible.description: "Clear the unavailable saved display so another display can be selected" + (root.appWindow.overlayCaptureEvidenceStale ? ". Live overlay evidence is stale until fresh capture arrives." : "")
                    ToolTip.text: "Clear the unavailable saved display and choose a replacement" + (root.appWindow.overlayCaptureEvidenceStale ? "; live evidence is stale until fresh capture" : "")
                    onClicked: {
                        root.appWindow.forgetUnavailableOverlayDisplay()
                        root.appWindow.announceCaptureRecoveryState("Saved overlay display cleared; choose a replacement display.")
                        overlayDisplay.forceActiveFocus()
                    }
                }
                Label {
                    objectName: "overlayVisibilityStatus"
                    visible: root.appWindow.overlayBridge !== null
                    text: visible ? (root.appWindow.overlayHiddenByUser ? "Overlay visibility: hidden by user" : "Overlay visibility: available") : "Overlay visibility unavailable"
                    Accessible.name: "Overlay visibility status"
                    Accessible.role: Accessible.StaticText
                    Accessible.description: visible && root.appWindow.overlayHiddenByUser
                        ? text + ". Use Restore overlay to return the persisted overlay without losing monitoring or invalidating live evidence."
                        : visible ? text + ". Hide overlay preserves monitoring and live evidence, then restores the control window." + (root.appWindow.overlayCaptureEvidenceStale ? " Live evidence is stale until fresh capture arrives." : "") : text
                    ToolTip.text: visible ? Accessible.description : "Overlay visibility status"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Label {
                    objectName: "overlayRecoveryActionStatus"
                    visible: root.appWindow.overlayBridge !== null
                    text: visible
                        ? (root.appWindow.overlayDisplayRecoveryPending ? "Overlay recovery: waiting for a compatible display · live evidence stale" : (root.appWindow.overlayHiddenByUser ? "Overlay recovery: restore is available" : "Overlay recovery: ready"))
                        : "Overlay recovery unavailable"
                    Accessible.name: "Overlay recovery action status" + (root.appWindow.overlayCaptureEvidenceStale ? ", evidence stale until fresh capture" : "")
                    Accessible.role: Accessible.StaticText
                    Accessible.description: visible && root.appWindow.overlayDisplayRecoveryPending
                        ? text + ". Keep the control window available; live overlay evidence is stale until you choose or reconnect a display before restoring."
                        : visible && root.appWindow.overlayHiddenByUser ? text + ". Restore overlay uses the persisted display, size, and opacity." : text
                    ToolTip.text: visible ? Accessible.description : "Overlay recovery status"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Label {
                    objectName: "overlayDisplayEmptyState"
                    visible: root.appWindow.overlayBridge && root.appWindow.overlayBridge.screenNames.length === 0
                    text: "No displays are available for the overlay."
                    Accessible.name: "Overlay display empty state"
                    Accessible.role: Accessible.StaticText
                    Accessible.description: text + " Live overlay evidence is stale while no display is available; monitoring continues in the control window. Connect a display before choosing an overlay destination."
                    ToolTip.text: "Connect a display before choosing an overlay destination"
                }
                Label {
                    objectName: "overlayMissingDisplayRecovery"
                    visible: root.appWindow.overlayDisplaySelectionRequired && root.appWindow.overlayPreferredDisplayName !== ""
                    text: "Saved display unavailable: " + root.appWindow.overlayPreferredDisplayName + ". Connect it or choose another display."
                    Accessible.name: "Overlay saved display recovery, live evidence stale until fresh capture: " + text
                    Accessible.role: Accessible.StaticText
                    Accessible.description: "The native overlay bridge saved a display that is not currently enumerated. Live overlay evidence is stale while the saved display is missing; monitoring continues in the control window."
                    ToolTip.text: "Reconnect the saved display or choose another available display"
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                Label { text: "Size"; Accessible.name: "Overlay size control"; Accessible.role: Accessible.Heading; ToolTip.text: "Choose the overlay window size" }
                ComboBox {
                    id: overlaySizeControl
                    objectName: "overlaySizeControl"
                    activeFocusOnTab: true
                    model: ["Compact", "Medium", "Large"]
                    currentIndex: root.appWindow.overlayPreferredSizeIndex
                    enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available && root.appWindow.overlayBridge.screenNames.length > 0
                    onActivated: if (root.appWindow.overlayBridge) {
                        const sizes = [[280, 180], [368, 206], [440, 232]]
                        const requestedIndex = currentIndex
                        const resized = root.appWindow.overlayBridge.resizeOverlay(sizes[requestedIndex][0], sizes[requestedIndex][1])
                        if (resized) {
                            root.appWindow.overlayPreferredSizeIndex = requestedIndex
                            root.appWindow.overlaySettingsRevision += 1
                            root.appWindow.focusOverlaySizeRecovery("DJ overlay size set to " + currentText + ".")
                        } else {
                            root.appWindow.syncOverlaySettingsStateFromBridge()
                            currentIndex = root.appWindow.overlayPreferredSizeIndex
                            root.appWindow.focusOverlaySizeRecovery("DJ overlay size could not be changed; persisted size remains active.")
                        }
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
            Label {
                objectName: "overlayFallbackState"
                visible: root.appWindow.overlayBridge !== null && (root.appWindow.overlayLaunchFallbackActive || !root.appWindow.overlayBridge.available)
                text: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available
                    ? "Control window remains available as the fallback while the overlay restores. Review persisted settings, then use Restore overlay."
                    : "Control window remains available as the tray/taskbar fallback until the overlay display recovers. Use Retry overlay after reconnecting a display."
                Accessible.name: "Overlay fallback state"
                Accessible.role: Accessible.StaticText
                Accessible.description: text
                ToolTip.text: "Tray/taskbar fallback keeps controls available while the overlay is unavailable"
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Button {
                objectName: "overlayFallbackReviewAction"
                visible: root.appWindow.overlayBridge !== null && (root.appWindow.overlayLaunchFallbackActive || root.appWindow.overlayDisplayRecoveryPending)
                text: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available ? "Review recovery" : "Review recovery when display returns"
                activeFocusOnTab: true
                Accessible.name: text
                Accessible.role: Accessible.Button
                Accessible.description: "Focus the persisted overlay settings summary and review the next recovery action."
                ToolTip.text: Accessible.description
                onClicked: {
                    overlaySettingsSummary.forceActiveFocus()
                    root.appWindow.announceCaptureRecoveryState("Overlay recovery workflow focused; review persisted display, size, opacity, and recovery state.")
                }
            }
            Label {
                objectName: "overlayRecoveryStep"
                visible: root.appWindow.overlayBridge !== null && root.appWindow.overlayDisplayRecoveryPending
                text: root.appWindow.overlayBridge && root.appWindow.overlayBridge.available
                    ? "Recovery steps: 1. Review settings  →  2. Restore overlay"
                    : "Recovery steps: 1. Reconnect a display  →  2. Retry overlay"
                Accessible.name: "Overlay recovery steps"
                Accessible.role: Accessible.StaticText
                Accessible.description: text
                ToolTip.text: text
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Label {
                objectName: "overlayGeometryStatus"
                text: root.appWindow.overlayBridge && root.appWindow.overlayBridge.geometry && root.appWindow.overlayBridge.geometry.width > 0
                    ? "Overlay position/size: " + root.appWindow.overlayBridge.geometry.x + "," + root.appWindow.overlayBridge.geometry.y + " · " + root.appWindow.overlayBridge.geometry.width + "×" + root.appWindow.overlayBridge.geometry.height
                    : "Overlay geometry unavailable; control-window fallback remains active."
                Accessible.name: "Overlay geometry status: " + text + (root.appWindow.overlayCaptureEvidenceStale ? " (live evidence stale until fresh capture)" : root.appWindow.overlayDisplayRecoveryPending ? " (recovery pending)" : "")
                Accessible.role: Accessible.StaticText
                Accessible.description: root.appWindow.overlayBridge && root.appWindow.overlayBridge.geometry && root.appWindow.overlayBridge.geometry.width > 0
                    ? "Persisted overlay position and size: " + text + (root.appWindow.overlayDisplayRecoveryPending ? ". Recovery is pending; settings are retained." : "") + (root.appWindow.overlayHiddenByUser ? " The overlay is hidden by user request." : ".")
                    : "Persisted overlay position and size unavailable; control-window fallback remains active and settings are retained."
                ToolTip.text: root.appWindow.overlayDisplayRecoveryPending
                    ? "Current persisted overlay position and size; recovery is pending"
                    : "Current persisted overlay position and size"
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Label {
                objectName: "overlayRestoreState"
                text: root.appWindow.overlayBridge && root.appWindow.overlayBridge.displayName !== ""
                    ? "Persisted restore: " + root.appWindow.overlayBridge.displayName + " · " + ["Compact", "Medium", "Large"][root.appWindow.overlayPreferredSizeIndex] + " · " + (root.appWindow.overlayBridge.geometry ? root.appWindow.overlayBridge.geometry.x + "," + root.appWindow.overlayBridge.geometry.y + " · " + root.appWindow.overlayBridge.geometry.width + "×" + root.appWindow.overlayBridge.geometry.height : "geometry unavailable") + " · " + Math.round(root.appWindow.overlayBridge.opacity * 100) + "% opacity" + (root.appWindow.overlayDisplayRecoveryPending ? " · recovery pending" : "")
                    : "Persisted restore state unavailable; control-window fallback remains active."
                Accessible.name: "Overlay persisted restore state: " + text
                Accessible.role: Accessible.StaticText
                Accessible.description: "Restored overlay display, size, and opacity, including whether recovery is pending, or the fallback state when native restore data is unavailable."
                ToolTip.text: "Persisted display, size, opacity, and recovery state from the native overlay bridge"
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Label {
                id: overlaySettingsSummary
                objectName: "overlaySettingsSummary"
                activeFocusOnTab: true
                text: "Overlay settings: "
                    + (root.appWindow.overlayBridge && root.appWindow.overlayBridge.displayName !== "" ? root.appWindow.overlayBridge.displayName : "display unavailable")
                    + " · " + ["Compact", "Medium", "Large"][root.appWindow.overlayPreferredSizeIndex]
                    + " · " + (root.appWindow.overlayBridge ? Math.round(root.appWindow.overlayBridge.opacity * 100) : 90) + "% opacity"
                    + (root.appWindow.overlayHiddenByUser ? " · hidden by user" : "")
                    + (root.appWindow.overlayLaunchFallbackActive ? " · launch fallback active" : "")
                    + " · settings revision " + root.appWindow.overlaySettingsRevision
                    + (root.appWindow.overlayDisplayRecoveryPending ? " · recovery pending · settings retained" : (root.appWindow.overlayLaunchFallbackActive ? " · settings retained" : ""))
                Accessible.name: "Overlay settings summary, " + (root.appWindow.overlayCaptureEvidenceStale ? "live evidence stale until fresh capture" : root.appWindow.overlayDisplayRecoveryPending ? "recovery pending" : "ready")
                Accessible.role: Accessible.StaticText
                Accessible.description: "Current overlay display, size, opacity, and settings revision. "
                    + (root.appWindow.overlayCaptureEvidenceStale
                        ? "Live overlay evidence is stale until fresh capture arrives; persisted settings remain available."
                        : root.appWindow.overlayDisplayRecoveryPending
                        ? "Recovery is pending; persisted settings are retained while the display is restored."
                        : (root.appWindow.overlayLaunchFallbackActive
                            ? "The overlay is using its launch fallback while persisted settings remain available."
                            : "The overlay is ready with persisted settings applied."))
                ToolTip.text: root.appWindow.overlayCaptureEvidenceStale
                    ? "Overlay live evidence is stale until fresh capture; persisted display settings are retained"
                    : root.appWindow.overlayDisplayRecoveryPending
                    ? "Overlay recovery pending; persisted display settings are retained"
                    : (root.appWindow.overlayLaunchFallbackActive
                        ? "Overlay launch fallback active; persisted display settings are available"
                        : "Current overlay display, size, opacity, and recovery state")
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Button {
                id: overlaySettingsSummaryReviewAction
                objectName: "overlaySettingsSummaryReviewAction"
                visible: root.appWindow.overlayBridge !== null
                text: root.appWindow.overlayLaunchFallbackActive ? "Review recovery" : "Review overlay summary"
                activeFocusOnTab: true
                Accessible.name: text + ", " + (root.appWindow.overlayCaptureEvidenceStale ? "live evidence stale until fresh capture" : root.appWindow.overlayDisplayRecoveryPending ? "recovery pending" : "ready")
                Accessible.role: Accessible.Button
                Accessible.description: "Focus the consolidated overlay settings summary for display, size, opacity, and recovery state; "
                    + (root.appWindow.overlayCaptureEvidenceStale ? "live overlay evidence is stale until fresh capture; " : root.appWindow.overlayDisplayRecoveryPending ? "recovery is pending and live overlay evidence is stale; " : "recovery is ready; ")
                    + "current settings revision " + root.appWindow.overlaySettingsRevision + "."
                ToolTip.text: Accessible.description
                onClicked: {
                    overlaySettingsSummary.forceActiveFocus()
                    root.appWindow.announceCaptureRecoveryState((root.appWindow.overlayLaunchFallbackActive ? "Overlay recovery reviewed" : "Overlay summary reviewed") + "; settings revision " + root.appWindow.overlaySettingsRevision + (root.appWindow.overlayCaptureEvidenceStale ? ". Live evidence is stale until fresh capture arrives." : root.appWindow.overlayDisplayRecoveryPending ? ", recovery pending." : "."))
                }
            }
            Label {
                objectName: "overlayPersistedRecoveryDiagnostic"
                visible: root.appWindow.overlayBridge !== null && !root.appWindow.overlayBridge.available
                    && typeof storageRecovery !== "undefined"
                    && storageRecovery.analysisAdmissionResult !== undefined
                    && storageRecovery.analysisAdmissionResult !== ""
                    && !root.appWindow.overlayPersistedDiagnosticDismissed
                    && (storageRecovery.analysisStatus === "Analysis failed" || storageRecovery.analysisStatus === "Analysis cancelled")
                text: visible ? "Persisted analysis admission result (not current visualization): " + storageRecovery.analysisAdmissionResult : ""
                Accessible.name: "Overlay persisted recovery diagnostic (historical, live evidence stale until fresh capture): " + text
                Accessible.role: Accessible.StaticText
                Accessible.description: "Persisted bridge feedback is historical and must not be treated as the current visualization result. Live evidence is stale until fresh capture arrives."
                ToolTip.text: "Historical persisted analysis admission feedback"
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Label {
                objectName: "overlayRecoveryPausedStatus"
                visible: root.appWindow.overlayRecoveryPausedByUser
                text: "Recovery paused · monitoring continues"
                Accessible.name: "Overlay recovery paused"
                Accessible.role: Accessible.StaticText
                Accessible.description: "Native overlay recovery is paused by user choice; start another retry when ready."
                ToolTip.text: Accessible.description
                Layout.fillWidth: true
            }
            Label {
                objectName: "overlayRecoveryPausedDisplayStatus"
                visible: root.appWindow.overlayRecoveryPausedByUser
                text: root.appWindow.overlayBridge && root.appWindow.overlayBridge.displayName !== ""
                    ? "Paused recovery target: " + root.appWindow.overlayBridge.displayName
                    : "Paused recovery target unavailable; persisted display settings remain retained."
                Accessible.name: "Paused overlay recovery target"
                Accessible.role: Accessible.StaticText
                Accessible.description: "The selected display and retained geometry remain unchanged while overlay recovery is paused."
                ToolTip.text: Accessible.description
                Layout.fillWidth: true
            }
            Label {
                objectName: "overlayResumeRecoveryShortcutHint"
                visible: root.appWindow.overlayRecoveryPausedByUser
                text: "Resume recovery: Ctrl+Alt+Shift+R · focus paused recovery: Escape"
                Accessible.name: "Paused overlay recovery keyboard shortcuts"
                Accessible.role: Accessible.StaticText
                Accessible.description: "Keyboard shortcuts remain available while recovery is paused: Ctrl+Alt+Shift+R resumes recovery and Escape focuses the paused recovery controls."
                ToolTip.text: Accessible.description
                Layout.fillWidth: true
            }
            Label {
                objectName: "overlayPausedRecoveryPageShortcutHint"
                visible: root.appWindow.overlayRecoveryPausedByUser
                text: "Paused recovery page: Ctrl+Alt+Shift+Pause"
                Accessible.name: "Paused recovery page keyboard shortcut"
                Accessible.role: Accessible.StaticText
                Accessible.description: "Ctrl+Alt+Shift+Pause returns to the paused overlay recovery controls."
                ToolTip.text: Accessible.description
                Layout.fillWidth: true
            }
            Button {
                id: resumeOverlayRecoveryButton
                objectName: "resumeOverlayRecoveryAction"
                visible: root.appWindow.overlayRecoveryPausedByUser
                text: "Resume recovery"
                activeFocusOnTab: true
                enabled: root.appWindow.overlayBridge && root.appWindow.overlayBridge.screenNames.length > 0
                Accessible.name: "Resume overlay recovery"
                Accessible.role: Accessible.Button
                Accessible.description: "Resume native overlay recovery with a new bounded attempt while keeping monitoring available; live evidence is stale until fresh capture arrives"
                ToolTip.text: "Resume native overlay recovery; live evidence is stale until fresh capture"
                onClicked: root.appWindow.handleOverlayResumeRecoveryAction()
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
                function clicked() { return root.appWindow.handleOverlayResumeRecoveryAction() }
            }
            Label {
                objectName: "overlayRecoveryAttemptStatus"
                visible: root.appWindow.overlayRecoveryAttemptCount > 0
                text: "Recovery attempts: " + root.appWindow.overlayRecoveryAttemptCount + "/" + root.appWindow.overlayRecoveryAttemptLimit
                Accessible.name: "Overlay recovery attempt progress"
                Accessible.role: Accessible.StaticText
                Accessible.description: "Bounded native overlay recovery attempt progress"
                ToolTip.text: Accessible.description
                Layout.fillWidth: true
            }
            Button {
                id: stopOverlayRecovery
                visible: root.appWindow.overlayRecoveryAttemptCount > 0 && root.appWindow.overlayRecoveryAttemptCount < root.appWindow.overlayRecoveryAttemptLimit
                text: "Stop recovery"
                objectName: "stopOverlayRecovery"
                activeFocusOnTab: true
                enabled: true
                Accessible.name: "Stop overlay recovery"
                Accessible.role: Accessible.Button
                Accessible.description: "Pause native overlay recovery attempts while keeping monitoring available; live overlay evidence remains stale until recovery succeeds"
                ToolTip.text: "Stop retrying and keep monitoring; overlay evidence remains stale"
                onClicked: root.appWindow.handleOverlayStopRecoveryAction()
            }
            Button {
                id: clearOverlaySafeMode
                visible: root.appWindow.overlayRecoveryAttemptCount >= root.appWindow.overlayRecoveryAttemptLimit
                text: "Clear safe mode"
                objectName: "clearOverlaySafeMode"
                activeFocusOnTab: true
                enabled: true
                Accessible.name: "Clear overlay safe mode"
                Accessible.role: Accessible.Button
                Accessible.description: "Clear the native overlay retry limit and make Retry overlay available again"
                ToolTip.text: "Clear safe mode and allow another overlay retry"
                onClicked: root.appWindow.handleOverlayClearSafeModeAction()
            }
            Item { Layout.preferredHeight: 24 }
        }
    }
}
