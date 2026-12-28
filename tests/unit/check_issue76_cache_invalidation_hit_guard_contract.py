"""Executable contract for guarding cache invalidation to confirmed hits."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "invalidateAnalysisCache"')
block = qml[start:start + 1800]
assert "storageRecovery.cacheHit === true" in block
assert "Run Check cache and confirm a completed cache hit" in block
print("Issue #76 cache invalidation hit guard contract verified")
