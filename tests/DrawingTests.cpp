#include "PIFShiny/Drawing.hpp"
#include "PIFShiny/Eye.hpp"
#include "tools/ShinyTesting.hpp"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

using namespace ShinyTesting;
using Testing::expectEqual;
using Testing::expectTrue;

TEST_CASE(aDrawingCountsThePixelsOfEachColor)
{
    const Picture picture = pictureOf({{'o', "#EE8329"}, {'#', "#000000"}}, {
        "..##..",
        ".#oo#.",
        "#oooo#",
    });
    const Drawing drawing(picture.pixels);
    expectEqual(drawing.visibleColors().size(), std::size_t{2});
    const ColorNumber black = drawing.visibleColors()[0];
    const ColorNumber orange = drawing.visibleColors()[1];
    expectTrue(drawing.color(black) == colorOf(readColor("#000000")), "the first color that appears comes first");
    expectEqual(drawing.pixelCount(black), std::size_t{6});
    expectEqual(drawing.pixelCount(orange), std::size_t{6});
    expectEqual(drawing.visiblePixelCount(), std::size_t{12});
    expectEqual(drawing.numberOfEachPixel()[8], orange);
}

TEST_CASE(aDrawingIsRepaintedColorByColor)
{
    const std::vector<Pixel> pixels = {pixelOf("#EE8329"), pixelOf("#EE8329", 128), pixelOf("#EE8329", 0), pixelOf("#207394")};
    const Drawing drawing(pixels);
    expectEqual(drawing.visibleColors().size(), std::size_t{3});
    ShinyColors shinyColors(drawing.colorCount());
    expectTrue(drawing.repaint(shinyColors) == pixels, "a color without a new one stays as it is");
    shinyColors[drawing.numberOfEachPixel()[1]] = colorOf(readColor("#837B94"));
    expectTrue(drawing.repaint(shinyColors) == std::vector<Pixel>{pixels[0], pixelOf("#837B94", 128), pixels[2], pixels[3]}, "a pixel stays as transparent as before");
}

TEST_CASE(aDrawingCanHaveAnyNumberOfColors)
{
    std::vector<Pixel> pixels(100'000);
    for (std::uint32_t place = 0; place < pixels.size(); ++place) {
        pixels[place] = std::bit_cast<Pixel>(place / 2 * 7'919 | 0xFF000000);
    }
    const Drawing drawing(pixels);
    expectEqual(drawing.colorCount(), std::size_t{50'000});
    expectTrue(std::ranges::all_of(drawing.visibleColors(), [&](ColorNumber number) { return drawing.pixelCount(number) == 2; }), "each one twice");
    expectTrue(drawing.repaint(ShinyColors(drawing.colorCount())) == pixels, "every pixel is found again");
}

TEST_CASE(aDrawingCanBeEmpty)
{
    const Drawing drawing(std::span<const Pixel>{});
    expectEqual(drawing.colorCount(), std::size_t{0});
    expectTrue(drawing.repaint({}).empty(), "nothing to paint");
}
