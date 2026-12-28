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
                color: window.activeFg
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
                    text: window.captureMonitorBridge && window.captureMonitorBridge.status === "Monitoring" ? "Stop monitoring" : (window.captureMonitorBridge && window.captureMonitorBridge.status === "Error" ? "Retry monitoring" : (window.captureMonitorBridge && window.captureMonitorBridge.status === "Starting" ? "Starting…" : (window.captureMonitorBridge && window.captureMonitorBridge.status === "Reacquiring" ? "Reacquiring…" : "Start monitoring")))
                    objectName: "toggleMonitoring"
                    activeFocusOnTab: true
                    implicitHeight: 36
                    leftPadding: 18
                    rightPadding: 18
                    enabled: !!window.captureMonitorBridge && window.captureMonitorBridge.status !== "Starting" && window.captureMonitorBridge.status !== "Reacquiring"
                    Accessible.name: text
                    Accessible.role: Accessible.Button
                    Accessible.description: "Start monitoring, or retry after a capture error."
                    ToolTip.text: window.captureMonitorBridge && window.captureMonitorBridge.status === "Monitoring" ? "Stop live output monitoring" : window.captureMonitorBridge && window.captureMonitorBridge.status === "Error" ? "Retry live output monitoring" : "Start live output monitoring"
                    contentItem: Text {
                        text: toggleMonitoringButton.text
                        color: window.activeAccentText
                        font.pixelSize: 13
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        radius: 7
                        color: toggleMonitoringButton.hovered ? Qt.lighter(window.activeAccent, 1.08) : window.activeAccent
                        border.width: toggleMonitoringButton.activeFocus ? 2 : 0
                        border.color: window.activeFg
                        opacity: toggleMonitoringButton.enabled ? 1.0 : 0.5
                    }
                    onClicked: if (window.captureMonitorBridge) { if (window.captureMonitorBridge.status === "Monitoring") window.captureMonitorBridge.stop(); else window.captureMonitorBridge.start() }
                }
            }
            Frame {
                Layout.fillWidth: true
                padding: 14
                background: Rectangle {
                    color: window.activeSurface
                    border.color: window.activeBorder
                    border.width: 1
                    radius: window.v2Tokens.radiusLg
                }
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    objectName: "monitoringStatusGroup"
                    Accessible.name: "Live monitoring status and guidance"
                    Accessible.role: Accessible.Grouping
                    Accessible.description: "Current output monitoring state and the next action needed to produce live estimates. " + (window.overlayDisplayRecoveryPending ? "Overlay recovery is pending." : "Overlay is ready.")
                    ToolTip.text: "Live monitoring state and next action; " + (window.overlayDisplayRecoveryPending ? "overlay recovery pending" : "overlay ready")
                    Label { objectName: "liveSourceLabel"; text: "Output source"; font.bold: true; Accessible.name: "Live output source"; Accessible.role: Accessible.Heading }
                    RowLayout {
                        Layout.fillWidth: true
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
                            text: "Refresh"
                            enabled: window.endpointSelectionBridge !== null
                            activeFocusOnTab: true
                            Accessible.name: "Refresh live output sources"
                            Accessible.description: "Refresh enumerated system output endpoints without changing source audio."
                            ToolTip.text: Accessible.description
                            onClicked: { window.endpointSelectionBridge.refresh(); window.announceCaptureRecoveryState("Live output sources refreshed; choose an endpoint to start fresh monitoring.") }
                        }
                    }
                    Label {
                        objectName: "captureHealthStatus"
                        Layout.fillWidth: true
                        text: window.captureMonitorBridge
                            ? "Capture health: " + window.captureMonitorBridge.status + (window.endpointSelectionBridge && window.endpointSelectionBridge.selectedEndpoint !== "" ? " · endpoint selected" : " · no endpoint selected")
                            : "Capture health: unavailable"
                        Accessible.name: "Capture health status"
                        Accessible.role: Accessible.StaticText
                        Accessible.description: text + (window.overlayCaptureEvidenceStale ? ". Live visualization evidence is stale until fresh capture arrives." : ".")
                        ToolTip.text: Accessible.description
                        wrapMode: Text.WordWrap
                    }
                    Label {
                        objectName: "outputRoutingStatus"
                        Layout.fillWidth: true
                        color: window.activeMuted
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
                window: root.window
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
                    text: "Status: " + window.liveBridge.status
                    Accessible.name: "DJ monitoring status"
                    Accessible.role: Accessible.StaticText
                    Accessible.description: text
                    ToolTip.text: "Current DJ monitoring status"
                }
                Label {
                    objectName: "djEstimates"
                    text: "BPM: " + window.liveBridge.tempo + "    Key: " + window.liveBridge.key + "    Chord: " + window.liveBridge.chord
                    Accessible.name: "DJ estimates"
                    Accessible.role: Accessible.StaticText
                    Accessible.description: text
                    ToolTip.text: "Current BPM, key, and chord estimates"
                }
                Label {
                    objectName: "djEvidenceStatus"
                    text: {
                        const state = window.liveBridge.status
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
                    text: window.liveBridge.status === "Tracking"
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
                visible: window.overlayBridge !== null
                Accessible.name: "Overlay actions: " + (window.overlayBridge && window.overlayBridge.available
                    ? (window.overlayHiddenByUser ? "available; hidden by user" : "available") + (window.overlayDisplayRecoveryPending ? "; recovery pending" : "") + "; settings retained; revision " + window.overlaySettingsRevision + "; Ctrl+Alt+Shift+B focuses beat pulse status"
                    : "unavailable; control-window fallback active; settings retained; Ctrl+Alt+Shift+B focuses beat pulse status")
                Accessible.role: Accessible.Grouping
                Accessible.description: window.overlayLaunchFallbackActive
                    ? "Show, unlock, or hide the DJ overlay window; native overlay launch fallback is active, the control window remains available, and overlay settings are retained. Ctrl+Alt+Shift+B focuses beat pulse status."
                    : window.overlayDisplayRecoveryPending
                    ? "Show, unlock, or hide the DJ overlay window; recovery is pending, the control-window fallback remains available, and persisted settings are retained. Ctrl+Alt+Shift+B focuses beat pulse status."
                    : "Show, unlock, or hide the DJ overlay window. Ctrl+Alt+Shift+B focuses beat pulse status."
                ToolTip.text: window.overlayBridge && window.overlayBridge.available
                    ? (window.overlayHiddenByUser ? "Overlay actions are available; hidden by user" : (window.overlayDisplayRecoveryPending ? "Overlay actions are available; recovery is pending" : "Overlay window actions are available")) + "; Ctrl+Alt+Shift+B focuses beat pulse status"
                    : "Overlay window actions are unavailable; control-window fallback is active; overlay settings are retained; Ctrl+Alt+Shift+B focuses beat pulse status"
                Button {
                    id: showOverlayButton
                    objectName: "showOverlayAction"
                    text: "Show overlay"
                    activeFocusOnTab: true
                    enabled: window.overlayBridge !== null && !window.overlayDisplaySelectionRequired
                    Accessible.name: text
                    Accessible.role: Accessible.Button
                    Accessible.description: "Show the DJ overlay window"
                    ToolTip.text: "Show the DJ overlay and hide the control window"
                    onClicked: window.showOverlayAndHideControls()
                }
                Button {
                    id: restoreOverlayButton
                    objectName: "restoreOverlayAction"
                    text: "Restore overlay"
                    activeFocusOnTab: true
                    enabled: window.overlayBridge !== null && window.overlayHiddenByUser && !window.overlayDisplaySelectionRequired
                    Accessible.name: text
                    Accessible.role: Accessible.Button
                    Accessible.description: "Restore the user-hidden DJ overlay while retaining persisted display settings."
                    ToolTip.text: Accessible.description
                    onClicked: window.handleOverlayRestoreAction()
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
                    readonly property bool activeFocus: focusRequested || restoreOverlayButton.activeFocus
                    readonly property bool enabled: restoreOverlayButton.enabled
                    readonly property string text: restoreOverlayButton.text
                    function forceActiveFocus() { restoreOverlayButton.forceActiveFocus(); focusRequested = true }
                    function clicked() { return window.handleOverlayRestoreAction() }
                }
            }
            Button {
                objectName: "overlayCalibrationButton"
                visible: window.overlayBridge !== null
                enabled: window.overlayBridge && window.overlayBridge.available && window.overlayBridge.screenNames.length > 0
                text: "Calibrate overlay…"
                activeFocusOnTab: true
                Accessible.name: "Open overlay calibration"
                Accessible.description: "Preview display, size, opacity, position, and click-through changes before saving. Shortcut Ctrl+Alt+Shift+Enter."
                ToolTip.text: Accessible.description
                onClicked: window.openOverlayCalibration()
            }
            Dialog {
                id: overlayCalibrationDialog
                objectName: "overlayCalibrationDialog"
                title: "Overlay calibration"
                modal: true
                standardButtons: Dialog.NoButton
                width: Math.min(window.width - 48, 560)
                contentItem: ColumnLayout {
                    spacing: 10
                    Label { text: "Preview changes, then Save or Cancel. Invalid native settings are rolled back automatically."; wrapMode: Text.WordWrap; Layout.fillWidth: true }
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
                            const sizes = [[280, 180], [368, 206], [440, 232]]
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
                            from: 0.2
                            to: 1.0
                            stepSize: 0.05
                            value: window.overlayBridge ? window.overlayBridge.opacity : 0.9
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
                    Label { text: "Position: use the native overlay drag handle while preview is active; the selected display and clamped position are retained."; wrapMode: Text.WordWrap; Layout.fillWidth: true }
                    RowLayout {
                        Layout.alignment: Qt.AlignRight
                        Button { objectName: "overlayCalibrationPreview"; text: "Preview"; onClicked: { window.overlayCalibrationPreviewActive = true; if (window.overlayBridge) window.overlayBridge.showOverlay() } }
                        Button { objectName: "overlayCalibrationCancel"; text: "Cancel"; onClicked: { window.rollbackOverlayCalibration(); overlayCalibrationDialog.close() } }
                        Button { objectName: "overlayCalibrationSave"; text: "Save"; highlighted: true; onClicked: { if (window.saveOverlayCalibration()) overlayCalibrationDialog.close() } }
                    }
                }
                onClosed: if (window.overlayCalibrationOpen) window.rollbackOverlayCalibration()
            }
            Label {
                objectName: "overlayShortcutHelp"
                text: "Keyboard: Esc unlocks · Ctrl+Alt+U focuses unlock · Ctrl+Alt+I toggles click-through · Ctrl+Alt+H hides/restores · Ctrl+Alt+J focuses hide · Ctrl+Alt+W focuses show · Ctrl+Alt+Shift+W focuses restore · Ctrl+Alt+D focuses display · Ctrl+Alt+Y retries overlay · Ctrl+Alt+Shift+Y focuses retry · Ctrl+Alt+O cycles size · Ctrl+Alt+Z focuses size · Ctrl+Alt+Shift+O resets opacity · Ctrl+Alt+L focuses opacity · Ctrl+Alt+Shift+R reapplies saved settings · Ctrl+Alt+Shift+P focuses reapply · Ctrl+Alt+Shift+S reviews retained settings · Ctrl+Alt+Shift+M reviews overlay summary · Ctrl+Alt+Shift+B focuses beat pulse status"
                Accessible.name: "Overlay keyboard shortcuts"
                Accessible.role: Accessible.StaticText
                Accessible.description: "Keyboard shortcuts for unlocking, hiding, restoring, reapplying retained settings, reviewing the overlay summary, and focusing beat pulse status." + (window.overlayCaptureEvidenceStale ? " Live evidence is stale until fresh capture arrives." : "")
                ToolTip.text: text
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            ColumnLayout {
                visible: window.overlayBridge !== null
                objectName: "overlayRoutingControls"
                Layout.fillWidth: true
                spacing: 8
                Accessible.name: window.overlayBridge
                    ? "Overlay interaction and opacity controls: " + (window.overlayBridge.clickThrough ? "click-through" : "interactive") + ", " + Math.round(window.overlayBridge.opacity * 100) + "% opacity, settings revision " + window.overlaySettingsRevision + (window.overlayCaptureEvidenceStale ? ", live evidence stale until fresh capture" : window.overlayDisplayRecoveryPending ? ", recovery pending" : "")
                    : "Overlay interaction and opacity controls: unavailable; control-window fallback active"
                Accessible.role: Accessible.Grouping
                Accessible.description: "Configure pointer click-through and overlay opacity." + (window.overlayCaptureEvidenceStale ? " Live evidence is stale until fresh capture arrives." : window.overlayDisplayRecoveryPending ? " Recovery is pending." : "")
                ToolTip.text: "Overlay interaction mode and opacity; current value is announced when available"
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
                Slider {
                    id: overlayOpacityControl
                    objectName: "overlayOpacityControl"
                    from: 0.2
                    to: 1.0
                    stepSize: 0.05
                    value: window.overlayBridge ? window.overlayBridge.opacity : 0.9
                    enabled: window.overlayBridge !== null && window.overlayBridge.available
                    activeFocusOnTab: true
                    Accessible.name: "Overlay opacity"
                    Accessible.role: Accessible.Slider
                    Accessible.description: "Adjust overlay opacity from 20 to 100 percent."
                    ToolTip.text: "Overlay opacity: " + Math.round(value * 100) + "%"
                    onMoved: {
                        if (window.overlayBridge) window.overlayBridge.setOpacity(value)
                        window.handleOverlayOpacityChanged()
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
                    visible: window.overlayBridge !== null
                    text: visible
                        ? (window.overlayBridge.clickThrough ? "Keyboard recovery: press Escape to unlock overlay (Ctrl+Alt+U focuses Unlock)" : "Keyboard recovery: overlay controls are interactive")
                        : "Keyboard recovery unavailable"
                    Accessible.name: "Overlay keyboard recovery status"
                    Accessible.role: Accessible.StaticText
                    Accessible.description: visible && window.overlayBridge.clickThrough
                        ? text + ". Ctrl+Alt+U also focuses Unlock overlay from the control window. Ctrl+Alt+Shift+B focuses beat pulse status."
                        : visible ? text + ". Click-through can be enabled or disabled from the overlay controls." : text
                    ToolTip.text: visible ? Accessible.description : "Overlay keyboard recovery"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Label {
                    objectName: "overlayEndpointStatus"
                    visible: window.overlayBridge !== null
                    text: visible && window.endpointSelectionBridge && window.endpointSelectionBridge.selectedEndpoint !== ""
                        ? "Overlay endpoint: " + window.endpointSelectionBridge.selectedEndpoint
                        : "Overlay endpoint: none selected"
                    Accessible.name: "Overlay capture endpoint status, " + (window.overlayDisplayRecoveryPending ? "recovery pending" : "ready")
                    Accessible.role: Accessible.StaticText
                    Accessible.description: visible && window.endpointSelectionBridge && window.endpointSelectionBridge.selectedEndpoint !== ""
                        ? text + ". The overlay monitors the selected system output endpoint; it does not identify individual decks." + (window.overlayDisplayRecoveryPending ? " The selected endpoint remains retained while recovery is pending." : "") + (window.captureMonitorBridge && (window.captureMonitorBridge.status === "Error" || window.captureMonitorBridge.status === "Reacquiring") ? " Live overlay evidence is stale until fresh capture arrives." : "")
                        : text + ". Choose an output endpoint before starting monitoring." + (window.overlayDisplayRecoveryPending ? " The last endpoint selection remains retained while recovery is pending." : "")
                    ToolTip.text: visible ? Accessible.description : "Overlay capture endpoint"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Button {
                    objectName: "overlayEndpointRefreshAction"
                    visible: window.overlayBridge !== null
                    text: "Refresh overlay endpoint"
                    enabled: visible && window.endpointSelectionBridge !== null
                    Accessible.name: text
                    Accessible.role: Accessible.Button
                    Accessible.description: enabled ? "Refresh available output endpoints before starting or retrying overlay monitoring. " + (window.overlayDisplayRecoveryPending ? "Overlay recovery is pending." : "Overlay is ready.") + (window.captureMonitorBridge && (window.captureMonitorBridge.status === "Error" || window.captureMonitorBridge.status === "Reacquiring") ? " Live overlay evidence is stale until fresh capture arrives." : "") : "Output endpoint refresh is unavailable."
                    ToolTip.text: Accessible.description + " Current settings revision: " + window.overlaySettingsRevision + "."
                    onClicked: {
                        window.endpointSelectionBridge.refresh()
                        window.announceCaptureRecoveryState("Overlay endpoint refresh requested; choose an output endpoint before retrying monitoring.")
                        window.settingsPage.endpointSelector.forceActiveFocus()
                    }
                }
                Label {
                    id: overlayLiveMonitoringState
                    objectName: "overlayLiveMonitoringState"
                    activeFocusOnTab: true
                    visible: window.overlayBridge !== null
                    text: visible ? ("Overlay monitoring: " + window.liveBridge.status
                        + (window.liveBridge.status === "Tracking" ? " · live estimates updating" : " · waiting for accepted output")) : "Overlay monitoring unavailable"
                    Accessible.name: "Overlay live monitoring state, " + (window.overlayCaptureEvidenceStale ? "evidence stale until fresh capture" : window.overlayDisplayRecoveryPending ? "recovery pending" : "ready")
                    Accessible.role: Accessible.StaticText
                    Accessible.description: visible && window.liveBridge.status === "Tracking"
                        ? text + ". Estimates are attributed to the monitored combined output." + (window.overlayCaptureEvidenceStale ? " Previously displayed evidence is stale until fresh capture arrives." : "") + (window.overlayDisplayRecoveryPending ? " The selected endpoint remains retained while recovery is pending." : "")
                        : visible ? text + ". The overlay remains available while capture recovers; the selected endpoint remains retained." + (window.overlayCaptureEvidenceStale ? " Live overlay evidence is stale until fresh capture arrives." : "") : text
                    ToolTip.text: visible ? Accessible.description : "Overlay monitoring state"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Label {
                    objectName: "overlayCaptureRecoveryStatus"
                    visible: window.overlayBridge !== null && window.captureMonitorBridge !== null
                        && (window.captureMonitorBridge.status === "Error" || window.captureMonitorBridge.status === "Reacquiring")
                    text: window.captureMonitorBridge && window.captureMonitorBridge.status === "Reacquiring"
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
                    visible: window.overlayBridge !== null
                    text: visible && window.captureMonitorBridge && window.captureMonitorBridge.status === "Monitoring" ? "Stop overlay monitoring" : "Start overlay monitoring"
                    enabled: visible && window.captureMonitorBridge !== null
                        && window.captureMonitorBridge.status !== "Starting"
                        && window.captureMonitorBridge.status !== "Reacquiring"
                    Accessible.name: text
                        + (window.overlayCaptureEvidenceStale ? "; evidence stale until fresh capture" : window.overlayDisplayRecoveryPending ? "; recovery pending" : "; ready")
                    Accessible.role: Accessible.Button
                    Accessible.description: enabled
                        ? (window.captureMonitorBridge.status === "Monitoring" ? "Stop live output monitoring while keeping overlay settings available." : "Start live output monitoring for the overlay's combined-output estimates.") + (window.overlayDisplayRecoveryPending ? " Overlay recovery is pending." : " Overlay is ready.") + (window.overlayCaptureEvidenceStale ? " Live overlay evidence is stale until fresh capture arrives." : "")
                        : "Monitoring is transitioning; live overlay evidence is stale until the current capture state produces a fresh accepted snapshot."
                    ToolTip.text: Accessible.description + " Current settings revision: " + window.overlaySettingsRevision + "."
                    onClicked: {
                        if (!window.captureMonitorBridge) return
                        const status = window.captureMonitorBridge.status
                        if (status === "Monitoring") {
                            window.captureMonitorBridge.stop()
                            window.overlayCaptureEvidenceStale = true
                            window.announceCaptureRecoveryState("Overlay monitoring stopped; overlay settings remain available.")
                        } else if (status === "Starting" || status === "Reacquiring") {
                            window.announceCaptureRecoveryState("Overlay monitoring is already transitioning; no duplicate capture request was sent.")
                        } else {
                            window.overlayCaptureEvidenceStale = true
                            window.captureMonitorBridge.start()
                            window.announceCaptureRecoveryState("Overlay monitoring requested; waiting for accepted output data.")
                        }
                        retryOverlay.forceActiveFocus()
                    }
                }
                Button {
                    id: retryOverlayButton
                    objectName: "overlayCaptureRecoveryAction"
                    visible: window.overlayBridge !== null && window.captureMonitorBridge !== null
                        && (window.captureMonitorBridge.status === "Error" || window.captureMonitorBridge.status === "Reacquiring"
                            || window.overlayDisplayRecoveryPending || window.overlayLaunchFallbackActive)
                    text: "Retry overlay capture"
                    enabled: visible && window.captureMonitorBridge.start !== undefined
                    Accessible.name: text
                    Accessible.role: Accessible.Button
                    Accessible.description: enabled
                        ? "Retry the selected output capture for the overlay and wait for a fresh accepted snapshot; " + (window.overlayCaptureEvidenceStale ? "current evidence is stale; " : "") + "settings revision " + window.overlaySettingsRevision + "."
                        : "Overlay capture retry is unavailable; settings revision " + window.overlaySettingsRevision + "."
                    ToolTip.text: Accessible.description
                    onClicked: {
                        window.overlayCaptureEvidenceStale = true
                        window.captureMonitorBridge.start()
                        window.announceCaptureRecoveryState("Overlay capture retry requested; waiting for a fresh accepted snapshot.")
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
                    function clicked() { return window.handleOverlayRetryButtonAction() }
                    function forceActiveFocus() { retryOverlayButton.forceActiveFocus(); focusRequested = true }
                }
                Button {
                    objectName: "chooseOverlayOutput"
                    visible: window.overlayBridge !== null && window.captureMonitorBridge !== null
                        && (window.captureMonitorBridge.status === "Error" || window.captureMonitorBridge.status === "Reacquiring")
                    text: "Choose output"
                    enabled: visible && window.endpointSelectionBridge !== null
                    Accessible.name: "Choose overlay output"
                    Accessible.role: Accessible.Button
                    Accessible.description: enabled
                        ? "Choose another system output for overlay monitoring before retrying capture; current estimates remain unavailable until fresh output is accepted."
                        : "Output selection is unavailable while overlay capture recovers."
                    ToolTip.text: Accessible.description
                    onClicked: {
                        window.endpointSelectionBridge.refresh()
                        window.announceCaptureRecoveryState("Choose an output endpoint before retrying overlay capture.")
                        window.settingsPage.endpointSelector.forceActiveFocus()
                    }
                }
                Label {
                    objectName: "overlayEstimateAttribution"
                    visible: window.overlayBridge !== null
                    text: visible ? "Estimate source: selected system output · combined mix" : "Estimate source unavailable"
                    Accessible.name: "Overlay estimate attribution, " + (window.overlayCaptureEvidenceStale ? "evidence stale until fresh capture" : window.overlayDisplayRecoveryPending ? "recovery pending" : "ready")
                    Accessible.role: Accessible.StaticText
                    Accessible.description: visible
                        ? text + ". Track and deck metadata are unavailable unless a separately supported source provides them." + (window.overlayCaptureEvidenceStale ? " Previously displayed estimates are stale until fresh capture arrives." : window.overlayDisplayRecoveryPending ? " The selected combined-output source is retained while recovery is pending." : "")
                        : text
                    ToolTip.text: visible ? Accessible.description : "Overlay estimate source"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Label {
                    objectName: "overlayTrackMetadataUnavailable"
                    visible: window.overlayBridge !== null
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
                    visible: window.overlayBridge !== null
                    text: visible
                        ? (window.overlayDisplayRecoveryPending
                            ? "Overlay settings retained while recovery is pending"
                            : "Overlay settings retained: display, geometry, opacity, and interaction mode")
                        : "Overlay settings retention unavailable"
                    Accessible.name: "Overlay settings retention, " + (window.overlayCaptureEvidenceStale ? "evidence stale until fresh capture" : window.overlayDisplayRecoveryPending ? "recovery pending" : "ready") + ", revision " + window.overlaySettingsRevision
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
                    visible: window.overlayBridge !== null
                    text: window.overlayDisplayRecoveryPending ? "Review recovery settings" : "Review retained settings"
                    activeFocusOnTab: true
                    enabled: visible
                    Accessible.name: text
                    Accessible.role: Accessible.Button
                    Accessible.description: window.overlayDisplayRecoveryPending
                        ? "Focus the overlay settings-retention status to review persisted settings while recovery is pending; current settings revision " + window.overlaySettingsRevision + (window.overlayCaptureEvidenceStale ? ". Previously displayed evidence is stale until fresh capture arrives." : ".")
                        : "Focus the overlay settings-retention status to review persisted display, geometry, opacity, and interaction settings; current settings revision " + window.overlaySettingsRevision + "."
                    ToolTip.text: Accessible.description + " Current settings revision: " + window.overlaySettingsRevision + "."
                    onClicked: {
                        overlaySettingsRetentionStatus.forceActiveFocus()
                        window.announceCaptureRecoveryState(window.overlayDisplayRecoveryPending
                            ? "Reviewing retained overlay settings while recovery is pending; settings revision " + window.overlaySettingsRevision + "."
                            : "Reviewing retained overlay settings; native overlay recovery is available at settings revision " + window.overlaySettingsRevision + ".")
                    }
                }
                Label {
                    objectName: "overlayDataReadiness"
                    visible: window.overlayBridge !== null
                    text: visible
                        ? (visualizationPanel.visualizationCanvas.modeHasData ? "Overlay estimates: accepted snapshot ready" : "Overlay estimates: waiting for accepted snapshot")
                        : "Overlay estimates unavailable"
                    Accessible.name: "Overlay estimate readiness, " + (window.overlayCaptureEvidenceStale ? "evidence stale until fresh capture" : window.overlayDisplayRecoveryPending ? "recovery pending" : "ready")
                    Accessible.role: Accessible.StaticText
                    Accessible.description: visible && visualizationPanel.visualizationCanvas.modeHasData
                        ? text + ". The overlay is showing data from the current accepted visualization snapshot." + (window.overlayCaptureEvidenceStale ? " The accepted snapshot is stale until fresh capture arrives." : "") + (window.overlayDisplayRecoveryPending ? " The accepted snapshot remains retained while recovery is pending." : "")
                        : visible ? text + ". The overlay will update after monitoring accepts a replacement snapshot." + (window.overlayDisplayRecoveryPending ? " The last accepted snapshot remains retained while recovery is pending." : "") : text
                    ToolTip.text: visible ? Accessible.description : "Overlay estimate readiness"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Connections {
                    target: window.overlayBridge
                    function onOpacityChanged() {
                        if (window.overlayBridge && (!window.overlayOpacityEditInFlight || Math.abs(Number(window.overlayBridge.opacity) - window.overlayPendingOpacity) < 0.001))
                            overlayOpacityControl.value = window.overlayBridge.opacity
                    }
                }
            }
            ColumnLayout {
                visible: window.overlayBridge !== null
                objectName: "overlayDisplayControls"
                Layout.fillWidth: true
                spacing: 8
                Accessible.name: "Overlay display and size controls"
                Accessible.role: Accessible.Grouping
                Accessible.description: "Choose the overlay destination display and window size." + (window.overlayHiddenByUser ? " The overlay is hidden by user request." : "") + (window.overlayCaptureEvidenceStale ? " Live overlay evidence is stale until fresh capture arrives." : window.overlayDisplayRecoveryPending ? " Recovery is pending and live overlay evidence is stale until a display is confirmed." : "")
                ToolTip.text: "Overlay destination display and window size; current display is announced when available" + (window.overlayCaptureEvidenceStale ? "; live evidence is stale until fresh capture" : "")
                Label { text: "Display"; Accessible.name: "Overlay display control"; Accessible.role: Accessible.Heading; ToolTip.text: "Choose the overlay destination display" }
                ComboBox {
                    id: overlayDisplayControl
                    objectName: "overlayDisplayControl"
                    activeFocusOnTab: true
                    enabled: window.overlayBridge && window.overlayBridge.available && count > 0
                    model: window.overlayBridge ? window.overlayBridge.screenNames : []
                    currentIndex: window.overlayBridge && window.overlayBridge.screenIndex >= 0 ? window.overlayBridge.screenIndex : 0
                    onActivated: {
                        const requestedIndex = currentIndex
                        if (window.persistOverlayDisplaySelection(requestedIndex, currentText))
                            window.focusOverlayDisplaySelectionRecovery("Overlay display selected: " + currentText + ". Display selection is ready for recovery.")
                        else {
                            currentIndex = window.overlayBridge && window.overlayBridge.screenIndex >= 0 ? window.overlayBridge.screenIndex : 0
                            window.focusOverlayDisplaySelectionRecovery("Overlay display selection could not be applied; persisted display remains active.")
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
                    visible: window.overlayDisplaySelectionRequired && window.overlayPreferredDisplayName !== ""
                    text: "Forget saved display"
                    activeFocusOnTab: true
                    Accessible.name: "Forget saved overlay display"
                    Accessible.role: Accessible.Button
                    Accessible.description: "Clear the unavailable saved display so another display can be selected" + (window.overlayCaptureEvidenceStale ? ". Live overlay evidence is stale until fresh capture arrives." : "")
                    ToolTip.text: "Clear the unavailable saved display and choose a replacement" + (window.overlayCaptureEvidenceStale ? "; live evidence is stale until fresh capture" : "")
                    onClicked: {
                        window.forgetUnavailableOverlayDisplay()
                        window.announceCaptureRecoveryState("Saved overlay display cleared; choose a replacement display.")
                        overlayDisplay.forceActiveFocus()
                    }
                }
                Label {
                    objectName: "overlayVisibilityStatus"
                    visible: window.overlayBridge !== null
                    text: visible ? (window.overlayHiddenByUser ? "Overlay visibility: hidden by user" : "Overlay visibility: available") : "Overlay visibility unavailable"
                    Accessible.name: "Overlay visibility status"
                    Accessible.role: Accessible.StaticText
                    Accessible.description: visible && window.overlayHiddenByUser
                        ? text + ". Use Restore overlay to return the persisted overlay without losing monitoring or invalidating live evidence."
                        : visible ? text + ". Hide overlay preserves monitoring and live evidence, then restores the control window." + (window.overlayCaptureEvidenceStale ? " Live evidence is stale until fresh capture arrives." : "") : text
                    ToolTip.text: visible ? Accessible.description : "Overlay visibility status"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Label {
                    objectName: "overlayRecoveryActionStatus"
                    visible: window.overlayBridge !== null
                    text: visible
                        ? (window.overlayDisplayRecoveryPending ? "Overlay recovery: waiting for a compatible display · live evidence stale" : (window.overlayHiddenByUser ? "Overlay recovery: restore is available" : "Overlay recovery: ready"))
                        : "Overlay recovery unavailable"
                    Accessible.name: "Overlay recovery action status" + (window.overlayCaptureEvidenceStale ? ", evidence stale until fresh capture" : "")
                    Accessible.role: Accessible.StaticText
                    Accessible.description: visible && window.overlayDisplayRecoveryPending
                        ? text + ". Keep the control window available; live overlay evidence is stale until you choose or reconnect a display before restoring."
                        : visible && window.overlayHiddenByUser ? text + ". Restore overlay uses the persisted display, size, and opacity." : text
                    ToolTip.text: visible ? Accessible.description : "Overlay recovery status"
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
                Label {
                    objectName: "overlayDisplayEmptyState"
                    visible: window.overlayBridge && window.overlayBridge.screenNames.length === 0
                    text: "No displays are available for the overlay."
                    Accessible.name: "Overlay display empty state"
                    Accessible.role: Accessible.StaticText
                    Accessible.description: text + " Live overlay evidence is stale while no display is available; monitoring continues in the control window. Connect a display before choosing an overlay destination."
                    ToolTip.text: "Connect a display before choosing an overlay destination"
                }
                Label {
                    objectName: "overlayMissingDisplayRecovery"
                    visible: window.overlayDisplaySelectionRequired && window.overlayPreferredDisplayName !== ""
                    text: "Saved display unavailable: " + window.overlayPreferredDisplayName + ". Connect it or choose another display."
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
                    currentIndex: window.overlayPreferredSizeIndex
                    enabled: window.overlayBridge && window.overlayBridge.available && window.overlayBridge.screenNames.length > 0
                    onActivated: if (window.overlayBridge) {
                        const sizes = [[280, 180], [368, 206], [440, 232]]
                        const requestedIndex = currentIndex
                        const resized = window.overlayBridge.resizeOverlay(sizes[requestedIndex][0], sizes[requestedIndex][1])
                        if (resized) {
                                window.overlayPreferredSizeIndex = requestedIndex
                                window.overlaySettingsRevision += 1
                            window.focusOverlaySizeRecovery("DJ overlay size set to " + currentText + ".")
                        } else {
                            window.syncOverlaySettingsStateFromBridge()
                            currentIndex = window.overlayPreferredSizeIndex
                            window.focusOverlaySizeRecovery("DJ overlay size could not be changed; persisted size remains active.")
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
                visible: window.overlayBridge !== null && (window.overlayLaunchFallbackActive || !window.overlayBridge.available)
                text: window.overlayBridge && window.overlayBridge.available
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
                visible: window.overlayBridge !== null && (window.overlayLaunchFallbackActive || window.overlayDisplayRecoveryPending)
                text: window.overlayBridge && window.overlayBridge.available ? "Review recovery" : "Review recovery when display returns"
                activeFocusOnTab: true
                Accessible.name: text
                Accessible.role: Accessible.Button
                Accessible.description: "Focus the persisted overlay settings summary and review the next recovery action."
                ToolTip.text: Accessible.description
                onClicked: {
                    overlaySettingsSummary.forceActiveFocus()
                    window.announceCaptureRecoveryState("Overlay recovery workflow focused; review persisted display, size, opacity, and recovery state.")
                }
            }
            Label {
                objectName: "overlayRecoveryStep"
                visible: window.overlayBridge !== null && window.overlayDisplayRecoveryPending
                text: window.overlayBridge && window.overlayBridge.available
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
                text: window.overlayBridge && window.overlayBridge.geometry && window.overlayBridge.geometry.width > 0
                    ? "Overlay position/size: " + window.overlayBridge.geometry.x + "," + window.overlayBridge.geometry.y + " · " + window.overlayBridge.geometry.width + "×" + window.overlayBridge.geometry.height
                    : "Overlay geometry unavailable; control-window fallback remains active."
                Accessible.name: "Overlay geometry status: " + text + (window.overlayCaptureEvidenceStale ? " (live evidence stale until fresh capture)" : window.overlayDisplayRecoveryPending ? " (recovery pending)" : "")
                Accessible.role: Accessible.StaticText
                Accessible.description: window.overlayBridge && window.overlayBridge.geometry && window.overlayBridge.geometry.width > 0
                    ? "Persisted overlay position and size: " + text + (window.overlayDisplayRecoveryPending ? ". Recovery is pending; settings are retained." : "") + (window.overlayHiddenByUser ? " The overlay is hidden by user request." : ".")
                    : "Persisted overlay position and size unavailable; control-window fallback remains active and settings are retained."
                ToolTip.text: window.overlayDisplayRecoveryPending
                    ? "Current persisted overlay position and size; recovery is pending"
                    : "Current persisted overlay position and size"
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Label {
                objectName: "overlayRestoreState"
                text: window.overlayBridge && window.overlayBridge.displayName !== ""
                    ? "Persisted restore: " + window.overlayBridge.displayName + " · " + ["Compact", "Medium", "Large"][window.overlayPreferredSizeIndex] + " · " + (window.overlayBridge.geometry ? window.overlayBridge.geometry.x + "," + window.overlayBridge.geometry.y + " · " + window.overlayBridge.geometry.width + "×" + window.overlayBridge.geometry.height : "geometry unavailable") + " · " + Math.round(window.overlayBridge.opacity * 100) + "% opacity" + (window.overlayDisplayRecoveryPending ? " · recovery pending" : "")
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
                    + (window.overlayBridge && window.overlayBridge.displayName !== "" ? window.overlayBridge.displayName : "display unavailable")
                    + " · " + ["Compact", "Medium", "Large"][window.overlayPreferredSizeIndex]
                    + " · " + (window.overlayBridge ? Math.round(window.overlayBridge.opacity * 100) : 90) + "% opacity"
                    + (window.overlayHiddenByUser ? " · hidden by user" : "")
                    + (window.overlayLaunchFallbackActive ? " · launch fallback active" : "")
                    + " · settings revision " + window.overlaySettingsRevision
                    + (window.overlayDisplayRecoveryPending ? " · recovery pending · settings retained" : (window.overlayLaunchFallbackActive ? " · settings retained" : ""))
                Accessible.name: "Overlay settings summary, " + (window.overlayCaptureEvidenceStale ? "live evidence stale until fresh capture" : window.overlayDisplayRecoveryPending ? "recovery pending" : "ready")
                Accessible.role: Accessible.StaticText
                Accessible.description: "Current overlay display, size, opacity, and settings revision. "
                    + (window.overlayCaptureEvidenceStale
                        ? "Live overlay evidence is stale until fresh capture arrives; persisted settings remain available."
                        : window.overlayDisplayRecoveryPending
                        ? "Recovery is pending; persisted settings are retained while the display is restored."
                        : (window.overlayLaunchFallbackActive
                            ? "The overlay is using its launch fallback while persisted settings remain available."
                            : "The overlay is ready with persisted settings applied."))
                ToolTip.text: window.overlayCaptureEvidenceStale
                    ? "Overlay live evidence is stale until fresh capture; persisted display settings are retained"
                    : window.overlayDisplayRecoveryPending
                    ? "Overlay recovery pending; persisted display settings are retained"
                    : (window.overlayLaunchFallbackActive
                        ? "Overlay launch fallback active; persisted display settings are available"
                        : "Current overlay display, size, opacity, and recovery state")
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Button {
                id: overlaySettingsSummaryReviewAction
                objectName: "overlaySettingsSummaryReviewAction"
                visible: window.overlayBridge !== null
                text: window.overlayLaunchFallbackActive ? "Review recovery" : "Review overlay summary"
                activeFocusOnTab: true
                Accessible.name: text + ", " + (window.overlayCaptureEvidenceStale ? "live evidence stale until fresh capture" : window.overlayDisplayRecoveryPending ? "recovery pending" : "ready")
                Accessible.role: Accessible.Button
                Accessible.description: "Focus the consolidated overlay settings summary for display, size, opacity, and recovery state; "
                    + (window.overlayCaptureEvidenceStale ? "live overlay evidence is stale until fresh capture; " : window.overlayDisplayRecoveryPending ? "recovery is pending and live overlay evidence is stale; " : "recovery is ready; ")
                    + "current settings revision " + window.overlaySettingsRevision + "."
                ToolTip.text: Accessible.description
                onClicked: {
                    overlaySettingsSummary.forceActiveFocus()
                    window.announceCaptureRecoveryState((window.overlayLaunchFallbackActive ? "Overlay recovery reviewed" : "Overlay summary reviewed") + "; settings revision " + window.overlaySettingsRevision + (window.overlayCaptureEvidenceStale ? ". Live evidence is stale until fresh capture arrives." : window.overlayDisplayRecoveryPending ? ", recovery pending." : "."))
                }
            }
            Label {
                objectName: "overlayPersistedRecoveryDiagnostic"
                visible: window.overlayBridge !== null && !window.overlayBridge.available
                    && typeof storageRecovery !== "undefined"
                    && storageRecovery.analysisAdmissionResult !== undefined
                    && storageRecovery.analysisAdmissionResult !== ""
                    && !window.overlayPersistedDiagnosticDismissed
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
                visible: window.overlayRecoveryPausedByUser
                text: "Recovery paused · monitoring continues"
                Accessible.name: "Overlay recovery paused"
                Accessible.role: Accessible.StaticText
                Accessible.description: "Native overlay recovery is paused by user choice; start another retry when ready."
                ToolTip.text: Accessible.description
                Layout.fillWidth: true
            }
            Label {
                objectName: "overlayRecoveryPausedDisplayStatus"
                visible: window.overlayRecoveryPausedByUser
                text: window.overlayBridge && window.overlayBridge.displayName !== ""
                    ? "Paused recovery target: " + window.overlayBridge.displayName
                    : "Paused recovery target unavailable; persisted display settings remain retained."
                Accessible.name: "Paused overlay recovery target"
                Accessible.role: Accessible.StaticText
                Accessible.description: "The selected display and retained geometry remain unchanged while overlay recovery is paused."
                ToolTip.text: Accessible.description
                Layout.fillWidth: true
            }
            Label {
                objectName: "overlayResumeRecoveryShortcutHint"
                visible: window.overlayRecoveryPausedByUser
                text: "Resume recovery: Ctrl+Alt+Shift+R · focus paused recovery: Escape"
                Accessible.name: "Paused overlay recovery keyboard shortcuts"
                Accessible.role: Accessible.StaticText
                Accessible.description: "Keyboard shortcuts remain available while recovery is paused: Ctrl+Alt+Shift+R resumes recovery and Escape focuses the paused recovery controls."
                ToolTip.text: Accessible.description
                Layout.fillWidth: true
            }
            Label {
                objectName: "overlayPausedRecoveryPageShortcutHint"
                visible: window.overlayRecoveryPausedByUser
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
                visible: window.overlayRecoveryPausedByUser
                text: "Resume recovery"
                activeFocusOnTab: true
                enabled: window.overlayBridge && window.overlayBridge.screenNames.length > 0
                Accessible.name: "Resume overlay recovery"
                Accessible.role: Accessible.Button
                Accessible.description: "Resume native overlay recovery with a new bounded attempt while keeping monitoring available; live evidence is stale until fresh capture arrives"
                ToolTip.text: "Resume native overlay recovery; live evidence is stale until fresh capture"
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
            Label {
                objectName: "overlayRecoveryAttemptStatus"
                visible: window.overlayRecoveryAttemptCount > 0
                text: "Recovery attempts: " + window.overlayRecoveryAttemptCount + "/" + window.overlayRecoveryAttemptLimit
                Accessible.name: "Overlay recovery attempt progress"
                Accessible.role: Accessible.StaticText
                Accessible.description: "Bounded native overlay recovery attempt progress"
                ToolTip.text: Accessible.description
                Layout.fillWidth: true
            }
            Button {
                id: stopOverlayRecovery
                visible: window.overlayRecoveryAttemptCount > 0 && window.overlayRecoveryAttemptCount < window.overlayRecoveryAttemptLimit
                text: "Stop recovery"
                objectName: "stopOverlayRecovery"
                activeFocusOnTab: true
                enabled: true
                Accessible.name: "Stop overlay recovery"
                Accessible.role: Accessible.Button
                Accessible.description: "Pause native overlay recovery attempts while keeping monitoring available; live overlay evidence remains stale until recovery succeeds"
                ToolTip.text: "Stop retrying and keep monitoring; overlay evidence remains stale"
                onClicked: window.handleOverlayStopRecoveryAction()
            }
            Button {
                id: clearOverlaySafeMode
                visible: window.overlayRecoveryAttemptCount >= window.overlayRecoveryAttemptLimit
                text: "Clear safe mode"
                objectName: "clearOverlaySafeMode"
                activeFocusOnTab: true
                enabled: true
                Accessible.name: "Clear overlay safe mode"
                Accessible.role: Accessible.Button
                Accessible.description: "Clear the native overlay retry limit and make Retry overlay available again"
                ToolTip.text: "Clear safe mode and allow another overlay retry"
                onClicked: window.handleOverlayClearSafeModeAction()
            }
            Item { Layout.preferredHeight: 24 }
        }
    }
}
