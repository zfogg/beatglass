"""Verify cache invalidation is exposed as a worker-owned Library action."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
bridge_h = (root / "src/desktop/storage_recovery_bridge.hpp").read_text(encoding="utf-8")
bridge_cpp = (root / "src/desktop/storage_recovery_bridge.cpp").read_text(encoding="utf-8")
qml = read_desktop_qml(root)
required = [
    "invalidateCached(QString content",
    'QMetaObject::invokeMethod(worker_, "invalidateCached"',
    "storage().invalidate_cached(identity)",
    'objectName: "invalidateAnalysisCache"',
    "Source files are not changed.",
]
missing = [marker for marker in required if marker not in bridge_h + bridge_cpp + qml]
if missing:
    raise SystemExit("Missing cache invalidation UI markers: " + ", ".join(missing))
print(f"Cache invalidation UI contract verified ({len(required)} checks)")
