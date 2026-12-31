#pragma once

#include "PIFShiny/Color.hpp"

#include <vector>

namespace PIFShiny {

// A usual color of a Pokemon and its shiny color.
struct Shade {
    Color usual;
    Color shiny;

    [[nodiscard]] bool changes() const { return !usual.looksLike(shiny); }
    bool operator==(const Shade&) const = default;
};

// A part of a Pokemon, with all its shades: its fur, its wings, its belly...
class Zone {
public:
    // It takes one shade at least.
    explicit Zone(std::vector<Shade> itsShades);

    [[nodiscard]] const std::vector<Shade>& shades() const { return everyShade; }

    [[nodiscard]] double distanceTo(const Color& color) const;
    [[nodiscard]] Color shinyColorOf(const Color& color) const;
    [[nodiscard]] bool changesTheColor(const Color& color) const;
    [[nodiscard]] bool changes() const;

    bool operator==(const Zone&) const = default;

private:
    [[nodiscard]] const Shade& closestShadeTo(const Color& color) const;

    std::vector<Shade> everyShade;
};

}
