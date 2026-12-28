"""Executable contract for queueing bounded recursive analysis."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
header = (root / "src/desktop/analysis_job_bridge.hpp").read_text(encoding="utf-8")
source = (root / "src/desktop/analysis_job_bridge.cpp").read_text(encoding="utf-8")
assert 'objectName: "analyzeRecursiveResults"' in qml
assert "submitSelectedFiles(paths)" in qml
assert "submitSelectedFiles" in header
assert "submitBatch(std::move(operations))" in source
assert "fingerprint_file" in source
print("Issue #76 recursive batch queue contract verified")
