"""Contract checks that the cache mode field rejects undocumented modes."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    start = QML.index('objectName: "analysisCacheMode"')
    block = QML[start:QML.index("\n", start)]
    assert "RegularExpressionValidator" in block
    assert "/^(offline|live)$/" in block
    assert 'invalid; use offline or live' in block

if __name__ == "__main__":
    main()
