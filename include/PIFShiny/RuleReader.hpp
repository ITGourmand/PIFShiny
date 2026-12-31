#pragma once

#include "PIFShiny/Rule.hpp"

#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace PIFShiny {

// The text is not written like SHINY_ZONES.rb. The message says where, and what is missing there.
struct RuleError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// A Pokemon that has the colors of another one: UNOWN_5: :UNOWN,
struct SameColors {
    std::string pokemon;
    std::string otherPokemon;

    bool operator==(const SameColors&) const = default;
};

struct RulesOfAFile {
    std::vector<Rule> rules;
    std::vector<SameColors> sameColors;
};

// Reads every table of SHINY_ZONES.rb or of SHINY_ZONES_NOT_YET_IN_THE_GAME.rb. The Ruby code around the tables is
// skipped. Throws RuleError.
[[nodiscard]] RulesOfAFile readRules(std::string_view file);

// Reads one rule alone: CHARIZARD: { ... }, and throws RuleError.
[[nodiscard]] Rule readRule(std::string_view text);

// Reads one color alone: #EE8329, and throws RuleError.
[[nodiscard]] Levels readColor(std::string_view text);

}
