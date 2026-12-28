"""Executable contract for selecting recursive Library results."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
for marker in (
    'objectName: "recursiveResultsFrame"',
    'objectName: "browserFrame"\n                    Layout.fillWidth: true; Layout.fillHeight: true\n                    visible: !window.recursiveCatalogActive',
    'window.metadataBridge.inspect(window.selectedAudioUrl)',
    'Select this audio file for metadata and analysis',
):
    assert marker in qml, marker
print("Issue #76 recursive result selection contract verified")
