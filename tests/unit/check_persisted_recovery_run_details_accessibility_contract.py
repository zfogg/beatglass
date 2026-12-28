"""Contract checks for persisted recovery diagnostic details accessibility."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml




def main() -> None:
    source = read_desktop_qml()
    required = [
        'objectName: "persistedRecoveryRunDetails"',
        'Accessible.name: "Persisted retryable analysis identities"',
        'Accessible.value: visible ? text : ""',
        'Accessible.description: visible && typeof storageRecovery !== "undefined" && storageRecovery.selectedRunId !== ""',
        '"Diagnostic details for selected persisted recovery run " + storageRecovery.selectedRunId',
        '"Run ID, content identity, source path, and decoder snapshot for each saved retryable analysis."',
        'storageRecovery.retryableRunDetails.join("\\n")',
    ]
    missing = [marker for marker in required if marker not in source]
    if missing:
        raise AssertionError("missing persisted recovery details accessibility markers: " + ", ".join(missing))
    print(f"persisted recovery run details accessibility contract: {len(required)} checks passed")


if __name__ == "__main__":
    main()
