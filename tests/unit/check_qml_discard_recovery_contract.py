from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "discardAnalysis"',
    'objectName: "discardAnalysisBatch"',
    'id: discardAnalysisDialog',
    'id: discardAnalysisBatchDialog',
    'standardButtons: Dialog.Ok | Dialog.Cancel',
    'window.analysisJobBridge.discard()',
    'window.analysisJobBridge.discardBatch()',
    'Confirmation is required.',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing QML discard recovery markers: " + ", ".join(missing))
for name in ("discardAnalysis", "discardAnalysisBatch"):
    if qml.count(f'objectName: "{name}"') != 1:
        raise SystemExit(f"Expected exactly one {name} control")
print(f"QML discard recovery contract verified ({len(required)} checks)")
