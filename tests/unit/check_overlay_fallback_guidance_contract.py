"""Source contract for actionable overlay fallback guidance."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    start = QML.index('objectName: "overlayFallbackState"')
    source = QML[start:start + 500]
    assert "Retry overlay" in source
    assert "Accessible.value: text" in source
    assert "Accessible.role: Accessible.Status" in source
    print("overlay fallback guidance contract: verified")

if __name__ == "__main__":
    main()
