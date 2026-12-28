"""Verify live capture errors announce a concrete recovery action."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    assert 'status === "Error"' in QML
    assert "Output monitoring reported an error" in QML
    assert "retry monitoring" in QML
    assert "permission state" in QML
    print("Live error announcement contract verified (4 checks)")

if __name__ == "__main__":
    main()
