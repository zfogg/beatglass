"""Verify keyboard recovery guidance remains visible for click-through overlay."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "overlayKeyboardRecoveryStatus"')
    block = QML[start:start + 1100]
    for marker in ("press Escape to unlock overlay", "Ctrl+Alt+U", "overlay controls are interactive", "Accessible.role: Accessible.Status"):
        assert marker in block, marker
    print("Overlay keyboard recovery contract verified (4 checks)")

if __name__ == "__main__":
    main()
