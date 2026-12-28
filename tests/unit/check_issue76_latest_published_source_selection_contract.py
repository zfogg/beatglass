"""Executable contract for selecting the latest published batch source."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "selectLatestPublishedSource"')
block = qml[start:start + 1800]
for marker in ("batchLastSource", "selectedAudioUrl", "selectedName", "metadataBridge.inspect", "Latest published analysis source selected"):
    assert marker in block, marker
print("Issue #76 latest published source selection contract verified")
