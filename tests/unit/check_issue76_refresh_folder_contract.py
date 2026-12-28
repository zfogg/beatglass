"""Executable contract for refreshing the Library folder browser."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "refreshFolder"')
block = qml[start:start + 1000]
for marker in ("files.refresh()", "window.refreshCatalog()", "Folder contents refreshed"):
    assert marker in block, marker
print("Issue #76 folder refresh contract verified")
