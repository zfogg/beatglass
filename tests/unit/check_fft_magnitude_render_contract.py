"""Verify FFT rendering clamps invalid negative magnitudes."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index("var spec = renderedSpectrum")
    block = QML[start:start + 1800]
    assert "const magnitude = Math.max(0, spec[k])" in block
    assert "magnitude * height * 2" in block
    print("FFT magnitude render contract verified (2 checks)")

if __name__ == "__main__":
    main()
