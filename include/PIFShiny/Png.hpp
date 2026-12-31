#pragma once

#include "PIFShiny/Picture.hpp"

#include <cstdint>
#include <span>
#include <stdexcept>
#include <vector>

namespace PIFShiny {

struct PngError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Reads a PNG file of any kind: https://www.w3.org/TR/png/
// Throws PngError when the file is damaged. Sixteen bits per color are reduced to eight.
[[nodiscard]] Picture pictureOf(std::span<const std::uint8_t> pngFile);

[[nodiscard]] std::vector<std::uint8_t> pngFileOf(const Picture& picture);

}
