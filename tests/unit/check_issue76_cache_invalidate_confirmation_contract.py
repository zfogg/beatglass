"""Executable contract for safe cache invalidation confirmation."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "invalidateAnalysisCache"')
block = qml[start:start + 4000]
for marker in ("invalidateCacheDialog.open()", 'objectName: "invalidateCacheDialog"', "invalidateCached(cacheContent.text"):
    assert marker in block, marker
assert "source audio file is not changed" in qml
print("Issue #76 cache invalidation confirmation contract verified")
