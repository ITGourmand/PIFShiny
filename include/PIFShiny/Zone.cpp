#include "PIFShiny/Zone.hpp"

#include <algorithm>
#include <utility>

namespace PIFShiny {

Color Shade::shinyColorOf(const Color& color) const
{
    return shiny.withLightness(shiny.lightness + color.lightness - usual.lightness);
}

Zone::Zone(std::vector<Shade> itsShades)
    : everyShade(std::move(itsShades))
{
}

double Zone::distanceTo(const Color& color) const
{
    return closestShadeTo(color).usual.distanceTo(color);
}

Color Zone::shinyColorOf(const Color& color) const
{
    const Shade& shade = closestShadeTo(color);
    return shade.usual == shade.shiny ? color : shade.shinyColorOf(color);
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
