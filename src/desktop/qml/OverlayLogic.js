.pragma library

function transitionCaptureEvidence(window, stale, message, focusTarget) {
    const nativeRecoveryPending = window.overlayBridge && !window.overlayBridge.available
    const effectiveStale = stale || nativeRecoveryPending
    window.overlayCaptureEvidenceStale = effectiveStale
    if (message !== "") {
        const freshness = effectiveStale
                ? "Live evidence is stale until native recovery completes and fresh capture arrives."
                : "Fresh accepted capture is available."
        window.announceCaptureRecoveryState(message + " " + freshness)
    }
    if (focusTarget && window.startupComplete) {
        if (effectiveStale) {
            window.navigation.currentIndex = 1
            window.show()
            window.requestActivate()
        }
        focusTarget.forceActiveFocus()
    }
    return focusTarget !== null && focusTarget !== undefined
}

function focusOverlayAvailabilityRecovery(window, message, target) {
    if (!window.startupComplete)
        return target !== null && target !== undefined
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    window.announceCaptureRecoveryState(message + " " + (window.overlayCaptureEvidenceStale ? "Live evidence is stale until fresh capture arrives." : "Retained settings remain available."))
    if (target) {
        target.forceActiveFocus()
        Qt.callLater(function() { if (target) target.forceActiveFocus() })
    }
    return target !== null && target !== undefined
}

function focusOverlayBridgeSettingsFailure(window, message, target) {
    window.overlayLaunchFallbackActive = true
    window.overlayDisplayRecoveryPending = true
    return focusOverlayAvailabilityRecovery(window, message + " Persisted settings remain retained for retry.", target)
}

function focusOverlayRestoredState(window, message, target) {
    if (!window.startupComplete)
        return target !== null && target !== undefined
    window.show()
    window.raise()
    window.requestActivate()
    window.announceCaptureRecoveryState(message + " " + (window.overlayCaptureEvidenceStale ? "Live evidence remains stale until fresh capture." : "Fresh capture can now be accepted."))
    if (target)
        target.forceActiveFocus()
    return target !== null && target !== undefined
}

function focusOverlayHiddenState(window, message, target) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    window.announceCaptureRecoveryState(message + " " + (window.overlayCaptureEvidenceStale ? "Live evidence remains stale until fresh capture." : "Retained settings remain available."))
    if (target)
        target.forceActiveFocus()
    return target !== null && target !== undefined
}

function focusOverlayRestoreFailure(window, message, target) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    window.announceCaptureRecoveryState(message + " Live evidence is stale until a fresh capture arrives.")
    if (target)
        target.forceActiveFocus()
    return target !== null && target !== undefined
}

function focusOverlayUnlockState(window, message, target) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    window.announceCaptureRecoveryState(message + " " + (window.overlayCaptureEvidenceStale ? "Live evidence remains stale until fresh capture." : "Interaction state is current."))
    if (target) {
        target.forceActiveFocus()
        Qt.callLater(function() { if (target) target.forceActiveFocus() })
    }
    return target !== null && target !== undefined
}

function focusOverlaySettingsRecoveryFailure(window, message, target) {
    window.overlayCaptureEvidenceStale = true
    window.overlayLaunchFallbackActive = true
    window.overlayDisplayRecoveryPending = true
    return focusOverlayRestoreFailure(window, message, target)
}

function focusOverlayAttachFailure(window, message) {
    window.overlayLaunchFallbackActive = true
    window.overlayDisplayRecoveryPending = true
    window.overlayDisplaySelectionRequired = true
    window.overlayCaptureEvidenceStale = true
    return focusOverlayAvailabilityRecovery(window, message + " Live evidence is stale until fresh capture arrives.", window.djPage.overlayDisplay)
}

function focusOverlayCaptureStartupFailure(window) {
    window.overlayCaptureEvidenceStale = true
    window.overlayDisplayRecoveryPending = true
    window.announceCaptureRecoveryState("Overlay capture is unavailable; displayed estimates are stale until monitoring connects. Recovery remains available from the control window.")
    return true
}

function focusOverlayRecoveryAction(window, message) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    window.announceCaptureRecoveryState(message + " " + window.overlayRecoveryEvidenceLabel + ".")
    window.djPage.resumeOverlayRecovery.forceActiveFocus()
    return true
}

function restoreOverlayDisplaySelectionFromBridge(window) {
    if (!window.overlayBridge) {
        window.overlayDisplayRecoveryPending = true
        window.overlayDisplaySelectionRequired = true
        window.overlayLaunchFallbackActive = true
        window.overlayCaptureEvidenceStale = true
        return false
    }
    if (window.overlayBridge.displayName !== "" && window.overlayPreferredDisplayName === "")
        window.overlayPreferredDisplayName = window.overlayBridge.displayName
    if (window.overlayBridge.screenIndex >= 0)
        window.overlayPreferredScreenIndex = window.overlayBridge.screenIndex
    const savedIndex = window.overlayPreferredDisplayName !== ""
        ? window.overlayBridge.screenNames.indexOf(window.overlayPreferredDisplayName)
        : window.overlayPreferredScreenIndex
    window.overlayDisplaySelectionRequired = !window.overlayBridge.available
        || window.overlayBridge.screenNames.length === 0 || savedIndex < 0
    window.overlayDisplayRecoveryPending = window.overlayBridge.screenNames.length === 0 || window.overlayDisplaySelectionRequired
    window.overlayLaunchFallbackActive = window.overlayDisplaySelectionRequired
    if (window.overlayDisplaySelectionRequired)
        window.overlayCaptureEvidenceStale = true
    return window.overlayBridge.available && savedIndex >= 0
}

