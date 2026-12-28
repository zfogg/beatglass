"""Source contract for retry-native click-time admission."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    start = QML.index('objectName: "retryNativePlayback"')
    source = QML[start:start + 1000]
    assert "nativeError !== \"\"" in source
    assert "retryNative()" in source
    assert "retry is no longer available" in source
    print("retry native admission contract: verified")

if __name__ == "__main__":
    main()
