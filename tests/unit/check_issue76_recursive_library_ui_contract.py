"""Executable contract for the Library recursive-folder action."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
for marker in ('objectName: "addFolderRecursively"', "libraryCatalogBridge.browseRecursive", "recursiveCatalogRows", "recursiveCatalogActive"):
    assert marker in qml, marker
print("Issue #76 recursive library UI contract verified")