function restoreOverlayVisualStateFromBridge(window) {
    if (!window.overlayBridge) {
        window.overlayLaunchFallbackActive = true
        window.overlayDisplayRecoveryPending = true
        return false
    }
    const savedGeometry = window.overlayBridge.geometry
    if (!savedGeometry || !isFinite(savedGeometry.x) || !isFinite(savedGeometry.y)
            || !isFinite(savedGeometry.width) || !isFinite(savedGeometry.height)
            || savedGeometry.width <= 0 || savedGeometry.height <= 0) {
        window.overlayLaunchFallbackActive = true
        window.overlayDisplayRecoveryPending = true
        const geometryDisplay = window.overlayPreferredDisplayName !== "" ? window.overlayPreferredDisplayName : "the saved display"
        const geometryReason = savedGeometry && (!isFinite(savedGeometry.x) || !isFinite(savedGeometry.y))
                ? "position" : (savedGeometry && (!isFinite(savedGeometry.width) || !isFinite(savedGeometry.height))
                    ? "size" : "geometry")
        window.announceCaptureRecoveryState("Persisted overlay " + geometryReason + " unavailable for " + geometryDisplay + "; control-window fallback remains active.")
        return false
    }
    if (window.overlayBridge.resizeOverlay(savedGeometry.width, savedGeometry.height) === false) {
        window.overlayLaunchFallbackActive = true
        window.overlayDisplayRecoveryPending = true
        window.announceCaptureRecoveryState("Persisted overlay geometry could not be restored; control-window fallback remains active.")
        return false
    }
    const savedOpacity = Number(window.overlayBridge.opacity)
    let usedSafeOpacity = false
    if (isFinite(savedOpacity) && savedOpacity >= 0.2 && savedOpacity <= 1.0) {
        if (window.overlayBridge.setOpacity(savedOpacity) === false) {
            window.overlayLaunchFallbackActive = true
            window.overlayDisplayRecoveryPending = true
            window.announceCaptureRecoveryState("Persisted overlay opacity could not be restored; control-window fallback remains active.")
            return false
        }
    } else {
        usedSafeOpacity = true
        window.overlayInvalidOpacityRecoveryPending = true
        if (window.overlayBridge.setOpacity(0.9) === false) {
            window.overlayLaunchFallbackActive = true
            window.overlayDisplayRecoveryPending = true
            window.announceCaptureRecoveryState("Persisted overlay opacity unavailable; safe opacity could not be applied.")
            return false
        }
        window.announceCaptureRecoveryState("Persisted overlay opacity unavailable; safe 90 percent opacity applied.")
    }
    window.announceCaptureRecoveryState(usedSafeOpacity
        ? "Persisted overlay geometry restored; invalid opacity replaced with safe 90 percent opacity."
        : "Persisted overlay geometry and opacity restored.")
    window.overlayRecoveryPausedByUser = false
    syncOverlaySizePreferenceFromGeometry(window, savedGeometry)
    return true
}

function syncOverlaySizePreferenceFromGeometry(window, geometry) {
    if (!geometry || !isFinite(geometry.x) || !isFinite(geometry.y) || !isFinite(geometry.width) || !isFinite(geometry.height) || geometry.width <= 0 || geometry.height <= 0) {
        window.overlayLaunchFallbackActive = true
        window.overlayDisplayRecoveryPending = true
        return false
    }
    const sizes = [[250, 110], [310, 130], [430, 180]]
    let best = 0
    let bestDistance = Number.MAX_VALUE
    for (let index = 0; index < sizes.length; ++index) {
        const distance = Math.abs(geometry.width - sizes[index][0])
                + Math.abs(geometry.height - sizes[index][1])
        if (distance < bestDistance) {
            best = index
            bestDistance = distance
        }
    }
    window.overlayPreferredSizeIndex = best
    return true
}

function syncOverlayGeometryStateFromBridge(window) {
    if (!window.overlayBridge || !window.overlayBridge.geometry
            || !isFinite(window.overlayBridge.geometry.x)
            || !isFinite(window.overlayBridge.geometry.y)
            || !isFinite(window.overlayBridge.geometry.width)
            || !isFinite(window.overlayBridge.geometry.height)
            || window.overlayBridge.geometry.width <= 0
            || window.overlayBridge.geometry.height <= 0) {
        window.overlayLaunchFallbackActive = true
        window.overlayDisplayRecoveryPending = true
        return false
    }
    const geometry = window.overlayBridge.geometry
    if (window.overlayBridge.displayName !== "")
        window.overlayPreferredDisplayName = window.overlayBridge.displayName
    if (window.overlayBridge.screenIndex >= 0)
        window.overlayPreferredScreenIndex = window.overlayBridge.screenIndex
    syncOverlaySizePreferenceFromGeometry(window, geometry)
    window.overlayGeometryRevision += 1
    return true
}

function syncOverlaySettingsStateFromBridge(window) {
    if (!window.overlayBridge) {
        window.overlayLaunchFallbackActive = true
        window.overlayDisplayRecoveryPending = true
        return false
    }
    const geometryReady = syncOverlayGeometryStateFromBridge(window)
    const opacity = Number(window.overlayBridge.opacity)
    if (!isFinite(opacity) || opacity < 0.2 || opacity > 1.0 || !geometryReady) {
        window.overlayLaunchFallbackActive = true
        window.overlayDisplayRecoveryPending = true
        return false
    }
    window.overlaySettingsRevision += 1
    return geometryReady
}

function syncOverlaySettingsFromBridge(window) {
    if (!window.overlayBridge) {
        window.overlayLaunchFallbackActive = true
        window.overlayDisplayRecoveryPending = true
        return false
    }
    restoreOverlayDisplaySelectionFromBridge(window)
    if (!window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        window.overlayLaunchFallbackActive = true
        window.overlayDisplayRecoveryPending = true
        window.announceCaptureRecoveryState("Overlay startup state is unavailable; control-window fallback remains active until a display recovers.")
        return false
    }
    const visualStateReady = restoreOverlayVisualStateFromBridge(window)
    window.overlayLaunchFallbackActive = false
    if (visualStateReady) {
        window.overlayDisplayRecoveryPending = false
        window.announceCaptureRecoveryState(window.overlayInvalidOpacityRecoveryPending
            ? "Overlay settings synchronized; invalid opacity replaced with safe 90 percent opacity."
            : "Overlay settings synchronized from native state.")
        return true
    }
    window.overlayLaunchFallbackActive = true
    window.overlayDisplayRecoveryPending = true
    window.announceCaptureRecoveryState("Overlay settings could not be synchronized; control-window fallback remains active.")
    return false
}

function markOverlayRecoveryStale(window, reason) {
    window.overlayCaptureEvidenceStale = true
    window.overlayDisplayRecoveryPending = true
    if (reason !== "")
        window.announceCaptureRecoveryState(reason + " Live evidence is stale until fresh capture arrives.")
}

function restoreOverlayFallbackControls(window, reason) {
    window.overlayLaunchFallbackActive = true
    window.overlayDisplayRecoveryPending = true
    window.overlayCaptureEvidenceStale = true
    window.overlayHiddenByUser = false
    window.show()
    window.raise()
    window.requestActivate()
    window.djPage.overlayDisplay.forceActiveFocus()
    if (reason !== "")
        window.announceCaptureRecoveryState(reason + " Live evidence is stale until fresh capture arrives.")
}

