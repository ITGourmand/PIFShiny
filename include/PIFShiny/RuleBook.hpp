#pragma once

#include "PIFShiny/Rule.hpp"

#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace PIFShiny {

// The rules of all the Pokemon of the game.
class RuleBook {
public:
    // Takes the text of SHINY_ZONES.rb, or of both files of the game, one after the other. A Pokemon that is there twice
    // keeps its first rule. Throws RuleError.
    explicit RuleBook(std::string_view files);

    // Nothing when the book does not have this Pokemon.
    [[nodiscard]] const Rule* find(std::string_view pokemon) const;

    [[nodiscard]] std::vector<std::string> everyPokemon() const;

private:
    std::map<std::string, Rule, std::less<>> rules;
};

}
