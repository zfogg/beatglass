"""Source contract for appearance and settings status accessibility."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    for name in ("appearanceState", "settingsStatus"):
        start = QML.index(f'objectName: "{name}"')
        source = QML[start:QML.find("\n                        }", start)]
        assert "Accessible.value:" in source, name
        assert "Accessible.role: Accessible.Status" in source, name
    assert 'Accessible.name: "Appearance guidance"' in QML
    assert 'Accessible.role: Accessible.Status' in QML[QML.index('Accessible.name: "Appearance guidance"'):]
    print("appearance status accessibility contract: 3 statuses verified")

if __name__ == "__main__":
    main()