function showOverlayAndHideControls(window) {
    window.overlayHiddenByUser = false
    if (!window.overlayBridge || !window.overlayBridge.available) {
        window.overlayLaunchFallbackActive = true
        markOverlayRecoveryStale(window, "DJ overlay unavailable; control window remains available as the tray/taskbar fallback.")
        const savedDisplay = window.overlayPreferredDisplayName !== "" ? window.overlayPreferredDisplayName : "the saved display"
        restoreOverlayFallbackControls(window, "DJ overlay unavailable; control window remains available as the tray/taskbar fallback. Persisted settings for " + savedDisplay + " remain retained for the next retry.")
        focusOverlayRestoreFailure(window, "DJ overlay unavailable; control window remains available as the tray/taskbar fallback and persisted settings remain retained.", window.djPage.overlayDisplay)
        return false
    }
    if (!restoreOverlayVisualStateFromBridge(window)) {
        window.overlayLaunchFallbackActive = true
        markOverlayRecoveryStale(window, "DJ overlay visual state unavailable; control window remains available as the tray/taskbar fallback.")
        restoreOverlayFallbackControls(window, "DJ overlay visual state unavailable; control window remains available as the tray/taskbar fallback and overlay settings are retained.")
        focusOverlayRestoreFailure(window, "DJ overlay visual state unavailable; control window remains available as the tray/taskbar fallback and overlay settings remain retained.", window.djPage.overlayDisplay)
        return false
    }
    window.overlayWasVisibleBeforeAvailabilityLoss = false
    window.overlayDisplayRecoveryPending = false
    if (!window.overlayBridge.showOverlay()) {
        window.overlayLaunchFallbackActive = true
        markOverlayRecoveryStale(window, "DJ overlay could not be restored; control window remains available as the tray/taskbar fallback.")
        restoreOverlayFallbackControls(window, "")
        focusOverlayRestoreFailure(window, "DJ overlay could not be restored; control window remains available as the tray/taskbar fallback and overlay settings are retained.", window.djPage.retryOverlay)
        return false
    }
    const restoredGeometry = window.overlayBridge.geometry
    window.overlayRecoveryPausedByUser = false
    window.overlayWasVisibleBeforeAvailabilityLoss = true
    window.announceCaptureRecoveryState(restoredGeometry && restoredGeometry.width > 0
        ? "DJ overlay relaunched at its persisted position and size."
        : "DJ overlay shown; output monitoring remains bound to the selected display.")
    window.overlayHiddenByUser = false
    window.hide()
    return true
}

function unlockOverlayAndRestoreFocus(window) {
    if (!window.overlayBridge || !window.overlayBridge.clickThrough)
        return false
    if (!window.overlayBridge.setClickThrough(false)) {
        window.overlayLaunchFallbackActive = true
        window.overlayDisplayRecoveryPending = true
        focusOverlayUnlockState(window, "DJ overlay could not be unlocked; control-window fallback remains available.", window.unlockOverlay)
        return false
    }
    window.overlayLaunchFallbackActive = false
    window.overlayDisplayRecoveryPending = false
    focusOverlayUnlockState(window, "DJ overlay unlocked; keyboard and pointer interaction restored.", window.unlockOverlay)
    return true
}

function reapplyOverlaySettingsAndRestore(window) {
    if (!window.overlayBridge || !window.overlayBridge.available) {
        focusOverlaySettingsRecoveryFailure(window, "Persisted overlay settings unavailable; control window remains available as the tray/taskbar fallback.", window.djPage.overlayDisplay)
        return false
    }
    if (window.overlayBridge.screenIndex >= window.overlayBridge.screenNames.length) {
        focusOverlaySettingsRecoveryFailure(window, "Persisted overlay display is no longer available; choose another display before restoring the overlay.", window.djPage.overlayDisplay)
        return false
    }
    if (window.overlayBridge.screenIndex >= 0) {
        if (!window.overlayBridge.moveToScreen(window.overlayBridge.screenIndex)) {
            focusOverlaySettingsRecoveryFailure(window, "Persisted overlay display is unavailable; choose another display before restoring the overlay.", window.djPage.overlayDisplay)
            return false
        }
    }
    if (!restoreOverlayVisualStateFromBridge(window)) {
        focusOverlaySettingsRecoveryFailure(window, "Persisted overlay visual state is unavailable; choose a display and try restoring again.", window.djPage.overlayDisplay)
        return false
    }
    window.announceCaptureRecoveryState("Persisted overlay display, geometry, and opacity reapplied.")
    return showOverlayAndHideControls(window)
}

function focusOverlayReapplyShortcut(window) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    if (!window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        focusOverlayDisplayRecoveryFailure(window, "Reapply settings is unavailable until the native overlay and a destination display are ready.", window.djPage.overlayDisplay)
        return false
    }
    window.announceCaptureRecoveryState("Reapplying saved overlay display, size, position, and opacity. " + (window.overlayCaptureEvidenceStale ? "Live evidence remains stale until fresh capture arrives." : "Retained settings are current."))
    return handleOverlayReapplyButtonAction(window)
}

function handleOverlayReapplyButtonAction(window) {
    if (window.overlayDisplaySelectionRequired || !window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        focusOverlayDisplayRecoveryFailure(window, "Choose an available display before reapplying saved overlay settings.", window.djPage.overlayDisplay)
        return false
    }
    const reapplied = reapplyOverlaySettingsAndRestore(window)
    if (reapplied)
        window.djPage.overlaySettingsRetentionReviewAction.forceActiveFocus()
    return reapplied
}

function handleOverlayUnlockAction(window) {
    if (!window.overlayBridge || !window.overlayBridge.available || !window.overlayBridge.clickThrough) {
        focusOverlayAvailabilityRecovery(window, "Overlay unlock is unavailable because click-through mode is not active or the native overlay is unavailable.", window.unlockOverlay)
        return false
    }
    const restored = unlockOverlayAndRestoreFocus(window)
    if (restored)
        window.overlayInteractionMode.forceActiveFocus()
    return restored
}

