#include "PIFShiny/Drawing.hpp"

#include "PIFShiny/Eye.hpp"

#include <algorithm>
#include <bit>
#include <functional>
#include <ranges>

namespace PIFShiny {

namespace {

// Gives a number to each different pixel: 0 to the first one, 1 to the second one...
// This is a hash table: a pixel is kept at the place that its bits give, or in the next one that is free.
class PixelNumbers {
public:
    ColorNumber numberOf(Pixel pixel)
    {
        Place& place = placeOf(pixel);
        if (!place.isFree) {
            return place.number;
        }
        const ColorNumber newNumber = pixelCount++;
        place = {pixel, false, newNumber};
        if (isHalfFull()) {
            makeRoom();
        }
        return newNumber;
    }

private:
    struct Place {
        Pixel pixel;
        bool isFree = true;
        ColorNumber number = 0;
    };

    [[nodiscard]] Place& placeOf(Pixel pixel)
    {
        std::size_t index = firstIndexOf(pixel);
        while (!places[index].isFree && places[index].pixel != pixel) {
            index = placeWithin(index + 1);
        }
        return places[index];
    }

    [[nodiscard]] std::size_t firstIndexOf(Pixel pixel) const
    {
        constexpr std::uint32_t goldenRatio = 0x9E3779B9;
        const std::uint32_t mixedBits = std::bit_cast<std::uint32_t>(pixel) * goldenRatio;
        return placeWithin(mixedBits ^ (mixedBits >> 15));
    }

    // The remainder of a division by their number, which is a power of two.
    [[nodiscard]] std::size_t placeWithin(std::size_t index) const { return index & (places.size() - 1); }

    [[nodiscard]] bool isHalfFull() const { return pixelCount * std::size_t{2} > places.size(); }

    void makeRoom()
    {
        std::vector<Place> oldPlaces(places.size() * 4);
        oldPlaces.swap(places);
        for (const Place& old : oldPlaces) {
            if (!old.isFree) {
                placeOf(old.pixel) = old;
            }
        }
    }

    static constexpr std::size_t enoughForMostSprites = 1024;

    std::vector<Place> places = std::vector<Place>(enoughForMostSprites);
    ColorNumber pixelCount = 0;
};

}

Drawing::Drawing(std::span<const Pixel> pixels)
{
    numberTheColorOfEach(pixels);
    lookAtTheVisibleColors();
}

// The pixels of a sprite come in runs of the same color.
void Drawing::numberTheColorOfEach(std::span<const Pixel> pixels)
{
    PixelNumbers numbers;
    colorOfEachPixel.resize(pixels.size());
    auto nextPixel = colorOfEachPixel.begin();
    for (const auto run : pixels | std::views::chunk_by(std::ranges::equal_to{})) {
        const auto runLength = static_cast<std::size_t>(run.size());
        const ColorNumber number = numbers.numberOf(run.front());
        if (number == everyColor.size()) {
            everyColor.push_back({run.front(), {}, 0});
        }
        everyColor[number].pixelCount += runLength;
        nextPixel = std::fill_n(nextPixel, runLength, number);
    }
}

void Drawing::lookAtTheVisibleColors()
{
    for (ColorNumber number = 0; number < everyColor.size(); ++number) {
        DrawnColor& drawn = everyColor[number];
        if (!drawn.pixel.isInvisible()) {
            drawn.color = colorOf(drawn.pixel.levels);
            numbersOfTheVisibleColors.push_back(number);
            pixelsThatCanBeSeen += drawn.pixelCount;
        }
    }
}

std::vector<Pixel> Drawing::repaint(const ShinyColors& shinyColors) const
{
    std::vector<Pixel> newPixelOf(everyColor.size());
    for (ColorNumber number = 0; number < everyColor.size(); ++number) {
        const Pixel pixel = everyColor[number].pixel;
        const std::optional<Color>& shinyColor = shinyColors[number];
        newPixelOf[number] = shinyColor ? Pixel{levelsOf(*shinyColor), pixel.opacity} : pixel;
    }
    std::vector<Pixel> newPixels(colorOfEachPixel.size());
    std::ranges::transform(colorOfEachPixel, newPixels.begin(), [&](ColorNumber number) { return newPixelOf[number]; });
    return newPixels;
}

}
