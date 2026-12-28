#include "beatglass/core/harmony.hpp"
#include <algorithm>
#include <array>
#include <cctype>

namespace beatglass {
namespace {

constexpr std::array<const char*, 12> kSharpNames = {
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
constexpr std::array<const char*, 12> kFlatNames = {
    "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};

// Preferred enharmonic spelling per pitch class for major and minor keys.
constexpr std::array<bool, 12> kMajorUseFlats = {
    false, true, false, true, false, false, false, false, true, false, true, false};
constexpr std::array<bool, 12> kMinorUseFlats = {
    false, false, false, true, false, false, false, false, false, false, true, false};

// Camelot wheel numbers (1..12) indexed by pitch class (0=C .. 11=B).
// Major (B ring): C=8B, Db=3B, D=10B, Eb=5B, E=12B, F=7B, F#=2B, G=9B, Ab=4B, A=11B, Bb=6B, B=1B
constexpr std::array<int, 12> kMajorCamelotNumber = {8, 3, 10, 5, 12, 7, 2, 9, 4, 11, 6, 1};
// Minor (A ring): C=5A, C#=12A, D=7A, Eb=2A, E=9A, F=4A, F#=11A, G=6A, G#=1A, A=8A, Bb=3A, B=10A
constexpr std::array<int, 12> kMinorCamelotNumber = {5, 12, 7, 2, 9, 4, 11, 6, 1, 8, 3, 10};

int camelot_number(std::uint8_t pc, MusicalMode mode) noexcept {
  const std::size_t idx = static_cast<std::size_t>(pc % 12);
  return mode == MusicalMode::major ? kMajorCamelotNumber[idx] : kMinorCamelotNumber[idx];
}

std::string trim_copy(std::string_view input) {
  std::size_t begin = 0;
  std::size_t end = input.size();
  while (begin < end && std::isspace(static_cast<unsigned char>(input[begin]))) ++begin;
  while (end > begin && std::isspace(static_cast<unsigned char>(input[end - 1]))) --end;
  return std::string(input.substr(begin, end - begin));
}

} // namespace

std::string pitch_class_name(std::uint8_t pitch_class, bool prefer_flats) {
  const std::size_t idx = static_cast<std::size_t>(pitch_class % 12);
  return prefer_flats ? kFlatNames[idx] : kSharpNames[idx];
}

std::string camelot_code(std::uint8_t pitch_class, MusicalMode mode) {
  return std::to_string(camelot_number(pitch_class, mode)) + (mode == MusicalMode::major ? "B" : "A");
}

MusicalKey make_musical_key(std::uint8_t pitch_class, MusicalMode mode) {
  const std::uint8_t pc = static_cast<std::uint8_t>(pitch_class % 12);
  const bool flats = mode == MusicalMode::major ? kMajorUseFlats[pc] : kMinorUseFlats[pc];
  const std::string root = pitch_class_name(pc, flats);
  MusicalKey key;
  key.pitch_class = pc;
  key.mode = mode;
  key.label = root + (mode == MusicalMode::major ? " major" : " minor");
  key.short_label = root + (mode == MusicalMode::major ? "" : "m");
  key.camelot = camelot_code(pc, mode);
  return key;
}

std::optional<MusicalKey> parse_musical_key(std::string_view raw) {
  const std::string text = trim_copy(raw);
  if (text.empty() || text == "-" || text == "\xe2\x80\x94" || text == "Unknown" || text == "unknown") {
    return std::nullopt;
  }

  // Strip optional trailing " · 8A" or "(8A)" suffix if present.
  std::string primary = text;
  if (const auto dot = primary.find(" \xc2\xb7 "); dot != std::string::npos) {
    primary = trim_copy(std::string_view(primary).substr(0, dot));
  }
  if (const auto paren = primary.find('('); paren != std::string::npos) {
    primary = trim_copy(std::string_view(primary).substr(0, paren));
  }
  if (primary.empty()) return std::nullopt;

  // Check Camelot notation first: "1A".."12B".
  if (primary.size() >= 2 && primary.size() <= 3 && std::isdigit(static_cast<unsigned char>(primary[0]))) {
    const char ring = static_cast<char>(std::toupper(static_cast<unsigned char>(primary.back())));
    if (ring == 'A' || ring == 'B') {
      bool digits_ok = true;
      int num = 0;
      for (std::size_t i = 0; i + 1 < primary.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(primary[i]))) {
          digits_ok = false;
          break;
        }
        num = num * 10 + (primary[i] - '0');
      }
      if (digits_ok && num >= 1 && num <= 12) {
        const MusicalMode mode = (ring == 'A') ? MusicalMode::minor : MusicalMode::major;
        const auto& table = (mode == MusicalMode::major) ? kMajorCamelotNumber : kMinorCamelotNumber;
        for (std::uint8_t pc = 0; pc < 12; ++pc) {
          if (table[pc] == num) return make_musical_key(pc, mode);
        }
      }
    }
  }

