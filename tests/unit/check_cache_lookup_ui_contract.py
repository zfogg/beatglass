from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
required = [
    'objectName: "analysisCacheLookupControls"',
    'objectName: "analysisCacheContent"',
    'objectName: "analysisCacheEngine"',
    'objectName: "analysisCacheConfig"',
    'objectName: "analysisCacheMode"',
    'objectName: "lookupAnalysisCache"',
    'objectName: "analysisCacheResult"',
    'storageRecovery.cachedResult',
    'objectName: "analysisQueueOutcome"',
    'window.analysisJobBridge.status',
    'window.analysisJobBridge.canRetry ? " · retry available"',
    'objectName: "analysisQueueProgress"',
    'window.analysisJobBridge.frames',
    'storageRecovery.findCached(cacheContent.text, cacheEngine.text, cacheConfig.text, cacheMode.text)',
    'objectName: "analysisLifecycleControls"',
    'objectName: "cancelAdmittedAnalysis"',
    'objectName: "retryAdmittedAnalysis"',
    'objectName: "analysisCompletionResult"',
    'objectName: "analysisRetryOutcome"',
    'objectName: "analysisRecoveryGuidance"',
    'Analysis recovery unavailable: check storage configuration.',
]
missing = [marker for marker in required if marker not in qml]
if missing:
    raise SystemExit("Missing cache lookup UI markers: " + ", ".join(missing))
print(f"Cache lookup UI contract verified ({len(required)} checks)")
