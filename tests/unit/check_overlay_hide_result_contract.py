"""Verify overlay hide exposes a native result contract."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
header = (root / "src/desktop/platform/windows_overlay.hpp").read_text(encoding="utf-8")
if "Q_INVOKABLE bool hideOverlay();" not in header:
    raise SystemExit("Missing native hide result contract")
print("Overlay hide result contract verified (1 check)")
