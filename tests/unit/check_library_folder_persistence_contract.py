from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
bridge = (Path(__file__).parents[2] / "src/desktop/library_preferences.hpp").read_text(encoding="utf-8")
for marker in ("libraryPreferences.folder", "libraryPreferences.folder = url.toString()", "Q_PROPERTY(QString folder"):
    if marker not in qml + bridge:
        raise SystemExit(f"Missing Library folder persistence marker: {marker}")
if "void clearFolder()" not in bridge or 'objectName: "clearSavedFolder"' not in qml:
    raise SystemExit("Missing explicit saved-folder clear affordance")
print("library folder persistence contract verified")
