#include "PIFShiny/Painter.hpp"

#include "PIFShiny/AreaFinder.hpp"
#include "PIFShiny/Half.hpp"

#include <cstddef>

namespace PIFShiny {

namespace {

// A color that both halves change becomes the mix of its two shiny colors.
ShinyColors mix(ShinyColors colors, const ShinyColors& otherColors)
{
    for (std::size_t number = 0; number < colors.size(); ++number) {
        if (colors[number] && otherColors[number]) {
            colors[number] = colors[number]->mixedWith(*otherColors[number]);
        } else if (otherColors[number]) {
            colors[number] = otherColors[number];
        }
    }
    return colors;
}

}

// A Pokemon that is fused with itself has only one palette: its head, its body and both shine alike.
Painter::Painter(const Drawing& itsDrawing, const Palette& itsHead, const Palette& itsBody)
    : drawing(itsDrawing)
    , head(itsHead)
    , body(itsHead == itsBody ? itsHead : itsBody)
    , everyArea(AreaFinder(itsDrawing, head, body).findTheAreas())
{
}

ShinyColors Painter::shinyColors(Shiny halves) const
{
    switch (halves) {
    case Shiny::Head: return colorsFrom(head);
    case Shiny::Body: return colorsFrom(body);
    case Shiny::Both: break;
    }
    return mix(colorsFrom(head), colorsFrom(body));
}

ShinyColors Painter::colorsFrom(const Palette& shinyHalf) const
{
    return Half(shinyHalf, drawing, everyArea).findTheShinyColors();
}

}
