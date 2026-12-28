"""Verify overlay estimate attribution exposes source readiness."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "overlayEstimateAttribution"',
    'Accessible.value: text + (window.overlayDisplayRecoveryPending ? "; recovery pending; source retained" : "; source ready")',
    '"Estimate source: selected system output · combined mix"',
    'The selected combined-output source is retained while recovery is pending.',
    'ToolTip.text: visible ? Accessible.description : "Overlay estimate source"',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing overlay attribution state markers: " + ", ".join(missing))
print(f"Overlay attribution state contract verified ({len(required)} checks)")
