from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

text = read_desktop_qml()
for marker in ("discard requested for", "status will report if active work prevents removal", "discardPersistedRecoveryButton.forceActiveFocus()"):
    if marker not in text:
        raise SystemExit(f"missing active discard feedback marker: {marker}")
print("QML active-discard feedback contract verified")
