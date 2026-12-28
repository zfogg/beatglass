"""Verify the summary review action describes pending versus ready recovery."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlaySettingsSummaryReviewAction"',
    'Accessible.description: "Focus the consolidated overlay settings summary for display, size, opacity, and recovery state; "',
    'window.overlayDisplayRecoveryPending ? "recovery is pending; " : "recovery is ready; "',
    '"current settings revision " + window.overlaySettingsRevision',
    'ToolTip.text: Accessible.description',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing summary review description markers: " + ", ".join(missing))
print(f"Overlay summary review description-state contract verified ({len(required)} checks)")
