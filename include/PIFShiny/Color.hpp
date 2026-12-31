#pragma once

namespace PIFShiny {

// Two colors that are closer than this look the same.
inline constexpr double distanceThatLooksTheSame = 0.06;

// A color, the way the eye sees it. Eye.hpp finds its three numbers.
struct Color {
    double lightness = 0;     // from 0, which is black, to 1, which is white
    double redSide = 0;       // above 0 the color is more red, below 0 it is more green
    double yellowSide = 0;    // above 0 the color is more yellow, below 0 it is more blue

    [[nodiscard]] double distanceTo(const Color& other) const;
    [[nodiscard]] bool looksLike(const Color& other) const;
    [[nodiscard]] bool isAlmostBlack() const;
    // 0 for a grey, more for a bright red or a bright blue.
    [[nodiscard]] double vividness() const;
    [[nodiscard]] bool hasTheTintOf(const Color& other) const;

    [[nodiscard]] Color withLightness(double newLightness) const;
    [[nodiscard]] Color mixedWith(const Color& other) const;

    bool operator==(const Color&) const = default;
};

}
