#pragma once

#include "PIFShiny/Area.hpp"
#include "PIFShiny/Color.hpp"
#include "PIFShiny/Drawing.hpp"
#include "PIFShiny/Zone.hpp"

namespace PIFShiny {

// A zone that the shiny half lends to an area of the other half: its fur, its wings, its belly...
// Its middle shade becomes the middle color of the area. Its dark shades go to the shadows, and its light shades to the lights.
class LentZone {
public:
    LentZone(const Shade& itsMiddleShade, Zone itsZone);

    [[nodiscard]] const Shade& middleShade() const { return shadeOfTheMiddle; }

    void paint(const Area& area, ShinyColors& shinyColors) const;

    bool operator==(const LentZone&) const = default;

private:
    Shade shadeOfTheMiddle;
    Zone zone;
};

}
