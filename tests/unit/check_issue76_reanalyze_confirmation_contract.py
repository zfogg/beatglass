"""Executable contract for confirming cache reanalysis."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "reanalyzeInvalidatedCache"')
block = qml[start:start + 2600]
for marker in ("reanalyzeCacheDialog.open()", 'objectName: "reanalyzeCacheDialog"', "storageRecovery.reanalyze(", "source audio file is not changed"):
    assert marker in block or marker in qml, marker
print("Issue #76 reanalysis confirmation contract verified")
