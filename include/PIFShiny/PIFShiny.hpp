#pragma once

#include "PIFShiny/Painter.hpp"
#include "PIFShiny/Picture.hpp"
#include "PIFShiny/Png.hpp"
#include "PIFShiny/Rule.hpp"
#include "PIFShiny/RuleBook.hpp"
#include "PIFShiny/RuleReader.hpp"

#include <span>
#include <vector>

namespace PIFShiny {

// The same picture, shiny. A Pokemon that is not fused is given twice: it is its own head and its own body.
[[nodiscard]] Picture shine(const Picture& picture, const Rule& head, const Rule& body, Shiny halves);
[[nodiscard]] std::vector<Pixel> shine(std::span<const Pixel> pixels, const Rule& head, const Rule& body, Shiny halves);

}
