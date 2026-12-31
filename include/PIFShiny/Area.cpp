#include "PIFShiny/Area.hpp"

#include <algorithm>
#include <utility>

namespace PIFShiny {

namespace {

// An area that is smaller than a tenth of the drawing is a detail.
constexpr double largestDetail = 0.1;

// A color counts as many times as it has pixels.
template <typename Measure>
double averageOfThePixels(const Drawing& drawing, std::span<const ColorNumber> colors, const Measure& measure)
{
    double total = 0;
    std::size_t pixelCount = 0;
    for (const ColorNumber number : colors) {
        total += measure(drawing.color(number)) * static_cast<double>(drawing.pixelCount(number));
        pixelCount += drawing.pixelCount(number);
    }
    return total / static_cast<double>(pixelCount);
}

}

Area::Area(const Drawing& itsDrawing, const Zone& closestZone, std::vector<ColorNumber> itsColors)
    : drawing(&itsDrawing)
    , zoneThatItLooksLike(&closestZone)
    , colorsFromDarkToLight(std::move(itsColors))
{
    std::ranges::stable_sort(colorsFromDarkToLight, {}, [&](ColorNumber number) { return drawing->color(number).lightness; });
    for (const ColorNumber number : colorsFromDarkToLight) {
        pixelsOfAllItsColors += drawing->pixelCount(number);
    }
}

bool Area::isADetail() const
{
    return static_cast<double>(pixelsOfAllItsColors) < static_cast<double>(drawing->visiblePixelCount()) * largestDetail;
}

bool Area::isALine() const
{
    return middleColor().isAlmostBlack();
}

const Color& Area::middleColor() const
{
    return colorOfThePixel(pixelsOfAllItsColors / 2);
}

const Color& Area::lightColor() const
{
    return colorOfThePixel(pixelsOfAllItsColors * 9 / 10);
}

const Color& Area::colorOfThePixel(std::size_t rankFromDarkToLight) const
{
    std::size_t pixelCount = 0;
    for (const ColorNumber number : colorsFromDarkToLight) {
        pixelCount += drawing->pixelCount(number);
        if (rankFromDarkToLight < pixelCount) {
            return drawing->color(number);
        }
    }
    return drawing->color(colorsFromDarkToLight.back());
}

double Area::vividness() const
{
    return averageOfThePixels(*drawing, colorsFromDarkToLight, [](const Color& color) { return color.vividness(); });
}

double Area::distanceTo(const Zone& zone) const
{
    return averageOfThePixels(*drawing, colorsFromDarkToLight, [&](const Color& color) { return zone.distanceTo(color); });
}

Area Area::joinedWith(const Area& other) const
{
    std::vector<ColorNumber> colorsOfBoth = colorsFromDarkToLight;
    colorsOfBoth.insert(colorsOfBoth.end(), other.colorsFromDarkToLight.begin(), other.colorsFromDarkToLight.end());
    return Area(*drawing, *zoneThatItLooksLike, std::move(colorsOfBoth));
}

}
