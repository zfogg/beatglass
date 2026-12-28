#pragma once

#include "beatglass/core/musical_intelligence.hpp"
#include <optional>
#include <string>
#include <string_view>

namespace beatglass {

/** Serialize a TrackAnalysisResult into a compact, deterministic JSON string for SQLite caching and CLI output.
 * Pure value conversion; performs no filesystem I/O and never throws on valid inputs.
 */
std::string serialize_track_analysis_json(const TrackAnalysisResult& result);

/** Deserialize a JSON string produced by serialize_track_analysis_json().
 * Fails closed and returns std::nullopt on malformed JSON, unsupported schema versions,
 * or non-finite numeric fields.
 */
std::optional<TrackAnalysisResult> deserialize_track_analysis_json(std::string_view json);

} // namespace beatglass
