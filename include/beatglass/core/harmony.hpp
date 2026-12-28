#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace beatglass {

/** Diatonic mode for musical keys and triads. */
enum class MusicalMode : std::uint8_t { major, minor };

/** Honest uncertainty tier for tempo, key, and chord estimates.
 * Tiers reflect evidence quality and separation, not calibrated probabilities.
 */
enum class UncertaintyLevel : std::uint8_t {
  /** No usable tonal or rhythmic evidence (silence, noise, or insufficient audio). */
  unknown,
  /** Competing candidates have small separation (for example overlapping decks or relative major/minor). */
  ambiguous,
  /** Usable candidate from limited duration or moderate separation. */
  provisional,
  /** Strong, sustained candidate well separated from competing candidates. */
  confident,
};

/** Canonical musical key with standard and Camelot wheel labels. */
struct MusicalKey {
  /** Pitch class in [0, 11] where 0 = C, 1 = C#/Db, ..., 11 = B. */
  std::uint8_t pitch_class{};
  /** Major or minor mode. */
  MusicalMode mode{MusicalMode::major};
  /** Full key name (for example "A minor" or "Eb major"). */
  std::string label;
  /** Compact DJ-friendly key label (for example "Am" or "Eb"). */
  std::string short_label;
  /** Camelot wheel code (for example "8A" or "5B"). */
  std::string camelot;
};

/** Canonical major/minor triad chord label. */
struct ChordLabel {
  /** Root pitch class in [0, 11] where 0 = C. */
  std::uint8_t root{};
  /** Major or minor triad quality. */
  MusicalMode quality{MusicalMode::major};
  /** Compact chord symbol (for example "Am", "C", "F#m", "Bb"). */
  std::string symbol;
};

/** Return the canonical pitch-class name for pitch_class mod 12. */
std::string pitch_class_name(std::uint8_t pitch_class, bool prefer_flats = false);

/** Return the Camelot wheel code ("1A".."12B") for a pitch class and mode. */
std::string camelot_code(std::uint8_t pitch_class, MusicalMode mode);

/** Build a fully populated MusicalKey for pitch_class mod 12 and mode. */
MusicalKey make_musical_key(std::uint8_t pitch_class, MusicalMode mode);

/** Parse a key label ("A minor", "Am", "C major", "C", "8A", "8B", "F#m", "Bb major").
 * Returns std::nullopt when the label is empty or unrecognized.
 */
std::optional<MusicalKey> parse_musical_key(std::string_view label);

/** Return the relative major or minor key sharing the same key signature (e.g. A minor <-> C major). */
MusicalKey relative_key(const MusicalKey& key);

/** Return true when two keys are harmonically compatible on the Camelot wheel
 * (identical key, adjacent wheel number +/-1 in the same ring, or relative major/minor).
 */
bool keys_harmonically_compatible(const MusicalKey& a, const MusicalKey& b) noexcept;

/** Return a deterministic Camelot wheel sort index (1..24 for 1A, 1B, ..., 12A, 12B),
 * or 999 when the label is unknown or unparseable.
 */
int camelot_sort_index(std::string_view key_or_camelot) noexcept;

/** Return a compact chord symbol (for example "Am", "C", "F#m", "Bb"). */
std::string chord_symbol(std::uint8_t root, MusicalMode quality);

/** Build a ChordLabel for root mod 12 and triad quality. */
ChordLabel make_chord_label(std::uint8_t root, MusicalMode quality);

/** Return the lowercase wire/presentation label for an UncertaintyLevel. */
std::string uncertainty_label(UncertaintyLevel level);

} // namespace beatglass
