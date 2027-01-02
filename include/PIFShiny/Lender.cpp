#include "PIFShiny/Lender.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <utility>

namespace PIFShiny {

namespace {

constexpr double tooLight = 0.3;         // a black area refuses a color that is this much lighter than it
constexpr double enoughToShine = 0.3;    // the areas that are not black show the shiny by themselves when they make up this share of the large areas

void sortFromLargeToSmall(std::vector<Area>& areas)
{
    std::ranges::stable_sort(areas, std::ranges::greater{}, &Area::pixelCount);
}

// The light green and the dark green of a drawing get the same lent color: the smaller area joins the larger one.
std::vector<Area> joinedByTint(std::vector<Area> areas)
{
    sortFromLargeToSmall(areas);
    std::vector<Area> joinedAreas;
    for (const Area& area : areas) {
        const auto largerArea = std::ranges::find_if(joinedAreas, [&](const Area& larger) { return larger.middleColor().hasTheTintOf(area.middleColor()); });
        if (largerArea == joinedAreas.end()) {
            joinedAreas.push_back(area);
        } else {
            *largerArea = largerArea->joinedWith(area);
        }
    }
    return joinedAreas;
}

std::vector<Area> largeAreasOf(std::vector<Area> areas)
{
    std::vector<Area> largeAreas = joinedByTint(std::move(areas));
    std::erase_if(largeAreas, [](const Area& area) { return area.isADetail(); });
    sortFromLargeToSmall(largeAreas);
    return largeAreas;
}

bool isBlack(const Area& area)
{
    return area.middleColor().isDarkGrey();
}

bool othersThanTheBlackShowTheShiny(std::span<const Area> largeAreas)
{
    std::size_t pixelCount = 0;
    std::size_t pixelCountWithoutTheBlack = 0;
    for (const Area& area : largeAreas) {
        pixelCount += area.pixelCount();
        pixelCountWithoutTheBlack += isBlack(area) ? 0 : area.pixelCount();
    }
    return static_cast<double>(pixelCountWithoutTheBlack) > static_cast<double>(pixelCount) * enoughToShine;
}

// The largest area takes any color, or nobody would see the shiny. A black one can stay black when the others show it.
const Area* findTheAreaThatTakesAnyColor(std::span<const Area> largeAreas)
{
    if (largeAreas.empty() || (isBlack(largeAreas.front()) && othersThanTheBlackShowTheShiny(largeAreas))) {
        return nullptr;
    }
    return &largeAreas.front();
}

// A black fur stays black, and a white belly does not become black.
bool refuses(const Area& area, const Color& lentColor)
{
    if (isBlack(area)) {
        return lentColor.lightness > area.middleColor().lightness + tooLight;
    }
    return area.middleColor().isLight() && lentColor.isDarkGrey();
}

}

void lend(std::span<const LentZone> lentZones, std::vector<Area> areas, ShinyColors& shinyColors)
{
    const std::vector<Area> largeAreas = largeAreasOf(std::move(areas));
    const Area* const areaThatTakesAnyColor = findTheAreaThatTakesAnyColor(largeAreas);

    std::vector<const Area*> waitingAreas;
    for (const Area& area : largeAreas) {
        waitingAreas.push_back(&area);
    }
    for (const LentZone& lentZone : lentZones) {
        const Color& lentColor = lentZone.middleShade().shiny;
        const auto borrower = std::ranges::find_if(waitingAreas, [&](const Area* area) { return area == areaThatTakesAnyColor || !refuses(*area, lentColor); });
        if (borrower != waitingAreas.end()) {
            lentZone.paint(**borrower, shinyColors);
            waitingAreas.erase(borrower);
        }
    }
}

}
