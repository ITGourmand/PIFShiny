#pragma once

#include "PIFShiny/Area.hpp"
#include "PIFShiny/Drawing.hpp"
#include "PIFShiny/Palette.hpp"

#include <cstddef>
#include <span>
#include <vector>

namespace PIFShiny {

// The shiny half of a fusion, its head or its body: it gives its shiny colors to the drawing.
class Half {
public:
    Half(const Palette& itsPalette, const Drawing& itsDrawing, std::span<const Area> everyArea);

    [[nodiscard]] ShinyColors findTheShinyColors();

private:
    void paintItsOwnAreas();
    [[nodiscard]] bool isEasyToSee() const;
    void lendItsColors();
    void paintTheAreasThatLookLikeIt();

    void paint(const Area& area, const Zone& zone);
    [[nodiscard]] bool isPainted(const Area& area) const;
    [[nodiscard]] std::size_t newPixelCount() const;
    [[nodiscard]] const Zone* zoneThatLooksLike(const Area& area) const;
    [[nodiscard]] bool canLookLike(const Area& area, const Zone& zone) const;

    const Palette& palette;
    const Drawing& drawing;
    std::vector<Area> ownAreas;
    std::vector<Area> otherAreas;
    ShinyColors shinyColors;
};

}
