"""Verify returning from recursive results clears stale catalog diagnostics."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'window.catalogDiagnostic = ""' in QML
    print("Issue #76 recursive return diagnostic contract verified")
if __name__ == "__main__": main()
