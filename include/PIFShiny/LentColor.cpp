#include "PIFShiny/LentColor.hpp"

#include <algorithm>

namespace PIFShiny {

namespace {

constexpr double black = 0;
constexpr double white = 1;
constexpr double leastContrast = 0.3;    // the lights keep at least 30% of their contrast, even when the color that it takes is white
constexpr double leastHeight = 0.01;     // nothing can be divided by 0

}

LentColor::LentColor(const Color& itsColor, const Area& area)
    : lentColor(itsColor)
    , oldMiddle(area.middleColor().lightness)
{
    // A lighter middle would not leave enough room for the lights under white.
    const double heightOfTheLights = std::max(area.lightColor().lightness - oldMiddle, leastHeight);
    const double highestMiddle = white - heightOfTheLights * leastContrast;
    newMiddle = std::min(lentColor.lightness, highestMiddle);

    // They keep their whole contrast, or less if there is not enough room under white and above black.
    contrastOfTheLights = std::min((white - newMiddle) / heightOfTheLights, 1.0);
    contrastOfTheShadows = std::min((newMiddle - black) / (oldMiddle - black), 1.0);
}

Color LentColor::insteadOf(const Color& color) const
{
    const double gap = color.lightness - oldMiddle;
    const double contrast = gap > 0 ? contrastOfTheLights : contrastOfTheShadows;
    return lentColor.withLightness(newMiddle + gap * contrast);
}

}
