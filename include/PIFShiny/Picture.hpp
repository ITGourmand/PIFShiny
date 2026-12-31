#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace PIFShiny {

// How much red, green and blue light a point of the screen gives.
struct Levels {
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;

    bool operator==(const Levels&) const = default;
};

// Four bytes, in the order of a canvas, of a texture and of a PNG file.
struct Pixel {
    Levels levels;
    std::uint8_t opacity = 0;

    [[nodiscard]] bool isInvisible() const { return opacity == 0; }
    // The four bytes at once: a drawing compares all its pixels.
    [[nodiscard]] std::uint32_t bits() const { return std::bit_cast<std::uint32_t>(*this); }
    bool operator==(const Pixel& other) const { return bits() == other.bits(); }
};

// Its pixels go from left to right, then from top to bottom.
struct Picture {
    std::size_t width = 0;
    std::size_t height = 0;
    std::vector<Pixel> pixels;

    bool operator==(const Picture&) const = default;
};

}
