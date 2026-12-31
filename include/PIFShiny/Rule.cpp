#include "PIFShiny/Rule.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace PIFShiny {

namespace {

std::string codesOf(const std::vector<Rule::Shade>& shades)
{
    std::string codes;
    for (const Rule::Shade& shade : shades) {
        codes += codes.empty() ? "" : ", ";
        codes += codeOf(shade.usual) + " > " + codeOf(shade.shiny);
    }
    return codes;
}

std::size_t lengthOfTheLongestTitle(const Rule& rule)
{
    std::size_t length = rule.lends.empty() ? 0 : titleOfTheLentShades.size();
    for (const Rule::Zone& zone : rule.zones) {
        length = std::max(length, zone.name.size());
    }
    return length;
}

// The codes of every line start in the same column.
std::string lineOf(std::string_view title, const std::vector<Rule::Shade>& shades, std::size_t longestTitle)
{
    const std::string spaces(longestTitle - title.size() + 1, ' ');
    return "    " + std::string(title) + ":" + spaces + "\"" + codesOf(shades) + "\",\n";
}

}

std::string codeOf(Levels levels)
{
    constexpr std::string_view digits = "0123456789ABCDEF";
    std::string code = "#";
    for (const std::uint8_t level : {levels.red, levels.green, levels.blue}) {
        code += digits[level / 16];
        code += digits[level % 16];
    }
    return code;
}

std::string textOf(const Rule& rule)
{
    const std::size_t longestTitle = lengthOfTheLongestTitle(rule);
    std::string text = "  " + rule.pokemon + ": {\n";
    for (const Rule::Zone& zone : rule.zones) {
        text += lineOf(zone.name, zone.shades, longestTitle);
    }
    if (!rule.lends.empty()) {
        text += lineOf(titleOfTheLentShades, rule.lends, longestTitle);
    }
    return text + "  },\n";
}

}
