from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

text = read_desktop_qml()
for marker in ('storageRecovery.analysisStatus !== "Analysis complete"', 'selected analysis is complete; no persisted retry record can be discarded'):
    if marker not in text:
        raise SystemExit(f"missing terminal control state marker: {marker}")
print("QML terminal control state contract verified")
