"""Contract checks that cache actions accept only documented cache modes."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def main() -> None:
    assert "analysisCacheIdentityReady" in QML
    assert '(cacheMode.text === "offline" || cacheMode.text === "live")' in QML
    for object_name in ("lookupAnalysisCache", "invalidateAnalysisCache", "reanalyzeInvalidatedCache"):
        start = QML.index(f'objectName: "{object_name}"')
        block = QML[start:start + 600]
        assert "window.analysisCacheIdentityReady" in block, object_name

if __name__ == "__main__":
    main()
