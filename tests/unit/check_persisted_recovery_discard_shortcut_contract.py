"""Contract checks for the safe keyboard entry point to persisted discard."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml




def main() -> None:
    source = read_desktop_qml()
    required = [
        'objectName: "persistedRecoveryDiscardShortcut"',
        'sequence: "Ctrl+Shift+D"',
        'storageRecovery.selectedRunId !== ""',
        'discardPersistedRecoveryButton.forceActiveFocus()',
        'window.announceVisualizationRecovery("Persisted recovery discard focused; press Enter to review the confirmation dialog.")',
        'id: discardPersistedRecoveryButton',
        'onClicked: discardRecoveryDialog.open()',
        'onAccepted: { window.overlayPersistedDiagnosticDismissed = true; storageRecovery.discardSelectedRun()',
    ]
    missing = [marker for marker in required if marker not in source]
    if missing:
        raise AssertionError("missing persisted recovery discard shortcut markers: " + ", ".join(missing))
    print(f"persisted recovery discard shortcut contract: {len(required)} checks passed")


if __name__ == "__main__":
    main()
