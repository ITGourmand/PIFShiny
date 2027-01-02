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
    : Palette(std::span(&rule, 1))
{
}

Palette::Palette(std::span<const Rule> rules)
{
    for (const Rule& rule : rules) {
        addTheZonesOf(rule);
    }
    for (const Rule& rule : rules) {
        addTheLentZonesOf(rule);
    }
}

void Palette::addTheZonesOf(const Rule& rule)
{
    for (const Rule::Zone& zone : rule.zones) {
        if (!zone.shades.empty()) {
            everyZone.emplace_back(asTheEyeSeesThem(zone.shades));
        }
    }
}

void Palette::addTheLentZonesOf(const Rule& rule)
{
    for (const Shade& lentShade : asTheEyeSeesThem(rule.lends)) {
        everyLentZone.emplace_back(lentShade, zoneOf(lentShade));
    }
}

// A lent shade that is in no zone is a zone by itself.
Zone Palette::zoneOf(const Shade& lentShade) const
{
    const auto itsZone = std::ranges::find_if(everyZone, [&](const Zone& zone) { return std::ranges::contains(zone.shades(), lentShade); });
    return itsZone == everyZone.end() ? Zone({lentShade}) : *itsZone;
}

bool Palette::owns(const Zone& zone) const
{
    return std::ranges::any_of(everyZone, [&](const Zone& own) { return &own == &zone; });
}

bool Palette::lendsAShadeOf(const Zone& zone) const
{
    return std::ranges::any_of(everyLentZone, [&](const LentZone& lentZone) { return std::ranges::contains(zone.shades(), lentZone.middleShade()); });
}

}
