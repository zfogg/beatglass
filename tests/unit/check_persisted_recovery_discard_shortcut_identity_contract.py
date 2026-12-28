"""Contract checks for selected identity in keyboard discard shortcut feedback."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml




def main() -> None:
    source = read_desktop_qml()
    required = [
        'objectName: "persistedRecoveryDiscardShortcut"',
        'sequence: "Ctrl+Shift+D"',
        'const runId = storageRecovery.selectedRunId',
        'discardPersistedRecoveryButton.forceActiveFocus()',
        'window.announceVisualizationRecovery("Persisted recovery discard focused for " + runId + "; press Enter to review the confirmation dialog.")',
        'storageRecovery.selectedRunId !== ""',
        'context: Qt.ApplicationShortcut',
    ]
    missing = [marker for marker in required if marker not in source]
    if missing:
        raise AssertionError("missing persisted recovery discard shortcut identity markers: " + ", ".join(missing))
    print(f"persisted recovery discard shortcut identity contract: {len(required)} checks passed")


if __name__ == "__main__":
    main()
