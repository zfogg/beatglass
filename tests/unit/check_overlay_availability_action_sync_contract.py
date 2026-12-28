"""Executable contract for overlay availability/action recovery synchronization."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)


def require(fragment: str) -> None:
    assert fragment in QML, f"missing contract fragment: {fragment}"


def main() -> None:
    require('function onAvailableChanged()')
    require('window.overlayDisplayRecoveryPending = true')
    require('window.syncOverlaySettingsStateFromBridge()')
    require('window.overlayBridge.screenNames.length === 0')
    require('window.overlayDisplaySelectionRequired = true')
    require('DJ overlay recovered; choose a display to re-enable overlay actions.')
    require('window.overlayDisplayRecoveryPending = false')
    require('DJ overlay recovered; Show, Restore, and Reapply actions are available.')
    print("Overlay availability action sync contract verified (8 checks)")


if __name__ == "__main__":
    main()
