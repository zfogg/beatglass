"""Verify persisted retry selection is gated by explicit retryable state."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from _qml_source import read_desktop_qml

root = Path(__file__).resolve().parents[2]
qml = read_desktop_qml(root)
bridge = (root / "src/desktop/storage_recovery_bridge.hpp").read_text(encoding="utf-8")
source = (root / "src/desktop/storage_recovery_bridge.cpp").read_text(encoding="utf-8")
required = [
    'objectName: "retryPersistedRecovery"',
    'storageRecovery.selectedRunId !== "" && storageRecovery.analysisRetryable',
    "Q_PROPERTY(bool analysisRetryable",
    "retrySelectedRun()",
    "retryableRunIds",
    "dedicated QThread",
]
missing = [marker for marker in required if marker not in qml + bridge + (root / "docs/library-recovery-bridge-contract.md").read_text(encoding="utf-8")]
if missing:
    raise SystemExit("Missing persisted retry action markers: " + ", ".join(missing))
if "Retry rejected: no persisted run selected" not in source:
    raise SystemExit("Retry without selection must report a rejection")
if "Discard rejected: no persisted run selected" not in source:
    raise SystemExit("Discard without selection must report a rejection")
if "Discard rejected: no persisted runs selected" not in source:
    raise SystemExit("Batch discard without selection must report a rejection")
if "Discarding persisted recovery" not in source:
    raise SystemExit("Batch discard must publish a transition status")
if "Retrying persisted recovery" not in source:
    raise SystemExit("Persisted retry must publish a transition status")
if "analysisResult_.clear()" not in source[source.index("void StorageRecoveryBridge::retrySelectedRun"):]:
    raise SystemExit("Persisted retry must clear stale result before requeue")
retry_source = source[source.index("void StorageRecoveryBridge::retrySelectedRun"):]
if "analysisError_.clear()" not in retry_source or "analysisRetryable_ = false" not in retry_source:
    raise SystemExit("Persisted retry must clear stale recovery state")
if source.count("Discarding persisted recovery") < 2:
    raise SystemExit("Single and batch discard must publish a transition status")
discard_source = source[source.index("void StorageRecoveryBridge::discardSelectedRun"):]
if "analysisResult_.clear()" not in discard_source:
    raise SystemExit("Persisted discard must clear stale result")
batch_discard = source[source.index("void StorageRecoveryBridge::discardRuns"):source.index("void StorageRecoveryBridge::discardSelectedRun")]
if "analysisResult_.clear()" not in batch_discard:
    raise SystemExit("Batch persisted discard must clear stale result")
if "analysisRetryable_ = false" not in batch_discard:
    raise SystemExit("Batch persisted discard must clear stale recovery state")
if "Refreshing persisted recovery" not in source:
    raise SystemExit("Recovery refresh must publish a transition status")
if "Retryable run discarded" not in source or "retryable recovery runs discarded" not in source or 'analysisStatus_ = QStringLiteral("Analysis idle")' not in source:
    raise SystemExit("Batch discard completion must return analysis state to idle")
if "Persisted recovery refreshed" not in source:
    raise SystemExit("Recovery refresh must publish completion status")
if "Persisted recovery selected" not in source:
    raise SystemExit("Recovery selection must publish a lifecycle status")
if "Discard rejected: retryable run is active" not in source:
    raise SystemExit("Active retryable jobs must reject destructive discard explicitly")
if "Persisted recovery selection cleared" not in source:
    raise SystemExit("Recovery selection clearing must publish a lifecycle status")
print(f"Persisted retry action contract verified ({len(required)} checks)")
if "Q_DISABLE_COPY(StorageRecoveryBridge)" not in bridge:
    raise SystemExit("Thread-owning recovery bridge must not be copyable")
if "Q_PROPERTY(bool storageConfigured READ storageConfigured NOTIFY databasePathChanged)" not in bridge or "bool storageConfigured() const" not in bridge:
    raise SystemExit("Recovery bridge must expose configured-storage state")
if "Q_PROPERTY(bool storageOpen READ storageOpen NOTIFY storageStateChanged)" not in bridge or "bool storageOpen() const" not in bridge:
    raise SystemExit("Recovery bridge must expose open-storage state")
if "Q_PROPERTY(bool storageTransitionPending READ storageTransitionPending NOTIFY storageStateChanged)" not in bridge:
    raise SystemExit("Recovery bridge must expose storage transition state")
if "Q_PROPERTY(bool recoveryAvailable READ recoveryAvailable NOTIFY retryableRunsChanged)" not in bridge or "bool recoveryAvailable() const" not in bridge:
    raise SystemExit("Recovery bridge must expose persisted recovery availability")
if "storageRecovery.recoveryAvailable" not in qml:
    raise SystemExit("Recovery UI must consume the availability property")
if 'storageRecovery.recoveryAvailable ? "Analysis recovery available' not in qml:
    raise SystemExit("Recovery guidance must consume the availability property")
if 'visible: typeof storageRecovery !== "undefined" && storageRecovery.recoveryAvailable' not in qml:
    raise SystemExit("Recovery outcome status must consume the availability property")
if 'visible && storageRecovery.recoveryAvailable ? "Recovery status and "' not in qml:
    raise SystemExit("Recovery details must consume the availability property")
if 'enabled: visible && !window.storageReopenPending && storageRecovery.recoveryAvailable' not in qml:
    raise SystemExit("Retry control must consume the availability property")
if "storageTransitionPending_" not in bridge or "storageTransitionPending_ = true" not in source:
    raise SystemExit("Open-state API must distinguish transition failures")
if "const auto normalized = path.trimmed()" not in source:
    raise SystemExit("Database paths must be normalized before configuration")
if "if (!databasePath_.isEmpty()) close();" not in source:
    raise SystemExit("Clearing database path must close the previous storage")
if "Storage already open" not in source:
    raise SystemExit("Repeated open must be rejected explicitly")
if "Storage already closed" not in source:
    raise SystemExit("Repeated close must be rejected explicitly")
if "Storage transition already in progress" not in source:
    raise SystemExit("Open/close must reject overlapping transitions")
if "if (storageTransitionPending_) { status_ = QStringLiteral(\"Storage transition already in progress\")" not in source:
    raise SystemExit("Path changes must reject overlapping transitions")
if "if (!retryableRunIds_.isEmpty() || !retryableRunDetails_.isEmpty())" not in source:
    raise SystemExit("Storage lifecycle resets must clear persisted recovery details with run ids")
if 'if (!storageOpen_) { status_ = QStringLiteral("Storage error: storage is not open")' not in source:
    raise SystemExit("Recovery refresh must reject closed storage before queueing worker work")
if 'Cache lookup rejected: storage is not open' not in source or 'Cache invalidation rejected: storage is not open' not in source:
    raise SystemExit("Cache operations must reject closed storage before queueing worker work")
if 'Cache lookup rejected: content identity is required' not in source or 'Cache invalidation rejected: content identity is required' not in source:
    raise SystemExit("Cache operations must reject empty content identities")
if 'complete cache identity is required' not in source:
    raise SystemExit("Cache operations must reject incomplete identities")
if 'Analysis rejected: storage is not open' not in source:
    raise SystemExit("Analysis submission must reject closed storage before queueing worker work")
if 'Analysis admission rejected: storage is not open' not in source:
    raise SystemExit("Analysis admission must reject closed storage before queueing worker work")
if 'Analysis admission rejected: complete analysis identity is required' not in source:
    raise SystemExit("Analysis admission must reject incomplete identities")
if 'cacheContent.text.trim() !== "" && cacheEngine.text.trim() !== "" && cacheConfig.text.trim() !== "" && cacheMode.acceptableInput' not in qml:
    raise SystemExit("Cache controls must require the complete identity before enabling actions")
if 'property bool analysisCacheIdentityDirty: true' not in qml or '&& !window.analysisCacheIdentityDirty' not in qml:
    raise SystemExit("Cache invalidation must be disabled after identity edits until lookup refreshes the hit")
if 'objectName: "clearAnalysisCacheIdentity"' not in qml or 'cacheContent.clear(); cacheEngine.clear(); cacheConfig.clear(); cacheMode.clear()' not in qml:
    raise SystemExit("Cache identity controls must provide a safe clear action")
if 'Analysis cache identity cleared; run Check cache' not in qml:
    raise SystemExit("Cache identity clearing must announce the next required action")
if 'window.analysisCacheIdentityReady && typeof storageRecovery !== "undefined" && storageRecovery.storageOpen === true' not in qml:
    raise SystemExit("Cache lookup must remain disabled while storage is closed")
if 'Analysis cancellation rejected: storage is not open' not in source or 'Analysis retry rejected: storage is not open' not in source:
    raise SystemExit("Analysis lifecycle actions must reject closed storage before queueing worker work")
if 'Analysis rejected: content identity is required' not in source or 'Analysis admission rejected: content identity is required' not in source:
    raise SystemExit("Analysis submission and admission must reject empty content identities")
if 'Analysis rejected: source path is required' not in source:
    raise SystemExit("Analysis submission must reject an empty source path")
if 'Analysis rejected: run identity is required' not in source:
    raise SystemExit("Analysis submission must reject an empty run identity")
if 'Analysis rejected: complete analysis identity is required' not in source:
    raise SystemExit("Analysis submission must reject incomplete analysis identity")
if 'Reanalysis rejected: storage is not open' not in source:
    raise SystemExit("Reanalysis must reject closed storage before invalidating cache")
if 'Reanalysis rejected: complete source identity is required' not in source:
    raise SystemExit("Reanalysis must reject incomplete cache identity before invalidating cache")
if 'runId.trimmed().isEmpty() || path.trimmed().isEmpty()' not in source:
    raise SystemExit("Reanalysis must require a persisted run identity")
