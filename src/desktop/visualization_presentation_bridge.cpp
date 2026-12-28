#include "visualization_presentation_bridge.hpp"
#include "beatglass/core/telemetry.hpp"
#include <utility>
bool VisualizationPresentationBridge::apply(std::uint64_t generation, std::uint64_t revision, const beatglass::VisualizationFrame& frame) noexcept {
  beatglass::telemetry::SpanScope span(beatglass::telemetry::OperationId::overlay_update);
  span.set_attribute("beatglass.viz.generation", static_cast<std::int64_t>(generation));
  span.set_attribute("beatglass.viz.revision", static_cast<std::int64_t>(revision));
  if (!presentation_.accept(generation, revision, frame)) {
    span.set_outcome(beatglass::telemetry::Outcome::deferred);
    return false;
  }
  QVariantList waveform, spectrum;
  waveform.reserve(static_cast<qsizetype>(frame.waveform_size));
  for (unsigned i = 0; i < frame.waveform_size; ++i) {
    QVariantList pair;
    pair.reserve(2);
    pair.push_back(frame.minimum[i]);
    pair.push_back(frame.maximum[i]);
    waveform.push_back(std::move(pair));
  }
  spectrum.reserve(static_cast<qsizetype>(frame.spectrum_size));
  for (float value : frame.magnitude) spectrum.push_back(value);
  waveform_ = std::move(waveform); spectrum_ = std::move(spectrum); emit changed(); return true;
}
void VisualizationPresentationBridge::clear() noexcept { presentation_.clear(); waveform_.clear(); spectrum_.clear(); emit changed(); }
