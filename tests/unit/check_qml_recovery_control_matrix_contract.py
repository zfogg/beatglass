from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

text = read_desktop_qml()
for marker in ('storageRecovery.analysisStatus !== "Analysis queued"', 'storageRecovery.analysisStatus !== "Analysis running"', 'retry is unavailable until it reaches a terminal state'):
    if marker not in text:
        raise SystemExit(f"missing recovery control matrix marker: {marker}")
print("QML recovery control matrix contract verified")
