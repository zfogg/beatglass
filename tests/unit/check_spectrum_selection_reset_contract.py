"""Verify FFT bin selection is cleared on capture/result invalidation."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    assert "visualizationCanvas.selectedSpectrumBin = -1" in QML
    start = QML.index("Connections { target: typeof visualizationPresentation")
    assert "selectedSpectrumBin = -1" in QML[start:start + 500]
    print("Spectrum selection reset contract verified (2 checks)")

if __name__ == "__main__":
    main()
