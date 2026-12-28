from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

text = read_desktop_qml()
for marker in ('storageRecovery.analysisStatus !== "Analysis queued"', 'storageRecovery.analysisStatus !== "Analysis running"', 'discard is unavailable until terminal resolution'):
    if marker not in text:
        raise SystemExit(f"missing discard matrix marker: {marker}")
print("QML recovery discard matrix contract verified")
