#pragma once

#include "PIFShiny/Drawing.hpp"
#include "PIFShiny/Zone.hpp"

#include <cstddef>
#include <span>
#include <vector>

namespace PIFShiny {

// A part of a drawing: all the colors that look like the same zone of a Pokemon.
class Area {
public:
    // The drawing and the zone must outlive the area. It takes one color at least.
    Area(const Drawing& itsDrawing, const Zone& closestZone, std::vector<ColorNumber> itsColors);

    [[nodiscard]] const Zone& zone() const { return *zoneThatItLooksLike; }
    [[nodiscard]] std::span<const ColorNumber> colors() const { return colorsFromDarkToLight; }
    [[nodiscard]] std::size_t pixelCount() const { return pixelsOfAllItsColors; }

    // Eyes, claws, a mouth...
    [[nodiscard]] bool isADetail() const;
    // The black lines around the drawing.
    [[nodiscard]] bool isALine() const;

    // Half of its pixels are darker.
    [[nodiscard]] const Color& middleColor() const;
    // Nine out of ten of its pixels are darker.
    [[nodiscard]] const Color& lightColor() const;

    [[nodiscard]] double vividness() const;
    [[nodiscard]] double distanceTo(const Zone& zone) const;

    [[nodiscard]] Area joinedWith(const Area& other) const;

    // Gives each of its colors a new one: newColorOf(color).
    template <typename NewColor>
    void paint(ShinyColors& shinyColors, const NewColor& newColorOf) const
    {
        for (const ColorNumber number : colorsFromDarkToLight) {
            shinyColors[number] = newColorOf(drawing->color(number));
        }
    }

private:
    [[nodiscard]] const Color& colorOfThePixel(std::size_t rankFromDarkToLight) const;

    const Drawing* drawing;
    const Zone* zoneThatItLooksLike;
    std::vector<ColorNumber> colorsFromDarkToLight;
    std::size_t pixelsOfAllItsColors = 0;
};

}
