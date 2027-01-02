#pragma once

#include "PIFShiny/Area.hpp"
#include "PIFShiny/Drawing.hpp"
#include "PIFShiny/LentZone.hpp"

#include <span>
#include <vector>

namespace PIFShiny {

// Lends the zones of the shiny half to the largest areas of the other half:
// the first zone goes to the largest area, the second one to the next area...
// A black area refuses a light zone and a light area refuses a black one: the zone goes to the next area.
void lend(std::span<const LentZone> lentZones, std::vector<Area> areas, ShinyColors& shinyColors);

}
