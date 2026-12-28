"""Verify FFT bins are selectable with pointer and keyboard interaction."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('property int selectedSpectrumBin')
    block = QML[start:start + 15000]
    for marker in ("selectedSpectrumBin = Math.max", "selectedSpectrumBin = Math.min", "Math.floor(mouse.x * visualizationCanvas.renderedSpectrum.length /", "selected bin"):
        assert marker in block, marker
    print("Selectable spectrum contract verified (4 checks)")

if __name__ == "__main__":
    main()
