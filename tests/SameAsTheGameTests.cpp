#include "PIFShiny/Drawing.hpp"
#include "PIFShiny/Painter.hpp"
#include "PIFShiny/Palette.hpp"
#include "tools/ShinyTesting.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <sstream>
#include <string>
#include <vector>

// tests/data/colors_of_the_game.txt holds the colors of real sprites of the game, how many pixels have each of them, and
// what the scripts of the game make of them: when the head is shiny, when the body is, when both are.
// tests/tools/write_colors_of_the_game.rb writes it.

using namespace ShinyTesting;
using Testing::expectEqual;
using Testing::expectTrue;

namespace {

constexpr std::array<Shiny, 3> everyShiny = {Shiny::Head, Shiny::Body, Shiny::Both};

struct ColorOfASprite {
    std::string usual;
    std::size_t pixelCount = 0;
    std::array<std::string, 3> shinies;
};

struct Sprite {
    std::string names;
    std::vector<ColorOfASprite> colors;
};

std::vector<Sprite> readTheSprites()
{
    std::vector<Sprite> sprites;
    std::istringstream file(contentOf("tests/data/colors_of_the_game.txt"));
    for (std::string line; std::getline(file, line);) {
        if (line.starts_with('#')) {
            std::istringstream words(line);
            ColorOfASprite& color = sprites.back().colors.emplace_back();
            words >> color.usual >> color.pixelCount >> color.shinies[0] >> color.shinies[1] >> color.shinies[2];
        } else if (!line.empty()) {
            sprites.push_back({line, {}});
        }
    }
    return sprites;
}

// "ARTICUNO, ZAPDOS, MOLTRES" for a triple fusion.
Palette paletteOf(const std::string& names)
{
    std::vector<Rule> rules;
    std::istringstream words(names);
    for (std::string name; words >> name;) {
        std::erase(name, ',');
        const Rule* const rule = rulesOfTheGame().find(name);
        expectTrue(rule != nullptr, name);
        rules.push_back(*rule);
    }
    return Palette(rules);
}

void expectTheColorsOfTheGame(const Sprite& sprite)
{
    std::vector<Pixel> pixels;
    std::vector<std::size_t> placeOfEachColor;
    for (const ColorOfASprite& color : sprite.colors) {
        placeOfEachColor.push_back(pixels.size());
        pixels.insert(pixels.end(), color.pixelCount, pixelOf(color.usual));
    }
    const std::size_t plus = sprite.names.find(" + ");
    const Palette head = paletteOf(sprite.names.substr(0, plus));
    const Palette body = plus == std::string::npos ? head : paletteOf(sprite.names.substr(plus + 3));
    const Drawing drawing(pixels);
    const Painter painter(drawing, head, body);
    for (std::size_t shiny = 0; shiny < everyShiny.size(); ++shiny) {
        const std::vector<Pixel> shinyPixels = drawing.repaint(painter.shinyColors(everyShiny[shiny]));
        for (std::size_t place = 0; place < sprite.colors.size(); ++place) {
            const ColorOfASprite& color = sprite.colors[place];
            expectEqual(std::format("{} {} {}", sprite.names, color.usual, codeOf(shinyPixels[placeOfEachColor[place]].levels)),
                std::format("{} {} {}", sprite.names, color.usual, color.shinies[shiny]));
        }
    }
}

}

TEST_CASE(everySpriteHasTheSameShinyColorsAsInTheGame)
{
    const std::vector<Sprite> sprites = readTheSprites();
    expectTrue(sprites.size() > 100, "many sprites");
    std::ranges::for_each(sprites, expectTheColorsOfTheGame);
}
