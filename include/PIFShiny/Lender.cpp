#include "PIFShiny/Lender.hpp"

#include "PIFShiny/LentColor.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <utility>

namespace PIFShiny {

namespace {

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

}

void lend(std::span<const Shade> lentShades, std::vector<Area> areas, ShinyColors& shinyColors)
{
    const std::vector<Area> largeAreas = largeAreasOf(std::move(areas));
    for (std::size_t place = 0; place < std::min(lentShades.size(), largeAreas.size()); ++place) {
        const Area& area = largeAreas[place];
        const LentColor lentColor(lentShades[place].shiny, area);
        area.paint(shinyColors, [&](const Color& color) { return lentColor.insteadOf(color); });
    }
}

}
