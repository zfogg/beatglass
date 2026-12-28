"""Contract checks for keyboard focus semantics on persisted recovery selector."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml




def main() -> None:
    source = read_desktop_qml()
    required = [
        'objectName: "persistedRecoveryRuns"',
        'activeFocusOnTab: true',
        'Accessible.role: Accessible.ComboBox',
        'Accessible.value: typeof storageRecovery !== "undefined" ? storageRecovery.selectedRunId : ""',
        'storageRecovery.selectRun(currentText)',
        'persistedRecoveryRuns.forceActiveFocus()',
        'window.announceVisualizationRecovery("Selected persisted recovery run " + currentText',
    ]
    missing = [marker for marker in required if marker not in source]
    if missing:
        raise AssertionError("missing persisted recovery selector focus markers: " + ", ".join(missing))
    print(f"persisted recovery selector focus contract: {len(required)} checks passed")


if __name__ == "__main__":
    main()
