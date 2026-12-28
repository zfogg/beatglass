"""Verify recursive catalog selection focuses analysis."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'Selected recursive audio source ' in QML
    assert 'analyzeSelectedAudio.forceActiveFocus()' in QML
    print("Issue #76 recursive selection analysis focus contract verified (2 checks)")
if __name__ == "__main__": main()
