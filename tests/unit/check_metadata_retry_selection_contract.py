from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
if qml.count("metadataRetryPending = false") < 2:
    raise SystemExit("Metadata retry cooldown must reset on source selection and clear")
print("metadata retry selection contract verified")
