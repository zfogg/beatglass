"""Verify starting and reacquiring live states announce next actions."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    assert "Output monitoring is starting" in QML
    assert "first accepted visualization snapshot" in QML
    assert "Output monitoring is reacquiring" in QML
    assert "previous visualization selection was cleared" in QML
    print("Live reacquire announcement contract verified (4 checks)")

if __name__ == "__main__":
    main()
