from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

text = read_desktop_qml()
for marker in ('storageRecovery.status !== "Storage closed"', 'storageRecovery.status.indexOf("Storage error:") !== 0'):
    if text.count(marker) < 2:
        raise SystemExit(f"storage transition guard must gate retry and discard: {marker}")
print("QML storage transition control contract verified")
