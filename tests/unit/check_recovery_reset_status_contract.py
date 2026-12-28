from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
header = (root / "src/desktop/analysis_job_bridge.hpp").read_text(encoding="utf-8")
source = (root / "src/desktop/analysis_job_bridge.cpp").read_text(encoding="utf-8")
qml = read_desktop_qml(root)
required = [
    'Q_PROPERTY(QString recoveryStatus READ recoveryStatus NOTIFY statusChanged)',
    'recoveryStatus_ = QStringLiteral("Single analysis recovery discarded")',
    'recoveryStatus_ = QStringLiteral("Batch analysis recovery discarded")',
    'objectName: "analysisRecoveryStatus"',
    'Accessible.role: Accessible.Status',
]
missing = [marker for marker in required if marker not in header + source + qml]
if missing:
    raise SystemExit("Missing recovery reset status markers: " + ", ".join(missing))
print(f"Recovery reset status contract verified ({len(required)} checks)")
