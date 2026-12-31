#include "PIFShiny/Zone.hpp"

#include <algorithm>
#include <utility>

namespace PIFShiny {

Zone::Zone(std::vector<Shade> itsShades)
    : everyShade(std::move(itsShades))
{
}

double Zone::distanceTo(const Color& color) const
{
    return closestShadeTo(color).usual.distanceTo(color);
}

// A color that is a little lighter than its closest shade stays a little lighter than the shiny color of this shade.
Color Zone::shinyColorOf(const Color& color) const
{
    const Shade& shade = closestShadeTo(color);
    if (shade.usual == shade.shiny) {
        return color;
    }
    return shade.shiny.withLightness(shade.shiny.lightness + color.lightness - shade.usual.lightness);
}

bool Zone::changesTheColor(const Color& color) const
{
    return !color.looksLike(shinyColorOf(color));
}

bool Zone::changes() const
{
    return std::ranges::any_of(everyShade, &Shade::changes);
}

const Shade& Zone::closestShadeTo(const Color& color) const
{
    return *std::ranges::min_element(everyShade, {}, [&](const Shade& shade) { return shade.usual.distanceTo(color); });
}

}
