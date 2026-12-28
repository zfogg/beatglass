"""Verify waveform rendering bounds source PCM extrema to the visible range."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

QML = read_desktop_qml()

def main() -> None:
    start = QML.index("var wave = renderedWaveform")
    block = QML[start:start + 1300]
    assert "Math.max(-1, Math.min(1, Number(wave[i][0])))" in block
    assert "Math.max(-1, Math.min(1, Number(wave[i][1])))" in block
    print("Waveform range render contract verified (2 checks)")

if __name__ == "__main__":
    main()