  // Parse note name: [A-G][#|b|♯|♭]? followed by optional mode ("m", "min", "minor", "maj", "major").
  const char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(primary[0])));
  int base_pc = -1;
  switch (letter) {
    case 'C': base_pc = 0; break;
    case 'D': base_pc = 2; break;
    case 'E': base_pc = 4; break;
    case 'F': base_pc = 5; break;
    case 'G': base_pc = 7; break;
    case 'A': base_pc = 9; break;
    case 'B': base_pc = 11; break;
    default: return std::nullopt;
  }

  std::size_t pos = 1;
  if (pos < primary.size()) {
    if (primary[pos] == '#') {
      base_pc = (base_pc + 1) % 12;
      ++pos;
    } else if (primary[pos] == 'b' || primary[pos] == 'B') {
      // Disambiguate flat 'b' from mode text only when not followed by "major"/"minor" starting with space
      if (primary[pos] == 'b') {
        base_pc = (base_pc + 11) % 12;
        ++pos;
      }
    }
  }

  std::string rest = trim_copy(std::string_view(primary).substr(pos));
  std::transform(rest.begin(), rest.end(), rest.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  MusicalMode mode = MusicalMode::major;
  if (rest.empty() || rest == "maj" || rest == "major") {
    mode = MusicalMode::major;
  } else if (rest == "m" || rest == "min" || rest == "minor") {
    mode = MusicalMode::minor;
  } else {
    return std::nullopt;
  }

  return make_musical_key(static_cast<std::uint8_t>(base_pc), mode);
}

MusicalKey relative_key(const MusicalKey& key) {
  if (key.mode == MusicalMode::major) {
    return make_musical_key(static_cast<std::uint8_t>((key.pitch_class + 9) % 12), MusicalMode::minor);
  }
  return make_musical_key(static_cast<std::uint8_t>((key.pitch_class + 3) % 12), MusicalMode::major);
}

bool keys_harmonically_compatible(const MusicalKey& a, const MusicalKey& b) noexcept {
  const int na = camelot_number(a.pitch_class, a.mode);
  const int nb = camelot_number(b.pitch_class, b.mode);
  if (na == nb) return true; // Same key or relative major/minor (A <-> B)
  if (a.mode != b.mode) return false;
  const int diff = (na - nb + 12) % 12;
  return diff == 1 || diff == 11;
}

int camelot_sort_index(std::string_view key_or_camelot) noexcept {
  const auto parsed = parse_musical_key(key_or_camelot);
  if (!parsed) return 999;
  const int num = camelot_number(parsed->pitch_class, parsed->mode);
  return (num - 1) * 2 + (parsed->mode == MusicalMode::minor ? 1 : 2);
}

std::string chord_symbol(std::uint8_t root, MusicalMode quality) {
  const std::uint8_t pc = static_cast<std::uint8_t>(root % 12);
  const bool flats = quality == MusicalMode::major ? kMajorUseFlats[pc] : kMinorUseFlats[pc];
  return pitch_class_name(pc, flats) + (quality == MusicalMode::minor ? "m" : "");
}

ChordLabel make_chord_label(std::uint8_t root, MusicalMode quality) {
  const std::uint8_t pc = static_cast<std::uint8_t>(root % 12);
  return ChordLabel{pc, quality, chord_symbol(pc, quality)};
}

std::string uncertainty_label(UncertaintyLevel level) {
  switch (level) {
    case UncertaintyLevel::unknown: return "unknown";
    case UncertaintyLevel::ambiguous: return "ambiguous";
    case UncertaintyLevel::provisional: return "provisional";
    case UncertaintyLevel::confident: return "confident";
  }
  return "unknown";
}

} // namespace beatglass
