"""Source contract for storage transition and persisted outcome statuses."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

ROOT = Path(__file__).resolve().parents[2]
QML = read_desktop_qml(ROOT)

def block(name: str) -> str:
    start = QML.index(f'objectName: "{name}"')
    end = QML.find("\n                            }", start)
    return QML[start:end]

def main() -> None:
    for name, dependency in (("storageTransitionStatus", "storageRecovery.status"), ("analysisRetryOutcome", "retryableRunIds"), ("analysisStaleState", "analysisStatus")):
        source = block(name)
        for marker in ("Accessible.value:", "Accessible.role: Accessible.Status", dependency):
            assert marker in source, f"{name} missing {marker!r}"
    print("storage transition accessibility contract: 3 statuses verified")

if __name__ == "__main__":
    main()
