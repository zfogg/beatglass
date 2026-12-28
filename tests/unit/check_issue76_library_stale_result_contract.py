"""Verify selected-source changes cannot present stale analysis results."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(ROOT)
required = [
    "property bool analysisResultMatchesSelection",
    'analysisJobBridge.sourcePath === selectedAudioUrl.toLocalFile()',
    "prior analysis presentation is stale",
    'visible: window.analysisResultMatchesSelection && window.analysisJobBridge.result !== ""',
    'visible: window.analysisResultMatchesSelection && typeof storageRecovery !== "undefined" && storageRecovery.analysisResult !== ""',
    "Prior analysis result hidden because the selected source changed",
    'objectName: "retryAnalysis"',
    'retryAnalysis.forceActiveFocus()',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise AssertionError("missing stale-result contract markers: " + ", ".join(missing))
print(f"Library stale-result contract: {len(required)} checks passed")
