"""Source contract for keyboard-reachable overlay retry."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    start = QML.index('objectName: "retryOverlay"')
    source = QML[start:start + 1000]
    assert "activeFocusOnTab: true" in source
    assert "Accessible.role: Accessible.Button" in source
    assert "announceCaptureRecoveryState" in source
    print("retry overlay keyboard contract: verified")

if __name__ == "__main__":
    main()
