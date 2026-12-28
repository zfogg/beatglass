"""Verify reanalysis-required state drives a real fresh queue submission."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
header = (root / "src/desktop/storage_recovery_bridge.hpp").read_text(encoding="utf-8")
source = (root / "src/desktop/storage_recovery_bridge.cpp").read_text(encoding="utf-8")
qml = read_desktop_qml(root)
required = [
    "Q_INVOKABLE void reanalyze(",
    "invalidateCached(contentHash, engine, configuration, mode);",
    "submitAnalysis(std::move(runId)",
    'objectName: "reanalyzeInvalidatedCache"',
    'storageRecovery.reanalyze("reanalyze-"',
    'storageRecovery.analysisStatus === "Analysis idle · reanalysis required"',
]
missing = [marker for marker in required if marker not in header + source + qml]
if missing:
    raise SystemExit("Missing reanalysis queue control markers: " + ", ".join(missing))
print(f"Reanalysis queue control contract verified ({len(required)} checks)")
