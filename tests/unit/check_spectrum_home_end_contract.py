"""Verify Home/End navigate the bounded FFT bin selection."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('Keys.onHomePressed: { if (viewMode === "spectrum")')
    block = QML[start:start + 1000]
    assert 'if (viewMode === "spectrum") selectedSpectrumBin = 0' in block
    assert 'if (viewMode === "spectrum") selectedSpectrumBin = Math.max(0, renderedSpectrum.length - 1)' in block
    print("Spectrum Home/End contract verified (2 checks)")

if __name__ == "__main__":
    main()
