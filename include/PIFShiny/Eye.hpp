#pragma once

#include "PIFShiny/Color.hpp"
#include "PIFShiny/Picture.hpp"

namespace PIFShiny {

// Turns the light of a screen into what the eye sees, and back.
// This is a well-known formula, OKLab: https://bottosson.github.io/posts/oklab/
[[nodiscard]] Color colorOf(Levels levels);
[[nodiscard]] Levels levelsOf(const Color& color);

}
