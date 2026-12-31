#pragma once

#include "PIFShiny/Area.hpp"
#include "PIFShiny/Color.hpp"

namespace PIFShiny {

// A color that the shiny half lends to an area: it becomes the middle color of this area.
// The lights of the area stay lighter than it, and the shadows stay darker.
class LentColor {
public:
    LentColor(const Color& itsColor, const Area& area);

    // What replaces this color of the area.
    [[nodiscard]] Color insteadOf(const Color& color) const;

private:
    Color lentColor;
    double oldMiddle;
    double newMiddle;
    double contrastOfTheLights;
    double contrastOfTheShadows;
};

}
