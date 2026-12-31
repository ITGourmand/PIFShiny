#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <vector>

namespace PIFShiny {

struct ZlibError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// The compressed bytes that a PNG file holds: https://www.rfc-editor.org/rfc/rfc1951
// Throws ZlibError when they are damaged, or when they give more than mostBytes.
[[nodiscard]] std::vector<std::uint8_t> decompress(std::span<const std::uint8_t> compressedBytes, std::size_t mostBytes);
[[nodiscard]] std::vector<std::uint8_t> compress(std::span<const std::uint8_t> bytes);

}
