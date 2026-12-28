"""Ensure persisted retry rejection diagnostics reach the recovery UI."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
bridge = (root / "src/desktop/storage_recovery_bridge.cpp").read_text(encoding="utf-8")
required = [
    'objectName: "persistedRecoveryRejectionReason"',
    'storageRecovery.status.indexOf("Retry rejected:")',
    'RetryRejectionReason::stale_source_identity',
    'retry_rejection_message',
]
missing = [marker for marker in required if marker not in qml + bridge]
if missing:
    raise SystemExit("Missing persisted retry rejection UI markers: " + ", ".join(missing))
print(f"Persisted retry rejection UI contract verified ({len(required)} checks)")
