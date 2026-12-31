#pragma once

#include "PIFShiny/PIFShiny.hpp"
#include "Testing.hpp"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace ShinyTesting {

using namespace PIFShiny;

inline std::string contentOf(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error(path + " cannot be opened: the tests run in the folder of the project");
    }
    return {std::istreambuf_iterator<char>(file), {}};
}

inline const RuleBook& rulesOfTheGame()
{
    static const RuleBook rules(contentOf("assets/SHINY_ZONES.rb") + contentOf("assets/SHINY_ZONES_NOT_YET_IN_THE_GAME.rb"));
    return rules;
}

inline Pixel pixelOf(std::string_view code, std::uint8_t opacity = 255)
{
    return {readColor(code), opacity};
}

// A picture written with letters, and the color that each letter stands for. A dot is an invisible pixel.
inline Picture pictureOf(const std::map<char, std::string_view>& colorOfEachLetter, std::initializer_list<std::string_view> rows)
{
    Picture picture{rows.begin()->size(), rows.size(), {}};
    for (const std::string_view row : rows) {
        for (const char letter : row) {
            picture.pixels.push_back(letter == '.' ? Pixel{} : pixelOf(colorOfEachLetter.at(letter)));
        }
    }
    return picture;
}

// The color that these pixels have in a picture, or "several colors".
inline std::string colorAt(std::string_view letter, const Picture& shinyPicture, std::initializer_list<std::string_view> rows)
{
    std::string color;
    std::size_t place = 0;
    for (const std::string_view row : rows) {
        for (const char drawnLetter : row) {
            const Pixel& pixel = shinyPicture.pixels[place++];
            if (letter.front() == drawnLetter && !color.empty() && color != codeOf(pixel.levels)) {
                return "several colors";
            }
            color = letter.front() == drawnLetter ? codeOf(pixel.levels) : color;
        }
    }
    return color;
}

}
