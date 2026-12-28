"""Verify FFT peak data is derived from bounded rendered spectrum values."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index("readonly property int spectrumPeakIndex")
    block = QML[start:start + 900]
    assert "renderedSpectrum.length" in block
    assert "isFinite(magnitude)" in block
    assert "peak bin" in QML
    print("FFT peak accessibility contract verified (3 checks)")

if __name__ == "__main__":
    main()
