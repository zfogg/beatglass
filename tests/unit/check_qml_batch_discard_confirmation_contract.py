from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

text = read_desktop_qml()
for marker in ('objectName: "discardAllRecoveryDialog"', "standardButtons: Dialog.Ok | Dialog.Cancel", "onAccepted: { storageRecovery.discardRuns(storageRecovery.retryableRunIds)", "onRejected: discardAllPersistedRecovery.forceActiveFocus()"):
    if marker not in text:
        raise SystemExit(f"missing batch discard confirmation marker: {marker}")
print("QML batch discard confirmation contract verified")