function focusOverlaySummaryReviewShortcut(window) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    window.djPage.overlaySettingsSummaryReviewAction.forceActiveFocus()
    window.announceCaptureRecoveryState("Overlay summary review control focused; settings revision " + window.overlaySettingsRevision + (window.overlayDisplayRecoveryPending ? ", recovery pending." : ".") + (window.overlayCaptureEvidenceStale ? " Live evidence remains stale until fresh capture arrives." : " Live evidence is current."))
    return true
}

function focusOverlayUnlockShortcut(window) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    if (!window.overlayBridge || !window.overlayBridge.available || !window.overlayBridge.clickThrough) {
        focusOverlayAvailabilityRecovery(window, "Unlock overlay is unavailable because click-through mode is not active or the native overlay is unavailable.", window.unlockOverlay)
        return false
    }
    window.unlockOverlay.forceActiveFocus()
    window.announceCaptureRecoveryState("Unlock overlay control focused; press Enter to restore interaction." + (window.overlayCaptureEvidenceStale ? " Live evidence remains stale until fresh capture arrives." : ""))
    return true
}

function focusOverlayShowShortcut(window) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    if (window.overlayDisplaySelectionRequired || !window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        focusOverlayDisplayRecoveryFailure(window, "Show overlay is unavailable until an available display is selected.", window.djPage.showOverlay)
        return false
    }
    window.djPage.showOverlay.forceActiveFocus()
    window.announceCaptureRecoveryState("Show overlay control focused." + (window.overlayCaptureEvidenceStale ? " Live evidence remains stale until fresh capture arrives." : ""))
    return true
}

function focusOverlayHideShortcut(window) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    if (!window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        focusOverlayAvailabilityRecovery(window, "Hide overlay is unavailable because the native overlay or destination display is not available; control-window fallback remains active.", window.djPage.showOverlay)
        return false
    }
    if (window.overlayHiddenByUser)
        window.djPage.restoreOverlay.forceActiveFocus()
    else
        window.djOverlay.hideOverlay.forceActiveFocus()
    window.announceCaptureRecoveryState("Hide overlay control focused; " + (window.overlayHiddenByUser ? "Restore is ready." : "Hide is ready.") + (window.overlayCaptureEvidenceStale ? " Live evidence remains stale until fresh capture arrives." : ""))
    return true
}

function focusOverlaySizeShortcut(window) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    if (!window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        focusOverlayAvailabilityRecovery(window, "Overlay size is unavailable until the native overlay and a destination display are ready.", window.djPage.overlaySize)
        return false
    }
    window.djPage.overlaySize.forceActiveFocus()
    window.announceCaptureRecoveryState("Overlay size control focused; current size is " + window.djPage.overlaySize.currentText + "." + (window.overlayCaptureEvidenceStale ? " Live evidence remains stale until fresh capture arrives." : ""))
    return true
}

function focusOverlayClickThroughShortcut(window) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    if (!window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        focusOverlayAvailabilityRecovery(window, "Overlay click-through is unavailable until the native overlay and a destination display are ready.", window.djPage.clickThroughToggle)
        return false
    }
    window.djPage.clickThroughCompatibility.forceActiveFocus()
    window.announceCaptureRecoveryState("Overlay click-through control focused; current mode is " + (window.overlayBridge.clickThrough ? "enabled" : "disabled") + "." + (window.overlayCaptureEvidenceStale ? " Live evidence remains stale until fresh capture arrives." : ""))
    return true
}

function focusOverlayOpacityShortcut(window) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    if (!window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        focusOverlayAvailabilityRecovery(window, "Overlay opacity is unavailable until the native overlay and a destination display are ready.", window.djPage.overlayOpacityControl)
        return false
    }
    window.djPage.overlayOpacityCompatibility.forceActiveFocus()
    window.announceCaptureRecoveryState("Overlay opacity control focused; current value is " + Math.round(window.overlayBridge.opacity * 100) + " percent." + (window.overlayCaptureEvidenceStale ? " Live evidence remains stale until fresh capture arrives." : ""))
    return true
}

function handleOverlayOpacityResetResult(window, applied, resetOpacity) {
    if (applied) {
        window.overlayOpacityEditInFlight = true
        window.overlayPendingOpacity = resetOpacity
        window.overlaySettingsRevision += 1
        window.announceCaptureRecoveryState("DJ overlay opacity reset to 90 percent.")
    } else {
        window.overlayCaptureEvidenceStale = true
        syncOverlaySettingsStateFromBridge(window)
        window.announceCaptureRecoveryState("DJ overlay opacity could not be reset; persisted opacity remains active. Live evidence remains stale until fresh capture arrives.")
    }
    window.djPage.overlayOpacityControl.forceActiveFocus()
}

function handleOverlayOpacityResetAction(window, resetOpacity) {
    if (window.overlayOpacityEditInFlight) {
        focusOverlayOpacityEditRecovery(window, "Overlay opacity update is already pending; no duplicate reset was sent.")
        return false
    }
    if (!window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        focusOverlayAvailabilityRecovery(window, "Overlay opacity reset is unavailable until the native overlay and a destination display are ready.", window.djPage.overlayOpacityControl)
        return false
    }
    const applied = window.overlayBridge.setOpacity(resetOpacity)
    handleOverlayOpacityResetResult(window, applied, resetOpacity)
    return applied
}

function handleOverlaySizeShortcut(window) {
    if (!window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        focusOverlayAvailabilityRecovery(window, "Overlay size shortcut is unavailable until the native overlay and a destination display are ready.", window.djPage.overlaySize)
        return false
    }
    const sizes = [[250, 110], [310, 130], [430, 180]]
    const nextIndex = (window.overlayPreferredSizeIndex + 1) % sizes.length
    const resized = window.overlayBridge.resizeOverlay(sizes[nextIndex][0], sizes[nextIndex][1])
    handleOverlaySizeChangeResult(window, resized, nextIndex)
    return resized
}

function openOverlayCalibration(window) {
    if (!window.overlayBridge) return false
    window.overlayCalibrationSavedScreenIndex = window.overlayBridge.screenIndex
    window.overlayCalibrationSavedSizeIndex = window.overlayPreferredSizeIndex
    window.overlayCalibrationSavedOpacity = Number(window.overlayBridge.opacity)
    window.overlayCalibrationSavedClickThrough = Boolean(window.overlayBridge.clickThrough)
    window.overlayCalibrationPreviewActive = false
    window.overlayCalibrationOpen = true
    window.djPage.overlayCalibrationDialog.open()
    return true
}

