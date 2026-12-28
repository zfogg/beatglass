"""Executable contract preventing duplicate single-file analysis submissions."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "analyzeSelectedAudio"')
block = qml[start:start + 1400]
for marker in ('status !== "Queued"', 'status !== "Running"', "already active"):
    assert marker in block, marker
print("Issue #76 single-analysis duplicate guard contract verified")
