"""Verify playback/source alignment is visible from the Library surface."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(ROOT)
required = [
    'objectName: "libraryPlaybackRecoveryStatus"',
    'window.playbackBridge.state',
    'window.playbackMatchesSelection',
    'Reopen selected playback to align the source before seeking.',
    'objectName: "reopenSelectedPlayback"',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise AssertionError("missing Library playback status markers: " + ", ".join(missing))
print(f"Library playback status contract: {len(required)} checks passed")