function rollbackOverlayCalibration(window) {
    if (!window.overlayBridge) return false
    window.overlayBridge.setClickThrough(false)
    const sizes = [[250, 110], [310, 130], [430, 180]]
    if (window.overlayCalibrationSavedScreenIndex >= 0)
        window.overlayBridge.moveToScreen(window.overlayCalibrationSavedScreenIndex)
    window.overlayBridge.resizeOverlay(sizes[window.overlayCalibrationSavedSizeIndex][0], sizes[window.overlayCalibrationSavedSizeIndex][1])
    window.overlayBridge.setOpacity(window.overlayCalibrationSavedOpacity)
    window.overlayPreferredSizeIndex = window.overlayCalibrationSavedSizeIndex
    if (window.overlayCalibrationSavedClickThrough)
        window.overlayBridge.setClickThrough(true)
    window.overlayCalibrationPreviewActive = false
    window.overlayCalibrationOpen = false
    return true
}

function saveOverlayCalibration(window) {
    if (!window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0)
        return rollbackOverlayCalibration(window)
    if (window.overlayCalibrationSavedClickThrough && !window.overlayBridge.setClickThrough(true))
        return rollbackOverlayCalibration(window)
    window.overlayCalibrationPreviewActive = false
    window.overlayCalibrationOpen = false
    window.overlaySettingsRevision += 1
    window.announceCaptureRecoveryState("Overlay calibration saved; display, size, opacity, position, and click-through settings are retained.")
    return true
}

function focusOverlayOpacityEditRecovery(window, message) {
    window.djPage.overlayOpacityControl.forceActiveFocus()
    window.announceCaptureRecoveryState(message + (window.overlayCaptureEvidenceStale ? " Live evidence remains stale until fresh capture arrives." : window.overlayDisplayRecoveryPending ? " Recovery remains pending." : ""))
    return true
}

function focusOverlayDisplaySelectionRecovery(window, message) {
    window.djPage.overlayDisplay.forceActiveFocus()
    window.announceCaptureRecoveryState(message + (window.overlayCaptureEvidenceStale ? " Live evidence remains stale until fresh capture arrives." : window.overlayDisplayRecoveryPending ? " Recovery remains pending." : ""))
    return true
}

function focusOverlayDisplayRecoveryFailure(window, message, target) {
    window.overlayDisplayRecoveryPending = true
    window.overlayDisplaySelectionRequired = true
    window.overlayCaptureEvidenceStale = true
    return focusOverlayAvailabilityRecovery(window, message, target || window.djPage.overlayDisplay)
}

function focusOverlaySizeRecovery(window, message) {
    window.djPage.overlaySize.forceActiveFocus()
    window.announceCaptureRecoveryState(message + (window.overlayCaptureEvidenceStale ? " Live evidence remains stale until fresh capture arrives." : window.overlayDisplayRecoveryPending ? " Recovery remains pending." : ""))
    return true
}

function handleOverlayClickThroughButtonAction(window, requestedClickThrough) {
    if (!window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        focusOverlayAvailabilityRecovery(window, "Overlay interaction mode is unavailable until the native overlay and a destination display are ready.", window.djPage.clickThroughToggle)
        return false
    }
    const applied = window.overlayBridge.setClickThrough(requestedClickThrough)
    window.djPage.clickThroughToggle.checked = window.overlayBridge.clickThrough
    if (!applied || window.djPage.clickThroughToggle.checked !== requestedClickThrough) {
        window.overlayCaptureEvidenceStale = true
        window.announceCaptureRecoveryState("DJ overlay click-through could not be " + (requestedClickThrough ? "enabled" : "disabled") + "; keep the control window available and try again. Live evidence remains stale until fresh capture arrives.")
    } else {
        window.overlaySettingsRevision += 1
        window.overlayLaunchFallbackActive = false
        window.overlayDisplayRecoveryPending = false
        window.announceCaptureRecoveryState(requestedClickThrough ? "DJ overlay click-through enabled; press Escape or use Unlock overlay to restore interaction." : "DJ overlay interaction restored; keyboard and pointer input are available.")
    }
    window.djPage.clickThroughCompatibility.forceActiveFocus()
    return applied && window.djPage.clickThroughToggle.checked === requestedClickThrough
}

function handleOverlayClickThroughShortcutAction(window) {
    if (!window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        focusOverlayAvailabilityRecovery(window, "Overlay interaction shortcut is unavailable until the native overlay and a destination display are ready.", window.djPage.clickThroughToggle)
        return false
    }
    const requested = !window.overlayBridge.clickThrough
    if (!requested)
        return unlockOverlayAndRestoreFocus(window)
    return handleOverlayClickThroughButtonAction(window, true)
}

function handleOverlayRetryShortcutAction(window) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    return handleOverlayRetryButtonAction(window)
}

function handleOverlayRetryAction(window) {
    if (window.overlayRecoveryPausedByUser) {
        focusOverlayRecoveryPauseState(window, "Overlay recovery is paused; Resume recovery before retrying.", window.djPage.resumeOverlayRecovery)
        return false
    }
    const restored = showOverlayAndHideControls(window)
    if (!restored)
        window.djPage.retryOverlay.forceActiveFocus()
    return restored
}

function handleOverlayRetryButtonAction(window) {
    if (window.overlayRecoveryPausedByUser) {
        focusOverlayRecoveryPauseState(window, "Overlay recovery is paused; Resume recovery before retrying.", window.djPage.resumeOverlayRecovery)
        return false
    }
    window.overlayRecoveryAttemptCount += 1
    if (window.overlayDisplaySelectionRequired || !window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        focusOverlayDisplayRecoveryFailure(window, "Overlay retry is unavailable until the native overlay and a destination display are ready.", window.djPage.overlayDisplay)
        return false
    }
    window.overlayRecoveryPausedByUser = false
    window.announceCaptureRecoveryState("DJ overlay retry requested (attempt " + window.overlayRecoveryAttemptCount + "); control window remains visible until the overlay is restored. Live evidence remains stale until fresh capture arrives.")
    const retried = showOverlayAndHideControls(window)
    window.djPage.overlayDisplay.forceActiveFocus()
    return retried
}

function handleOverlayShowButtonAction(window) {
    if (window.overlayDisplaySelectionRequired || !window.overlayBridge || window.overlayBridge.screenNames.length === 0) {
        focusOverlayDisplayRecoveryFailure(window, "Choose an available display before showing the overlay.", window.djPage.overlayDisplay)
        return false
    }
    window.announceCaptureRecoveryState("DJ overlay launch requested on the selected display; restoring persisted settings." + (window.overlayCaptureEvidenceStale ? " Live evidence remains stale until fresh capture arrives." : ""))
    return handleOverlayShowAction(window)
}

