"""Verify persisted analysis queue progress is surfaced through bridge and QML."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
header = (root / "src/desktop/storage_recovery_bridge.hpp").read_text(encoding="utf-8")
source = (root / "src/desktop/storage_recovery_bridge.cpp").read_text(encoding="utf-8")
qml = read_desktop_qml(root)
required = [
    "Q_PROPERTY(qulonglong analysisFrames",
    "void analysisProgress(qulonglong frames);",
    "handle_->frames()",
    "analysisFrames_ = frames; emit analysisProgressChanged();",
    'objectName: "persistedAnalysisProgress"',
    '"Persisted analysis progress: " + storageRecovery.analysisFrames',
]
missing = [marker for marker in required if marker not in header + source + qml]
if missing:
    raise SystemExit("Missing persisted queue progress markers: " + ", ".join(missing))
print(f"Persisted queue progress contract verified ({len(required)} checks)")
