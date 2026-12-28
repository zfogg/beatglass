"""Verify the recursive batch action shows its result count."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()
def main() -> None:
    assert 'text: "Analyze first files (" + window.recursiveAudioResultCount + ")"' in QML
    print("Issue #76 recursive batch count label contract verified")
if __name__ == "__main__": main()