function handleOverlayShowAction(window) {
    if (window.overlayDisplaySelectionRequired || !window.overlayBridge || window.overlayBridge.screenNames.length === 0) {
        focusOverlayDisplayRecoveryFailure(window, "Choose an available display before showing the overlay.", window.djPage.overlayDisplay)
        return false
    }
    const restored = showOverlayAndHideControls(window)
    if (!restored) {
        window.overlayCaptureEvidenceStale = true
        window.djPage.retryOverlay.forceActiveFocus()
    }
    return restored
}

function focusOverlayDisplayShortcut(window) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    if (!window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        focusOverlayDisplayRecoveryFailure(window, "Display selection is unavailable until the native overlay and a destination display are ready.", window.djPage.overlayDisplay)
        return false
    }
    window.djPage.overlayDisplay.forceActiveFocus()
    window.announceCaptureRecoveryState((window.overlayDisplaySelectionRequired
        ? "Overlay display selection required; choose an available display."
        : "Overlay display selector focused.") + (window.overlayCaptureEvidenceStale ? " Live evidence remains stale until fresh capture arrives." : ""))
    return true
}

function focusOverlayRetryShortcut(window) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    if (!window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        focusOverlayAvailabilityRecovery(window, "Retry overlay control is unavailable until the native overlay and a destination display are ready.", window.djPage.retryOverlay)
        return false
    }
    window.djPage.retryOverlay.forceActiveFocus()
    window.announceCaptureRecoveryState("Retry overlay control focused." + (window.overlayCaptureEvidenceStale ? " Live evidence remains stale until fresh capture arrives." : ""))
    return true
}

function handleOverlayResumeShortcut(window) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    return handleOverlayResumeRecoveryAction(window)
}

function handleOverlayResumeRecoveryAction(window) {
    if (!window.overlayRecoveryPausedByUser) {
        focusOverlayRecoveryPauseState(window, "Overlay recovery is no longer paused; no resume request was sent.", window.djPage.retryOverlay)
        return false
    }
    window.overlayRecoveryPausedByUser = false
    window.overlayRecoveryAttemptCount = 1
    window.announceCaptureRecoveryState("DJ overlay recovery resumed (attempt 1); control window remains visible until the overlay is restored. Live evidence remains stale until fresh capture arrives.")
    const resumed = showOverlayAndHideControls(window)
    window.djPage.overlayDisplay.forceActiveFocus()
    return resumed
}

function handleOverlayClearSafeModeShortcut(window) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    return handleOverlayClearSafeModeAction(window)
}

function handleOverlayClearSafeModeAction(window) {
    if (window.overlayRecoveryAttemptCount < window.overlayRecoveryAttemptLimit) {
        focusOverlayRecoveryPauseState(window, "Overlay safe mode is not active; Retry overlay remains available when the display is ready.", window.djPage.retryOverlay)
        return false
    }
    resetOverlayRecoveryAttempts(window)
    window.announceCaptureRecoveryState("Overlay safe mode cleared; Retry overlay is available and focused. " + (window.overlayCaptureEvidenceStale ? "Live evidence remains stale until fresh capture arrives." : ""))
    window.djPage.retryOverlay.forceActiveFocus()
    return true
}

function handleOverlayStopShortcut(window) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    return handleOverlayStopRecoveryAction(window)
}

function handleOverlayStopRecoveryAction(window) {
    if (window.overlayRecoveryPausedByUser) {
        focusOverlayRecoveryPauseState(window, "Overlay recovery is already paused; Resume recovery remains available.", window.djPage.resumeOverlayRecovery)
        return false
    }
    stopOverlayRecoveryAttempts(window)
    window.announceCaptureRecoveryState("Overlay recovery paused; Resume recovery is available. Live evidence remains stale until fresh capture arrives.")
    window.djPage.resumeOverlayRecovery.forceActiveFocus()
    return true
}

function handleOverlayHideToggleShortcut(window) {
    return window.overlayHiddenByUser ? handleOverlayRestoreButtonAction(window) : handleOverlayHideAction(window)
}

function handleOverlayRestoreButtonAction(window) {
    if (window.overlayDisplaySelectionRequired || !window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        focusOverlayDisplayRecoveryFailure(window, "Choose an available display before restoring the overlay.", window.djPage.overlayDisplay)
        return false
    }
    window.announceCaptureRecoveryState("Restoring the user-hidden DJ overlay; persisted settings will be reapplied." + (window.overlayCaptureEvidenceStale ? " Live evidence remains stale until fresh capture arrives." : ""))
    return handleOverlayShowAction(window)
}

function handleOverlayHideAction(window) {
    if (window.overlayHiddenByUser) {
        focusOverlayHiddenState(window, "Overlay is already hidden by user choice; Restore overlay remains available.", window.djPage.showOverlay)
        return false
    }
    if (!window.overlayBridge || !window.overlayBridge.available || window.overlayBridge.screenNames.length === 0) {
        focusOverlayAvailabilityRecovery(window, "Overlay hide is unavailable because the native overlay or destination display is not available; control-window fallback remains active.", window.djPage.showOverlay)
        return false
    }
    return hideOverlayAndRestoreControls(window)
}

