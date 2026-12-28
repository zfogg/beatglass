"""Executable contract preventing duplicate recursive batch submissions."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "analyzeRecursiveResults"')
block = qml[start:start + 1200]
for marker in ('status !== "Queued"', 'status !== "Running"', "already active"):
    assert marker in block, marker
print("Issue #76 recursive batch duplicate guard contract verified")
