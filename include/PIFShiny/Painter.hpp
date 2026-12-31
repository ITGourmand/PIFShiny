#pragma once

#include "PIFShiny/Area.hpp"
#include "PIFShiny/Drawing.hpp"
#include "PIFShiny/Palette.hpp"

#include <span>
#include <vector>

namespace PIFShiny {

// The shiny halves of a fusion.
enum class Shiny : unsigned char {
    Head,
    Body,
    Both,
};

// Finds the shiny color of each color of a drawing.
class Painter {
public:
    // They must outlive the painter. A Pokemon that is not fused is its own head and its own body.
    Painter(const Drawing& itsDrawing, const Palette& itsHead, const Palette& itsBody);

    [[nodiscard]] ShinyColors shinyColors(Shiny halves) const;

    [[nodiscard]] std::span<const Area> areas() const { return everyArea; }

private:
    [[nodiscard]] ShinyColors colorsFrom(const Palette& shinyHalf) const;

    const Drawing& drawing;
    const Palette& head;
    const Palette& body;
    std::vector<Area> everyArea;
};

}