function recoverOverlayAfterDisplayChange(window) {
    if (window.overlayScreenRecoveryInFlight)
        return false
    if (!window.overlayBridge || !window.overlayBridge.available
            || window.overlayBridge.screenNames.length === 0) {
        window.overlayDisplayRecoveryPending = true
        window.overlayDisplaySelectionRequired = true
        window.overlayLaunchFallbackActive = true
        return false
    }
    window.overlayScreenRecoveryInFlight = true
    try {
        const savedNameIndex = window.overlayPreferredDisplayName !== ""
            ? window.overlayBridge.screenNames.indexOf(window.overlayPreferredDisplayName) : -1
        const savedIndex = savedNameIndex >= 0 ? savedNameIndex : window.overlayPreferredScreenIndex
        if (savedIndex < 0 || savedIndex >= window.overlayBridge.screenNames.length) {
            window.overlayDisplayRecoveryPending = true
            window.overlayDisplaySelectionRequired = true
            window.overlayLaunchFallbackActive = true
            window.overlayCaptureEvidenceStale = true
            window.announceCaptureRecoveryState("Overlay display selection is stale; choose an available display before restoring the overlay. Live evidence is stale until fresh capture arrives.")
            window.djPage.overlayDisplay.forceActiveFocus()
            return false
        }
        if (!window.overlayBridge.moveToScreen(savedIndex)
                || !restoreOverlayVisualStateFromBridge(window)) {
            window.overlayDisplayRecoveryPending = true
            window.overlayDisplaySelectionRequired = true
            window.overlayLaunchFallbackActive = true
            window.overlayCaptureEvidenceStale = true
            window.announceCaptureRecoveryState("DJ overlay display restored, but persisted visual state could not be reapplied. Live evidence is stale until fresh capture arrives.")
            window.djPage.overlayDisplay.forceActiveFocus()
            return false
        }
        window.overlayPreferredScreenIndex = savedIndex
        window.overlayPreferredDisplayName = window.overlayBridge.screenNames[savedIndex]
        window.overlaySettingsRevision += 1
        window.overlayLaunchFallbackActive = false
        window.overlayWasVisibleBeforeAvailabilityLoss = false
        window.overlayDisplaySelectionRequired = false
        if (window.overlayDisplayRecoveryPending) {
            window.overlayDisplayRecoveryPending = false
            if (window.overlayHiddenByUser) {
                const hiddenGeometry = window.overlayBridge.geometry
                const hiddenGeometrySummary = hiddenGeometry && hiddenGeometry.width > 0 && hiddenGeometry.height > 0
                    ? " at position " + hiddenGeometry.x + ", " + hiddenGeometry.y + ", size " + hiddenGeometry.width + " by " + hiddenGeometry.height + " pixels" : ""
                focusOverlayRestoredState(window, "DJ overlay display recovered" + hiddenGeometrySummary + "; it remains hidden by user request. Use Restore overlay when ready.", window.djPage.restoreOverlay)
                return true
            }
            if (!window.overlayBridge.showOverlay()) {
                window.overlayDisplayRecoveryPending = true
                window.overlayDisplaySelectionRequired = true
                window.overlayLaunchFallbackActive = true
                restoreOverlayFallbackControls(window, "DJ overlay could not be restored after display recovery; choose another display or retry.")
                return false
            }
            const recoveredDisplay = window.overlayPreferredDisplayName !== ""
                ? window.overlayPreferredDisplayName : "the saved display"
            const recoveredGeometry = window.overlayBridge.geometry
            const geometrySummary = recoveredGeometry && recoveredGeometry.width > 0 && recoveredGeometry.height > 0
                ? ", position " + recoveredGeometry.x + ", " + recoveredGeometry.y + ", size " + recoveredGeometry.width + " by " + recoveredGeometry.height + " pixels" : ""
            window.announceCaptureRecoveryState("DJ overlay recovered on " + recoveredDisplay + " with persisted visual settings" + geometrySummary + ", including " + Math.round(window.overlayBridge.opacity * 100) + " percent opacity.")
        }
        return true
    } finally {
        window.overlayScreenRecoveryInFlight = false
    }
}

function forgetUnavailableOverlayDisplay(window) {
    window.overlayPreferredDisplayName = ""
    window.overlayPreferredScreenIndex = -1
    window.overlaySettingsRevision += 1
    focusOverlayDisplayRecoveryFailure(window, "Saved overlay display cleared; choose an available display to restore monitoring.", window.djPage.overlayDisplay)
}

function persistOverlayDisplaySelection(window, index, name) {
    if (!window.overlayBridge || index < 0 || index >= window.overlayBridge.screenNames.length) {
        window.overlayPreferredScreenIndex = -1
        window.overlayPreferredDisplayName = ""
        focusOverlayDisplayRecoveryFailure(window, "Overlay display selection could not be persisted; choose an available display before restoring monitoring.", window.djPage.overlayDisplay)
        return false
    }
    if (!window.overlayBridge.moveToScreen(index)) {
        focusOverlayDisplayRecoveryFailure(window, "Overlay display selection could not be applied; control-window fallback remains active.", window.djPage.overlayDisplay)
        return false
    }
    if (!restoreOverlayVisualStateFromBridge(window)) {
        focusOverlayDisplayRecoveryFailure(window, "Overlay display selected, but persisted visual state could not be reapplied.", window.djPage.overlayDisplay)
        return false
    }
    if (!syncOverlaySettingsStateFromBridge(window)) {
        focusOverlayDisplayRecoveryFailure(window, "Overlay display selected, but settings synchronization failed; choose or reconnect a display.", window.djPage.overlayDisplay)
        return false
    }
    if (!restoreOverlayVisualStateFromBridge(window)) {
        markOverlayRecoveryStale(window, "Overlay display selected, but persisted visual state could not be reapplied.")
        window.overlayDisplaySelectionRequired = true
        window.overlayLaunchFallbackActive = true
        window.show()
        window.raise()
        window.requestActivate()
        window.djPage.overlayDisplay.forceActiveFocus()
        return false
    }
    window.overlayPreferredScreenIndex = index
    window.overlayPreferredDisplayName = window.overlayBridge.displayName !== ""
        ? window.overlayBridge.displayName : name
    window.overlaySettingsRevision += 1
    window.overlayLaunchFallbackActive = false
    window.overlayWasVisibleBeforeAvailabilityLoss = false
    window.overlayDisplaySelectionRequired = false
    window.overlayDisplayRecoveryPending = false
    focusOverlayRestoredState(window, "DJ overlay display selection persisted for " + name + "; Show, Restore, and Reapply actions are enabled.", window.djPage.overlaySettingsRetentionReviewAction)
    return true
}

function hideOverlayAndRestoreControls(window) {
    window.overlayWasVisibleBeforeAvailabilityLoss = false
    window.overlayDisplayRecoveryPending = false
    window.overlayHiddenByUser = true
    const hidden = !window.overlayBridge || window.overlayBridge.hideOverlay()
    window.overlayHiddenByUser = hidden
    if (!hidden) {
        window.overlayLaunchFallbackActive = true
        window.overlayDisplayRecoveryPending = true
    }
    const message = hidden
        ? (window.overlayBridge ? "DJ overlay hidden; output monitoring remains available in the control window." : "DJ overlay bridge unavailable; control window restored as the fallback.")
        : "DJ overlay could not be hidden; control-window fallback remains active."
    focusOverlayHiddenState(window, message, window.djPage.restoreOverlay)
}

