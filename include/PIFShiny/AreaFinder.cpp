#include "PIFShiny/AreaFinder.hpp"

#include <algorithm>
#include <iterator>

namespace PIFShiny {

namespace {

constexpr double doubtAboutTheBody = 0.03;    // artists mostly use the colors of the head; the higher it is, the less the body gets
constexpr double aboutAsClose = 1.5;          // a color hesitates between its closest zone and those up to 1.5 times as far

}

AreaFinder::AreaFinder(const Drawing& itsDrawing, const Palette& head, const Palette& body)
    : drawing(itsDrawing)
{
    add(head, 0);
    if (&head != &body) {
        add(body, doubtAboutTheBody);
    }
}

void AreaFinder::add(const Palette& half, double doubt)
{
    for (const Zone& zone : half.zones()) {
        everyCandidate.push_back({&zone, doubt});
    }
}

std::vector<Area> AreaFinder::findTheAreas()
{
    if (everyCandidate.empty()) {
        return {};
    }
    findTheCloseZonesOfEachColor();
    measureEachZone();
    giveEachColorToItsBestZone();
    return areasInOrderOfAppearance();
}

void AreaFinder::findTheCloseZonesOfEachColor()
{
    closeZonesOfEachColor.reserve(drawing.visibleColors().size());
    for (const ColorNumber number : drawing.visibleColors()) {
        closeZonesOfEachColor.push_back(zonesCloseTo(drawing.color(number)));
    }
}

// The closest one comes first.
std::vector<AreaFinder::CloseZone> AreaFinder::zonesCloseTo(const Color& color)
{
    std::vector<CloseZone> zones;
    zones.reserve(everyCandidate.size());
    for (CandidateZone& candidate : everyCandidate) {
        zones.push_back({&candidate, candidate.zone->distanceTo(color) + candidate.doubt});
    }
    std::ranges::stable_sort(zones, {}, &CloseZone::distance);
    const double longestDistance = zones.front().distance * aboutAsClose;
    zones.erase(std::ranges::upper_bound(zones, longestDistance, {}, &CloseZone::distance), zones.end());
    return zones;
}

void AreaFinder::measureEachZone()
{
    for (std::size_t place = 0; place < closeZonesOfEachColor.size(); ++place) {
        CandidateZone& closestZone = *closeZonesOfEachColor[place].front().candidate;
        closestZone.pixelCount += drawing.pixelCount(drawing.visibleColors()[place]);
    }
}

void AreaFinder::giveEachColorToItsBestZone()
{
    for (std::size_t place = 0; place < closeZonesOfEachColor.size(); ++place) {
        const ColorNumber number = drawing.visibleColors()[place];
        CandidateZone& bestZone = bestZoneFor(drawing.color(number), closeZonesOfEachColor[place]);
        if (bestZone.colors.empty()) {
            zonesInOrderOfAppearance.push_back(&bestZone);
        }
        bestZone.colors.push_back(number);
    }
}

// A color that hesitates goes to a zone that changes it: the shiny is easier to see.
// If there are several, it goes to the largest one. Black lines do not hesitate: they stay black.
AreaFinder::CandidateZone& AreaFinder::bestZoneFor(const Color& color, std::span<const CloseZone> closeZones)
{
    if (color.isAlmostBlack()) {
        return *closeZones.front().candidate;
    }
    std::vector<CloseZone> zonesThatChangeIt;
    std::ranges::copy_if(closeZones, std::back_inserter(zonesThatChangeIt), [&](const CloseZone& close) { return close.candidate->zone->changesTheColor(color); });
    return zonesThatChangeIt.empty() ? largestOf(closeZones) : largestOf(zonesThatChangeIt);
}

AreaFinder::CandidateZone& AreaFinder::largestOf(std::span<const CloseZone> closeZones)
{
    return *std::ranges::max_element(closeZones, {}, [](const CloseZone& close) { return close.candidate->pixelCount; })->candidate;
}

std::vector<Area> AreaFinder::areasInOrderOfAppearance() const
{
    std::vector<Area> areas;
    areas.reserve(zonesInOrderOfAppearance.size());
    for (const CandidateZone* const candidate : zonesInOrderOfAppearance) {
        areas.emplace_back(drawing, *candidate->zone, candidate->colors);
    }
    return areas;
}

}
