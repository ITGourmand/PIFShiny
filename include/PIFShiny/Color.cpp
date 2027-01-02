#include "PIFShiny/Color.hpp"

#include <algorithm>
#include <cmath>

namespace PIFShiny {

namespace {

constexpr double weightOfLightness = 0.5;    // light fur and dark fur are the same fur: lightness counts half as much as the tint
constexpr double almostBlack = 0.24;         // the lines of a drawing are darker than this
constexpr double darkGrey = 0.42;            // a black fur is darker than this...
constexpr double tintOfADarkGrey = 0.035;    // ...and less vivid than this: a more vivid one is dark blue, dark green...
constexpr double light = 0.75;               // a white belly is lighter than this
constexpr double almostGrey = 0.04;          // a color that is less vivid than this hardly has a tint
constexpr double sameTint = 0.5;             // light green and dark green have the same tint, green and yellow do not
constexpr double mostVividMix = 2.2;         // a mix does not become more than 2.2 times as vivid
constexpr double leastVividness = 0.0001;    // nothing can be divided by 0

Color halfwayBetween(const Color& first, const Color& second)
{
    return {
        (first.lightness + second.lightness) / 2,
        (first.redSide + second.redSide) / 2,
        (first.yellowSide + second.yellowSide) / 2,
    };
}

Color withVividness(const Color& color, double wantedVividness)
{
    const double timesAsVivid = std::min(wantedVividness / std::max(color.vividness(), leastVividness), mostVividMix);
    return {color.lightness, color.redSide * timesAsVivid, color.yellowSide * timesAsVivid};
}

}

double Color::distanceTo(const Color& other) const
{
    const double lightnessGap = (lightness - other.lightness) * weightOfLightness;
    const double redGap = redSide - other.redSide;
    const double yellowGap = yellowSide - other.yellowSide;
    return std::sqrt(lightnessGap * lightnessGap + redGap * redGap + yellowGap * yellowGap);
}

bool Color::looksLike(const Color& other) const
{
    return distanceTo(other) < distanceThatLooksTheSame;
}

bool Color::isAlmostBlack() const
{
    return lightness < almostBlack;
}

bool Color::isDarkGrey() const
{
    return lightness < darkGrey && vividness() < tintOfADarkGrey;
}

bool Color::isLight() const
{
    return lightness > light;
}

double Color::vividness() const
{
    return std::hypot(redSide, yellowSide);
}

bool Color::hasTheTintOf(const Color& other) const
{
    const double tintGap = std::hypot(redSide - other.redSide, yellowSide - other.yellowSide);
    return tintGap < std::max(vividness(), almostGrey) * sameTint;
}

Color Color::withLightness(double newLightness) const
{
    return {newLightness, redSide, yellowSide};
}

// Halfway between red and green there is a dull brown: the mix gets the vividness of its two colors back.
Color Color::mixedWith(const Color& other) const
{
    const double vividnessOfBoth = (vividness() + other.vividness()) / 2;
    return withVividness(halfwayBetween(*this, other), vividnessOfBoth);
}

}
