"""Source contract for output endpoint recovery status accessibility."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def block(name: str) -> str:
    start = QML.index(f'objectName: "{name}"')
    return QML[start:QML.find("\n                            }", start)]

def main() -> None:
    for name in ("endpointStatus", "endpointRecoveryGuidance", "selectedEndpointStatus", "permissionGuidance"):
        source = block(name)
        assert "Accessible.value:" in source, name
        assert "Accessible.role: Accessible.Status" in source, name
    print("endpoint status accessibility contract: 4 statuses verified")

if __name__ == "__main__":
    main()
