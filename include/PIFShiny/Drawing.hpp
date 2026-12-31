#pragma once

#include "PIFShiny/Color.hpp"
#include "PIFShiny/Picture.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace PIFShiny {

// The place of a color among those of its drawing.
using ColorNumber = std::uint32_t;

// The new color of each color of a drawing, at its place. Nothing for a color that stays as it is.
using ShinyColors = std::vector<std::optional<Color>>;

// The colors of a picture, and how many of its pixels have each of them.
class Drawing {
public:
    explicit Drawing(std::span<const Pixel> pixels);

    [[nodiscard]] std::size_t colorCount() const { return everyColor.size(); }
    // In the order in which they appear, from left to right, then from top to bottom.
    [[nodiscard]] std::span<const ColorNumber> visibleColors() const { return numbersOfTheVisibleColors; }

    [[nodiscard]] const Color& color(ColorNumber number) const { return everyColor[number].color; }
    [[nodiscard]] std::size_t pixelCount(ColorNumber number) const { return everyColor[number].pixelCount; }
    [[nodiscard]] std::size_t visiblePixelCount() const { return pixelsThatCanBeSeen; }

    // The color of each pixel of the picture.
    [[nodiscard]] std::span<const ColorNumber> numberOfEachPixel() const { return colorOfEachPixel; }

    // Every pixel of the picture, in its new color and as transparent as before.
    [[nodiscard]] std::vector<Pixel> repaint(const ShinyColors& shinyColors) const;

private:
    struct DrawnColor {
        Pixel pixel;
        Color color;
        std::size_t pixelCount = 0;
    };

    void numberTheColorOfEach(std::span<const Pixel> pixels);
    void lookAtTheVisibleColors();

    std::vector<DrawnColor> everyColor;
    std::vector<ColorNumber> colorOfEachPixel;
    std::vector<ColorNumber> numbersOfTheVisibleColors;
    std::size_t pixelsThatCanBeSeen = 0;
};

}
