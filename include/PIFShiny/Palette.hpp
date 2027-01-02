#pragma once

#include "PIFShiny/LentZone.hpp"
#include "PIFShiny/Rule.hpp"
#include "PIFShiny/Zone.hpp"

#include <span>
#include <vector>

namespace PIFShiny {

// The colors of a Pokemon: its zones, and those that it lends to its fusions.
class Palette {
public:
    explicit Palette(const Rule& rule);
    // A triple fusion has the colors of its three Pokemon.
    explicit Palette(std::span<const Rule> rules);

    [[nodiscard]] const std::vector<Zone>& zones() const { return everyZone; }
    [[nodiscard]] const std::vector<LentZone>& lentZones() const { return everyLentZone; }

    [[nodiscard]] bool owns(const Zone& zone) const;
    // A Pokemon lends the shades of its large zones.
    [[nodiscard]] bool lendsAShadeOf(const Zone& zone) const;

    bool operator==(const Palette&) const = default;

private:
    void addTheZonesOf(const Rule& rule);
    void addTheLentZonesOf(const Rule& rule);
    [[nodiscard]] Zone zoneOf(const Shade& lentShade) const;

    std::vector<Zone> everyZone;
    std::vector<LentZone> everyLentZone;
};

}
