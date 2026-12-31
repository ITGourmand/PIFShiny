#pragma once

#include "PIFShiny/Rule.hpp"
#include "PIFShiny/Zone.hpp"

#include <span>
#include <vector>

namespace PIFShiny {

// The colors of a Pokemon: its zones, and the shades that it lends to its fusions.
class Palette {
public:
    explicit Palette(const Rule& rule);
    // A triple fusion has the colors of its three Pokemon.
    explicit Palette(std::span<const Rule> rules);

    [[nodiscard]] const std::vector<Zone>& zones() const { return everyZone; }
    [[nodiscard]] const std::vector<Shade>& lentShades() const { return everyLentShade; }

    [[nodiscard]] bool owns(const Zone& zone) const;
    // A Pokemon lends the shades of its large zones.
    [[nodiscard]] bool lendsAShadeOf(const Zone& zone) const;

    bool operator==(const Palette&) const = default;

private:
    void add(const Rule& rule);

    std::vector<Zone> everyZone;
    std::vector<Shade> everyLentShade;
};

}