function focusOverlayRecoveryPauseState(window, message, target) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    window.announceCaptureRecoveryState(message + " " + (window.overlayCaptureEvidenceStale ? "Live evidence is stale until fresh capture arrives." : "Live evidence is current."))
    if (target)
        target.forceActiveFocus()
    return target !== null && target !== undefined
}

function resetOverlayRecoveryAttempts(window) {
    window.overlayRecoveryAttemptCount = 0
    window.overlayRecoveryPausedByUser = false
    focusOverlayRecoveryPauseState(window, "DJ overlay safe mode cleared; retry is available when a display is ready.", window.djPage.retryOverlay)
}

function stopOverlayRecoveryAttempts(window) {
    window.overlayRecoveryAttemptCount = 0
    window.overlayRecoveryPausedByUser = true
    window.overlayCaptureEvidenceStale = true
    focusOverlayRecoveryPauseState(window, "DJ overlay recovery paused; monitoring continues and retry can be started again from this page.", window.djPage.resumeOverlayRecovery)
}

function focusOverlayPulseStatus(window) {
    window.navigation.currentIndex = 1
    window.show()
    window.raise()
    window.requestActivate()
    window.djOverlay.overlayPulseStatus.forceActiveFocus()
    window.announceCaptureRecoveryState("Overlay beat pulse status focused. " + window.overlayPulseAnnouncement)
}

function focusOverlayNoDisplayRecovery(window) {
    window.overlayDisplayRecoveryPending = true
    window.overlayDisplaySelectionRequired = true
    window.overlayCaptureEvidenceStale = true
    return focusOverlayAvailabilityRecovery(window, "DJ overlay recovered without a display; overlay actions remain disabled until a display is selected.", window.djPage.overlayDisplay)
}

function handleOverlayInteractionStateChanged(window) {
    window.overlaySettingsRevision += 1
    if (!window.overlayBridge)
        return
    window.overlayCaptureEvidenceStale = true
    window.announceCaptureRecoveryState(window.overlayBridge.clickThrough
        ? "DJ overlay is click-through; unlock it to restore keyboard and pointer interaction. Live evidence is stale until fresh capture arrives."
        : "DJ overlay interaction restored; keyboard and pointer input are available. Live evidence remains stale until fresh capture arrives.")
    if (window.overlayBridge.clickThrough)
        window.unlockOverlay.forceActiveFocus()
    else
        window.overlayInteractionMode.forceActiveFocus()
}

function handleOverlayOpacityChanged(window) {
    if (!window.overlayBridge)
        return
    if (window.overlayOpacityEditInFlight
            && Math.abs(Number(window.overlayBridge.opacity) - window.overlayPendingOpacity) < 0.001) {
        window.overlayOpacityEditInFlight = false
        window.overlayPendingOpacity = -1
    } else if (!window.overlayOpacityEditInFlight) {
        window.overlaySettingsRevision += 1
        window.djPage.overlayOpacityControl.forceActiveFocus()
    }
    window.overlayCaptureEvidenceStale = true
    window.announceCaptureRecoveryState("DJ overlay opacity set to " + Math.round(window.overlayBridge.opacity * 100) + " percent. Live evidence remains stale until fresh capture arrives.")
}

function handleOverlaySizeChangeResult(window, resized, nextIndex) {
    if (resized) {
        window.overlayPreferredSizeIndex = nextIndex
        window.overlaySettingsRevision += 1
        window.announceCaptureRecoveryState("DJ overlay size set to " + ["Compact", "Medium", "Large"][nextIndex] + ".")
    } else {
        window.overlayCaptureEvidenceStale = true
        syncOverlaySettingsStateFromBridge(window)
        window.announceCaptureRecoveryState("DJ overlay size could not be changed; persisted size remains active. Live evidence remains stale until fresh capture arrives.")
    }
    window.djPage.overlaySize.forceActiveFocus()
}

function handleOverlayGeometryRecovery(window) {
    window.overlayCaptureEvidenceStale = true
    if (!window.overlayRecoveryPausedByUser)
        recoverOverlayAfterDisplayChange(window)
    else
        window.announceCaptureRecoveryState("DJ overlay geometry restored; recovery remains paused until Resume recovery is chosen. Live evidence remains stale until fresh capture arrives.")
    if (window.overlayRecoveryPausedByUser)
        window.djPage.resumeOverlayRecovery.forceActiveFocus()
    else
        window.djPage.retryOverlay.forceActiveFocus()
}

function focusOverlayDisplayLoss(window) {
    window.overlayDisplayRecoveryPending = true
    window.overlayDisplaySelectionRequired = true
    window.overlayCaptureEvidenceStale = true
    return focusOverlayAvailabilityRecovery(window, "DJ overlay display disappeared; overlay actions disabled and controls restored until a display is available.", window.djPage.overlayDisplay)
}

function announceOverlayGeometryState(window) {
    const geometry = window.overlayBridge ? window.overlayBridge.geometry : null
    if (!geometry || !isFinite(geometry.x) || !isFinite(geometry.y)
            || !isFinite(geometry.width) || !isFinite(geometry.height)
            || geometry.width <= 0 || geometry.height <= 0) {
        focusOverlayGeometrySyncFailure(window)
        return false
    }
    if (window.liveBridge && window.liveBridge.status !== "Stopped")
        window.overlayCaptureEvidenceStale = true
    window.announceCaptureRecoveryState("DJ overlay geometry restored at " + geometry.width + " by " + geometry.height + " pixels." + (window.overlayCaptureEvidenceStale ? " Live evidence remains stale until fresh capture arrives." : ""))
    return true
}

function focusOverlayGeometrySyncFailure(window) {
    window.overlayDisplayRecoveryPending = true
    window.overlayDisplaySelectionRequired = true
    window.overlayCaptureEvidenceStale = true
    return focusOverlayAvailabilityRecovery(window, "Overlay geometry changed, but retained settings could not be synchronized; choose a display before retrying.", window.djPage.overlayDisplay)
}

function focusOverlayDisplaySelectionRequired(window) {
    window.overlayDisplaySelectionRequired = true
    window.overlayDisplayRecoveryPending = true
    window.overlayCaptureEvidenceStale = true
    return focusOverlayAvailabilityRecovery(window, "DJ overlay display restored; choose a display to re-enable overlay actions and resume monitoring.", window.djPage.overlayDisplay)
}
