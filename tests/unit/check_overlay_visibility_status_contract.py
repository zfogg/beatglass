"""Verify overlay hidden/available state and recovery guidance are visible."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "overlayVisibilityStatus"')
    block = QML[start:start + 1000]
    for marker in ("hidden by user", "Overlay visibility: available", "Restore overlay", "preserves monitoring", "Accessible.role: Accessible.Status"):
        assert marker in block, marker
    print("Overlay visibility status contract verified (5 checks)")

if __name__ == "__main__":
    main()
