"""Verify selected FFT bin and magnitude are visibly and accessibly reported."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index('objectName: "visualizationSpectrumReadout"')
    block = QML[start:start + 1200]
    for marker in ("FFT bin: none selected", "magnitude", "Accessible.role: Accessible.Status", "wheel and keyboard selection update"):
        assert marker in block, marker
    print("Spectrum readout contract verified (4 checks)")

if __name__ == "__main__":
    main()
