from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

text = read_desktop_qml()
for marker in ('storageRecovery.analysisStatus === "Analysis complete"', 'storageRecovery.analysisStatus === "Analysis cancelled"', 'persisted recovery remains retryable'):
    if marker not in text:
        raise SystemExit(f"missing terminal recovery UX marker: {marker}")
print("QML terminal recovery status contract verified")
