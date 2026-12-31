#include "PIFShiny/Palette.hpp"

#include "PIFShiny/Eye.hpp"

#include <algorithm>

namespace PIFShiny {

namespace {

std::vector<Shade> asTheEyeSeesThem(const std::vector<Rule::Shade>& writtenShades)
{
    std::vector<Shade> shades;
    shades.reserve(writtenShades.size());
    for (const Rule::Shade& shade : writtenShades) {
        shades.push_back({colorOf(shade.usual), colorOf(shade.shiny)});
    }
    return shades;
}

}

Palette::Palette(const Rule& rule)
{
    add(rule);
}

Palette::Palette(std::span<const Rule> rules)
{
    for (const Rule& rule : rules) {
        add(rule);
    }
}

void Palette::add(const Rule& rule)
{
    for (const Rule::Zone& zone : rule.zones) {
        if (!zone.shades.empty()) {
            everyZone.emplace_back(asTheEyeSeesThem(zone.shades));
        }
    }
    const std::vector<Shade> lentShades = asTheEyeSeesThem(rule.lends);
    everyLentShade.insert(everyLentShade.end(), lentShades.begin(), lentShades.end());
}

bool Palette::owns(const Zone& zone) const
{
    return std::ranges::any_of(everyZone, [&](const Zone& own) { return &own == &zone; });
}

bool Palette::lendsAShadeOf(const Zone& zone) const
{
    return std::ranges::any_of(zone.shades(), [&](const Shade& shade) { return std::ranges::contains(everyLentShade, shade); });
}

}
