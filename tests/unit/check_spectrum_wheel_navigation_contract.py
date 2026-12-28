"""Verify mouse-wheel navigation moves selected FFT bins with modifiers."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index("const binStep")
    block = QML[start:start + 700]
    assert "selectedSpectrumBin" in block
    assert "Qt.ControlModifier" in block and "Qt.ShiftModifier" in block
    assert "Math.sign(wheel.angleDelta.y)" in block
    print("Spectrum wheel navigation contract verified (3 checks)")

if __name__ == "__main__":
    main()
