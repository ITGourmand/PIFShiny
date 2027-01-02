#include "PIFShiny/LentZone.hpp"

#include "PIFShiny/LentColor.hpp"

#include <utility>

namespace PIFShiny {

LentZone::LentZone(const Shade& itsMiddleShade, Zone itsZone)
    : shadeOfTheMiddle(itsMiddleShade)
    , zone(std::move(itsZone))
{
}

// The area takes the usual colors of the zone, then their shiny colors.
void LentZone::paint(const Area& area, ShinyColors& shinyColors) const
{
    const LentColor usualColors(shadeOfTheMiddle.usual, area);
    area.paint(shinyColors, [&](const Color& color) {
        const Color usualColor = usualColors.insteadOf(color);
        return zone.closestShadeTo(usualColor).shinyColorOf(usualColor);
    });
}

}
