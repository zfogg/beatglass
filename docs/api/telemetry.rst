Telemetry
=========

Beatglass OpenTelemetry instrumentation is backed by ``zfogg/gotel`` when
configured with ``-DBEATGLASS_ENABLE_TELEMETRY=ON`` and compiles to zero-cost
no-ops otherwise. Real-time audio capture callbacks never invoke telemetry APIs
directly; consumer, worker, and UI threads record bounded metrics, spans, and
correlated logs.

.. cpp:autodoc:: include/beatglass/core/telemetry.hpp
