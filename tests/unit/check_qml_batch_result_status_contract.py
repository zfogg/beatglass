from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

text = read_desktop_qml()
for marker in ('retryable recovery runs discarded', 'storageRecovery.status.indexOf'):
    if marker not in text:
        raise SystemExit(f"missing QML batch result status marker: {marker}")
print("QML batch result status contract verified")
