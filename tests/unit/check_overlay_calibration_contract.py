"""Verify the GUI overlay calibration transaction remains wired in QML."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
required = [
    'objectName: "overlayCalibrationButton"',
    'objectName: "overlayCalibrationDialog"',
    'objectName: "overlayCalibrationPreview"',
    'objectName: "overlayCalibrationCancel"',
    'objectName: "overlayCalibrationSave"',
    'function rollbackOverlayCalibration()',
    'function saveOverlayCalibration()',
    'sequence: "Ctrl+Alt+Shift+Enter"',
    'moveToScreen(currentIndex)',
    'setOpacity(value)',
    'setClickThrough(checked)',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("missing overlay calibration markers: " + ", ".join(missing))
print("overlay calibration contract: verified")
