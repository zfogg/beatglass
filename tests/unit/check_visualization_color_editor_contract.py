"""Verify GUI visualization color controls remain connected to persisted preferences."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml


qml = read_desktop_qml()
required = [
    'objectName: "visualizationColorsLabel"',
    'objectName: "visualizationColorControls"',
    'objectName: "lowVisualizationColor"',
    'objectName: "midVisualizationColor"',
    'objectName: "highVisualizationColor"',
    'lowColorDialog.open()',
    'midColorDialog.open()',
    'highColorDialog.open()',
    'visualizationBandColor(ratio)',
    'function resetAppearancePreferences()',
    'window.themePreferencesBridge.reset()',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("missing visualization color markers: " + ", ".join(missing))
print("visualization color editor contract: verified")
