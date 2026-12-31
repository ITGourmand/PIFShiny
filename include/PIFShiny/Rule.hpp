#pragma once

#include "PIFShiny/Picture.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace PIFShiny {

// What SHINY_ZONES.rb says about a Pokemon.
struct Rule {
    // A usual color and its shiny color: "#EE8329 > #837B94".
    struct Shade {
        Levels usual;
        Levels shiny;

        bool operator==(const Shade&) const = default;
    };

    // A part of the Pokemon, with all its shades: its fur, its wings, its lines... The name is only a label.
    struct Zone {
        std::string name;
        std::vector<Shade> shades;

        bool operator==(const Zone&) const = default;
    };

    std::string pokemon;
    std::vector<Zone> zones;
    std::vector<Shade> lends;

    bool operator==(const Rule&) const = default;
};

// The name of the line that is not a zone.
inline constexpr std::string_view titleOfTheLentShades = "lends";

// "#EE8329"
[[nodiscard]] std::string codeOf(Levels levels);

// The lines that SHINY_ZONES.rb holds for this rule.
[[nodiscard]] std::string textOf(const Rule& rule);

}
