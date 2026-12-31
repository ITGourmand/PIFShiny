#include "PIFShiny/Half.hpp"

#include "PIFShiny/Lender.hpp"

#include <algorithm>

namespace PIFShiny {

namespace {

constexpr double easyToSee = 0.25;    // the shiny is easy to see when it changes more pixels than a quarter of the other half
constexpr double closeTint = 0.75;    // red and orange are close, red and yellow are not; the higher it is, the more tints are close

// Nobody notices a black line that becomes dark grey.
bool looksNew(const Color& color, const Color& shinyColor)
{
    const bool isStillALine = color.isAlmostBlack() && shinyColor.isAlmostBlack();
    return !isStillALine && !color.looksLike(shinyColor);
}

}

Half::Half(const Palette& itsPalette, const Drawing& itsDrawing, std::span<const Area> everyArea)
    : palette(itsPalette)
    , drawing(itsDrawing)
    , shinyColors(itsDrawing.colorCount())
{
    for (const Area& area : everyArea) {
        if (palette.owns(area.zone())) {
            ownAreas.push_back(area);
        } else if (!area.isALine()) {
            otherAreas.push_back(area);
        }
    }
}

ShinyColors Half::findTheShinyColors()
{
    paintItsOwnAreas();
    if (!isEasyToSee()) {
        lendItsColors();
    }
    paintTheAreasThatLookLikeIt();
    return shinyColors;
}

void Half::paintItsOwnAreas()
{
    for (const Area& area : ownAreas) {
        paint(area, area.zone());
    }
}

void Half::paint(const Area& area, const Zone& zone)
{
    area.paint(shinyColors, [&](const Color& color) { return zone.shinyColorOf(color); });
}

// All the colors of an area are painted together.
bool Half::isPainted(const Area& area) const
{
    return shinyColors[area.colors().front()].has_value();
}

// Some drawings mostly have the colors of one half: nobody would see that the other half is shiny.
bool Half::isEasyToSee() const
{
    std::size_t pixelCountOfTheOtherHalf = 0;
    for (const Area& area : otherAreas) {
        pixelCountOfTheOtherHalf += area.pixelCount();
    }
    return static_cast<double>(newPixelCount()) > static_cast<double>(pixelCountOfTheOtherHalf) * easyToSee;
}

std::size_t Half::newPixelCount() const
{
    std::size_t pixelCount = 0;
    for (const ColorNumber number : drawing.visibleColors()) {
        if (shinyColors[number] && looksNew(drawing.color(number), *shinyColors[number])) {
            pixelCount += drawing.pixelCount(number);
        }
    }
    return pixelCount;
}

void Half::lendItsColors()
{
    lend(palette.lentShades(), otherAreas, shinyColors);
}

void Half::paintTheAreasThatLookLikeIt()
{
    for (const Area& area : otherAreas) {
        if (isPainted(area)) {
            continue;
        }
        if (const Zone* const zone = zoneThatLooksLike(area)) {
            paint(area, *zone);
        }
    }
}

// The more vivid the area is, the further the zone can be: a grey only looks like a grey.
const Zone* Half::zoneThatLooksLike(const Area& area) const
{
    const Zone* closestZone = nullptr;
    double shortestDistance = std::max(distanceThatLooksTheSame, area.vividness() * closeTint);
    for (const Zone& zone : palette.zones()) {
        if (canLookLike(area, zone)) {
            const double distance = area.distanceTo(zone);
            if (distance < shortestDistance) {
                closestZone = &zone;
                shortestDistance = distance;
            }
        }
    }
    return closestZone;
}

// A small zone, like the eyes, can look like a detail of the drawing, but not like a large area.
bool Half::canLookLike(const Area& area, const Zone& zone) const
{
    return area.isADetail() ? zone.changes() : palette.lendsAShadeOf(zone);
}

}
