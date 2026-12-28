"""Verify PageUp/PageDown move bounded FFT selection by useful steps."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index("Keys.onPageUpPressed")
    block = QML[start:start + 1000]
    assert 'if (viewMode === "spectrum") selectedSpectrumBin = Math.max(0' in block
    assert 'selectedSpectrumBin) - 10' in block
    assert 'selectedSpectrumBin) + 10' in block
    print("Spectrum Page navigation contract verified (3 checks)")

if __name__ == "__main__":
    main()
