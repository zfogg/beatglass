"""Source contract for missing-display recovery focus and announcement."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    start = QML.index('objectName: "forgetUnavailableOverlayDisplay"')
    source = QML[start:start + 1100]
    for marker in ("activeFocusOnTab: true", "forgetUnavailableOverlayDisplay()", "Saved overlay display cleared", "overlayDisplay.forceActiveFocus()"):
        assert marker in source, marker
    print("overlay recovery focus contract: verified")

if __name__ == "__main__":
    main()
