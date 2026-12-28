"""Contract checks for persisted recovery failure/cancellation outcomes."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml




def main() -> None:
    source = read_desktop_qml()
    required = [
        'target: typeof storageRecovery !== "undefined" ? storageRecovery : null',
        'function onAnalysisStatusChanged()',
        'storageRecovery.selectedRunId === "" || !storageRecovery.analysisRetryable',
        'storageRecovery.analysisStatus === "Analysis failed"',
        '"Persisted recovery run " + storageRecovery.selectedRunId + " failed; retry is available."',
        'storageRecovery.analysisStatus === "Analysis cancelled"',
        '"Persisted recovery run " + storageRecovery.selectedRunId + " was canceled; retry is available."',
        'retryPersistedRecovery.forceActiveFocus()',
    ]
    missing = [marker for marker in required if marker not in source]
    if missing:
        raise AssertionError("missing persisted recovery action outcome markers: " + ", ".join(missing))
    print(f"persisted recovery action outcomes contract: {len(required)} checks passed")


if __name__ == "__main__":
    main()
