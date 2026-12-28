from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

qml = read_desktop_qml()
start = qml.index('objectName: "retryOverlay"')
block = qml[start:start + 3200]
assert 'DJ overlay retry requested' in block
assert 'window.showOverlayAndHideControls()' in block
assert 'overlayDisplayStatus.forceActiveFocus()' in block
assert 'Accessible.role: Accessible.Button' in block
assert 'Select an output display' in block
availability = qml[qml.index('function onAvailableChanged()'):qml.index('function onAvailableChanged()') + 1800]
assert 'retryOverlay.forceActiveFocus()' in availability
assert 'Keep keyboard recovery actionable' in availability
qml_tests = Path('tests/qml/tst_navigation.qml').read_text(encoding='utf-8')
assert 'test_validVisualRestoreIsDirectlyTestable' in qml_tests
assert '42 percent opacity' in qml_tests
docs = Path('docs/issue-76-visual-implementation-audit.md').read_text(encoding='utf-8')
assert 'valid persisted visual-state restore path' in docs
assert 'function handleOverlayWindowClosing' in qml
assert 'window.handleOverlayWindowClosing(close)' in qml
assert 'test_overlayCloseHandlerIsDirectlyContractTestable' in qml_tests
assert 'test_displayLossReactivatesControlWindowFallback' in qml_tests
assert 'test_pausedDisplayRecoveryRestoresControlWindowActivation' in qml_tests
assert 'test_overlayAvailabilityLossRestoresKeyboardFocusToRetry' in qml_tests
assert 'test_hideFailureRestoresFocusToOverlayRecoveryControl' in qml_tests
print('Overlay native retry focus contract verified (17 checks)')
