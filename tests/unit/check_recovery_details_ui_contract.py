"""Contract check for rendering persisted retry identity in recovery UI."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
bridge = (root / "src/desktop/storage_recovery_bridge.hpp").read_text(encoding="utf-8")
required = ["retryableRunDetails", 'objectName: "persistedRecoveryRunDetails"', "Discard saved run", "discardSelectedRun"]
missing = [marker for marker in required if marker not in qml + bridge]
if missing:
    raise SystemExit("Missing recovery details UI markers: " + ", ".join(missing))
print(f"Recovery details UI contract verified ({len(required)} checks)")
