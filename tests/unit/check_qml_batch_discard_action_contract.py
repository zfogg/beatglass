from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

text = read_desktop_qml()
for marker in ('objectName: "discardAllPersistedRecovery"', "storageRecovery.discardRuns(storageRecovery.retryableRunIds)", "All saved recovery runs discarded"):
    if marker not in text:
        raise SystemExit(f"missing QML batch discard marker: {marker}")
print("QML batch discard action contract verified")
