#include "PIFShiny/PIFShiny.hpp"

#include "PIFShiny/Drawing.hpp"
#include "PIFShiny/Palette.hpp"

namespace PIFShiny {

Picture shine(const Picture& picture, const Rule& head, const Rule& body, Shiny halves)
{
    return {picture.width, picture.height, shine(picture.pixels, head, body, halves)};
}

std::vector<Pixel> shine(std::span<const Pixel> pixels, const Rule& head, const Rule& body, Shiny halves)
{
    const Drawing drawing(pixels);
    const Palette headPalette(head);
    const Palette bodyPalette(body);
    const Painter painter(drawing, headPalette, bodyPalette);
    return drawing.repaint(painter.shinyColors(halves));
}

}
