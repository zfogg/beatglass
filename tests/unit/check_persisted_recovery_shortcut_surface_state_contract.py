"""Contract checks for persisted recovery shortcut surface-state guards."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml




def main() -> None:
    source = read_desktop_qml()
    required = [
        'objectName: "persistedRecoveryRetryShortcut"',
        'objectName: "persistedRecoveryDiscardShortcut"',
        'persistedRecoveryRuns.enabled',
        'storageRecovery.selectedRunId !== ""',
        'storageRecovery.analysisRetryable',
        'retryPersistedRecovery.forceActiveFocus()',
        'discardPersistedRecoveryButton.forceActiveFocus()',
    ]
    if source.count('&& persistedRecoveryRuns.enabled') < 2:
        raise AssertionError("retry and discard shortcuts must both require an enabled recovery surface")
    missing = [marker for marker in required if marker not in source]
    if missing:
        raise AssertionError("missing persisted recovery shortcut surface-state markers: " + ", ".join(missing))
    print(f"persisted recovery shortcut surface-state contract: {len(required)} checks passed")


if __name__ == "__main__":
    main()
