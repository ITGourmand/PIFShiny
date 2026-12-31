#include "PIFShiny/PIFShiny.hpp"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <iterator>
#include <print>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

namespace fs = std::filesystem;
using PIFShiny::Picture;
using PIFShiny::Rule;
using PIFShiny::Shiny;

constexpr std::string_view help = R"(Makes the shiny pictures of a Pokemon of Infinite Fusion, in the current folder.

  PIFShiny SHINY_ZONES.rb CHARIZARD GARCHOMP 6.299.png     a fusion: its head, its body, its picture
  PIFShiny SHINY_ZONES.rb GARCHOMP 299.png                 a Pokemon that is not fused
)";

struct ShinyVersion {
    Shiny halves;
    std::string_view endOfTheFileName;
};

constexpr ShinyVersion versionsOfAFusion[] = {
    {Shiny::Head, "_head_shiny.png"},
    {Shiny::Body, "_body_shiny.png"},
    {Shiny::Both, "_both_shiny.png"},
};
constexpr ShinyVersion versionsOfAPokemon[] = {
    {Shiny::Both, "_shiny.png"},
};

std::vector<std::uint8_t> contentOf(const fs::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error(std::format("{} cannot be opened", path.string()));
    }
    return {std::istreambuf_iterator<char>(file), {}};
}

void write(const fs::path& path, std::span<const std::uint8_t> content)
{
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(content.data()), static_cast<std::streamsize>(content.size()));
    if (!file) {
        throw std::runtime_error(std::format("{} cannot be written", path.string()));
    }
}

PIFShiny::RuleBook readTheRules(const fs::path& path)
{
    const std::vector<std::uint8_t> content = contentOf(path);
    return PIFShiny::RuleBook(std::string_view(reinterpret_cast<const char*>(content.data()), content.size()));
}

const Rule& ruleOf(std::string_view pokemon, const PIFShiny::RuleBook& rules)
{
    const Rule* const rule = rules.find(pokemon);
    if (!rule) {
        throw std::runtime_error(std::format("{} has no rule", pokemon));
    }
    return *rule;
}

void makeTheShinyPictures(const Rule& head, const Rule& body, const fs::path& picturePath, std::span<const ShinyVersion> versions)
{
    const Picture picture = PIFShiny::pictureOf(contentOf(picturePath));
    for (const ShinyVersion& version : versions) {
        const fs::path shinyPath = picturePath.stem().string() + std::string(version.endOfTheFileName);
        write(shinyPath, pngFileOf(shine(picture, head, body, version.halves)));
        std::println("{}", shinyPath.string());
    }
}

void run(std::span<char* const> arguments)
{
    if (arguments.size() == 4) {
        const PIFShiny::RuleBook rules = readTheRules(arguments[0]);
        makeTheShinyPictures(ruleOf(arguments[1], rules), ruleOf(arguments[2], rules), arguments[3], versionsOfAFusion);
    } else if (arguments.size() == 3) {
        const PIFShiny::RuleBook rules = readTheRules(arguments[0]);
        const Rule& pokemon = ruleOf(arguments[1], rules);
        makeTheShinyPictures(pokemon, pokemon, arguments[2], versionsOfAPokemon);
    } else {
        std::print("{}", help);
    }
}

}

int main(int argumentCount, char** arguments)
{
    try {
        run(std::span(arguments, static_cast<std::size_t>(argumentCount)).subspan(1));
        return 0;
    } catch (const std::exception& error) {
        std::println(stderr, "{}", error.what());
        return 1;
    }
}
