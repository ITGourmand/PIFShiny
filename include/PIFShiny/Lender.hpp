#pragma once

#include "PIFShiny/Area.hpp"
#include "PIFShiny/Drawing.hpp"
#include "PIFShiny/Zone.hpp"

#include <span>
#include <vector>

namespace PIFShiny {

// Lends the shiny colors of one half to the largest areas of the other half:
// the first color goes to the largest area, the second one to the next area...
void lend(std::span<const Shade> lentShades, std::vector<Area> areas, ShinyColors& shinyColors);

}
