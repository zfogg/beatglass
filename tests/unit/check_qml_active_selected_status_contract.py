from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

text = read_desktop_qml()
for marker in ('storageRecovery.status === "Retryable run is active"', 'storageRecovery.selectedRunId !== ""', 'discard remains unavailable until it reaches a terminal state'):
    if marker not in text:
        raise SystemExit(f"missing active selected status marker: {marker}")
print("QML active selected recovery status contract verified")
