#include "PIFShiny/PIFShiny.hpp"

#include <nanobind/nanobind.h>
#include <nanobind/stl/pair.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/string_view.h>
#include <nanobind/stl/vector.h>

#include <cstring>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// The library for Python. Colors are texts, "#EE8329", and pixels are bytes: the red, the green, the blue and the opacity of
// each one, like in an RGBA image of Pillow.

namespace nb = nanobind;
using namespace nb::literals;
using namespace PIFShiny;

namespace {

using UsualAndShiny = std::pair<std::string, std::string>;

std::vector<UsualAndShiny> codesOf(const std::vector<Rule::Shade>& shades)
{
    std::vector<UsualAndShiny> codes;
    for (const Rule::Shade& shade : shades) {
        codes.emplace_back(codeOf(shade.usual), codeOf(shade.shiny));
    }
    return codes;
}

nb::typed<nb::dict, nb::str, std::vector<UsualAndShiny>> zonesOf(const Rule& rule)
{
    nb::dict zones;
    for (const Rule::Zone& zone : rule.zones) {
        zones[zone.name.c_str()] = codesOf(zone.shades);
    }
    return zones;
}

const Rule& ruleIn(const RuleBook& rules, std::string_view pokemon)
{
    const Rule* const rule = rules.find(pokemon);
    if (!rule) {
        throw nb::key_error(std::string(pokemon).c_str());
    }
    return *rule;
}

std::vector<Pixel> pixelsOf(const nb::bytes& bytes)
{
    if (bytes.size() % sizeof(Pixel) != 0) {
        throw std::invalid_argument("each pixel takes four bytes");
    }
    std::vector<Pixel> pixels(bytes.size() / sizeof(Pixel));
    if (!pixels.empty()) {
        std::memcpy(pixels.data(), bytes.data(), bytes.size());
    }
    return pixels;
}

nb::bytes shinePixels(const nb::bytes& pixels, const Rule& head, const Rule& body, Shiny halves)
{
    const std::vector<Pixel> shinyPixels = shine(pixelsOf(pixels), head, body, halves);
    return nb::bytes(shinyPixels.data(), shinyPixels.size() * sizeof(Pixel));
}

}

NB_MODULE(_pifshiny, module)
{
    module.doc() = "The shiny versions of the sprites of Pokémon Infinite Fusion.";

    nb::exception<RuleError>(module, "RuleError", PyExc_ValueError);

    nb::enum_<Shiny>(module, "Shiny", "The shiny halves of a fusion.")
        .value("HEAD", Shiny::Head)
        .value("BODY", Shiny::Body)
        .value("BOTH", Shiny::Both);

    nb::class_<Rule>(module, "Rule", "What SHINY_ZONES.rb says about a Pokémon.")
        .def("__init__", [](Rule* rule, std::string_view text) { new (rule) Rule(readRule(text)); }, "text"_a, "Reads the text of a rule: CHARIZARD: { ... }")
        .def("__str__", &textOf, "The text of the rule, for SHINY_ZONES.rb.")
        .def_ro("pokemon", &Rule::pokemon)
        .def_prop_ro("zones", &zonesOf, "The usual and the shiny colors of each zone.")
        .def_prop_ro("lends", [](const Rule& rule) { return codesOf(rule.lends); }, "The usual and the shiny colors that it lends.");

    nb::class_<RuleBook>(module, "RuleBook", "The rules of all the Pokémon of the game.")
        .def(nb::init<std::string_view>(), "files"_a, "Reads the text of SHINY_ZONES.rb, or of both files of the game, one after the other.")
        .def("__getitem__", &ruleIn, "pokemon"_a, nb::rv_policy::copy)
        .def("__contains__", [](const RuleBook& rules, std::string_view pokemon) { return rules.find(pokemon) != nullptr; }, "pokemon"_a)
        .def("every_pokemon", &RuleBook::everyPokemon);

    module.def("shine", &shinePixels, "pixels"_a, "head"_a, "body"_a, "halves"_a,
        "The same RGBA pixels, shiny. A Pokémon that is not fused is given twice: it is its own head and its own body.");
}
