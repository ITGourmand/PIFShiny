#pragma once

#include "PIFShiny/Area.hpp"
#include "PIFShiny/Drawing.hpp"
#include "PIFShiny/Palette.hpp"

#include <cstddef>
#include <span>
#include <vector>

namespace PIFShiny {

// Cuts a drawing into areas: each color goes to the zone of the head or of the body that it looks like.
class AreaFinder {
public:
    AreaFinder(const Drawing& itsDrawing, const Palette& head, const Palette& body);

    [[nodiscard]] std::vector<Area> findTheAreas();

private:
    struct CandidateZone {
        const Zone* zone;
        double doubt;                         // what is added to its distances
        std::size_t pixelCount = 0;           // how many pixels are closer to it than to the others
        std::vector<ColorNumber> colors{};    // those that go to it
    };

    struct CloseZone {
        CandidateZone* candidate;
        double distance;
    };

    void add(const Palette& half, double doubt);

    void findTheCloseZonesOfEachColor();
    void measureEachZone();
    void giveEachColorToItsBestZone();
    [[nodiscard]] std::vector<Area> areasInOrderOfAppearance() const;

    [[nodiscard]] std::vector<CloseZone> zonesCloseTo(const Color& color);
    [[nodiscard]] static CandidateZone& bestZoneFor(const Color& color, std::span<const CloseZone> closeZones);
    [[nodiscard]] static CandidateZone& largestOf(std::span<const CloseZone> closeZones);

    const Drawing& drawing;
    std::vector<CandidateZone> everyCandidate;
    std::vector<CandidateZone*> zonesInOrderOfAppearance;
    std::vector<std::vector<CloseZone>> closeZonesOfEachColor;    // in the order of the visible colors
};

}
