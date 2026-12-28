"""Verify summary review action names recovery readiness."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlaySettingsSummaryReviewAction"',
    'Accessible.name: text + ", " + (window.overlayDisplayRecoveryPending ? "recovery pending" : "ready")',
    'Accessible.value: (window.overlayDisplayRecoveryPending ? "recovery pending" : "available") + "; settings revision " + window.overlaySettingsRevision',
    'text: "Review overlay summary"',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing summary action name markers: " + ", ".join(missing))
print(f"Overlay summary action name contract verified ({len(required)} checks)")
