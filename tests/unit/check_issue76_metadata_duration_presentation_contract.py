"""Executable contract for presenting decoded track metadata in details."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "selectedAudioDuration"')
block = qml[start:start + 700]
for marker in ("metadataStatus.indexOf", "Metadata: ", "Duration: unknown"):
    assert marker in block, marker
print("Issue #76 metadata duration presentation contract verified")
