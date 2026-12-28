"""Verify live tracking transitions announce visualization readiness."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    block = QML
    assert 'status === "Tracking"' in block
    assert "Output monitoring is tracking" in block
    assert "accepted data arrives" in block
    print("Live tracking announcement contract verified (3 checks)")

if __name__ == "__main__":
    main()
