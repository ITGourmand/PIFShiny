#include "PIFShiny/Drawing.hpp"
#include "PIFShiny/Eye.hpp"
#include "PIFShiny/PIFShiny.hpp"
#include "PIFShiny/Palette.hpp"

#include <emscripten/bind.h>
#include <emscripten/val.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

// The library for JavaScript. A rule is a plain object, written like in SHINY_ZONES.rb:
//   { pokemon: 'CHARIZARD', zones: [{ name: 'orange', shades: [{ usual: '#EE8329', shiny: '#837B94' }] }], lends: [] }
// Pixels are an array of bytes: the red, the green, the blue and the opacity of each one, like in a canvas.

using emscripten::val;
using namespace PIFShiny;

namespace {

// ─── Errors ──────────────────────────────────────────────────────────────────

// What the library refuses becomes an Error of JavaScript, with the same message.
template <typename Work>
auto resultOf(const Work& work)
{
    std::string message;
    try {
        return work();
    } catch (const std::exception& error) {
        message = error.what();
    }
    val::global("Error").new_(message).throw_();
}

// ─── Arrays ──────────────────────────────────────────────────────────────────

template <typename Element>
std::vector<Element> elementsOf(const val& bytes)
{
    const auto byteCount = bytes["length"].as<std::size_t>();
    if (byteCount % sizeof(Element) != 0) {
        throw std::invalid_argument("each pixel takes four bytes");
    }
    std::vector<Element> elements(byteCount / sizeof(Element));
    val(emscripten::typed_memory_view(byteCount, reinterpret_cast<std::uint8_t*>(elements.data()))).call<void>("set", bytes);
    return elements;
}

template <typename Element>
val copyInJavaScript(const char* typeOfTheArray, const std::vector<Element>& elements)
{
    const std::span<const std::byte> bytes = std::as_bytes(std::span(elements));
    return val::global(typeOfTheArray).new_(emscripten::typed_memory_view(bytes.size(), reinterpret_cast<const std::uint8_t*>(bytes.data())));
}

template <typename Element, typename Conversion>
val arrayOf(const std::vector<Element>& elements, const Conversion& toJavaScript)
{
    val array = val::array();
    for (const Element& element : elements) {
        array.call<void>("push", toJavaScript(element));
    }
    return array;
}

template <typename Conversion>
auto vectorOf(const val& array, const Conversion& fromJavaScript)
{
    std::vector<decltype(fromJavaScript(array))> elements;
    const auto count = array["length"].as<std::size_t>();
    for (std::size_t place = 0; place < count; ++place) {
        elements.push_back(fromJavaScript(array[place]));
    }
    return elements;
}

// ─── Rules ───────────────────────────────────────────────────────────────────

val objectOfShade(const Rule::Shade& shade)
{
    val object = val::object();
    object.set("usual", codeOf(shade.usual));
    object.set("shiny", codeOf(shade.shiny));
    return object;
}

val objectOfZone(const Rule::Zone& zone)
{
    val object = val::object();
    object.set("name", zone.name);
    object.set("shades", arrayOf(zone.shades, objectOfShade));
    return object;
}

val objectOf(const Rule& rule)
{
    val object = val::object();
    object.set("pokemon", rule.pokemon);
    object.set("zones", arrayOf(rule.zones, objectOfZone));
    object.set("lends", arrayOf(rule.lends, objectOfShade));
    return object;
}

Rule::Shade shadeOf(const val& object)
{
    return {readColor(object["usual"].as<std::string>()), readColor(object["shiny"].as<std::string>())};
}

Rule::Zone zoneOf(const val& object)
{
    return {object["name"].as<std::string>(), vectorOf(object["shades"], shadeOf)};
}

Rule ruleOf(const val& object)
{
    return {object["pokemon"].as<std::string>(), vectorOf(object["zones"], zoneOf), vectorOf(object["lends"], shadeOf)};
}

val find(const RuleBook& rules, const std::string& pokemon)
{
    const Rule* const rule = rules.find(pokemon);
    return rule ? objectOf(*rule) : val::null();
}

val everyPokemon(const RuleBook& rules)
{
    return arrayOf(rules.everyPokemon(), [](const std::string& pokemon) { return val(pokemon); });
}

// ─── Pictures ────────────────────────────────────────────────────────────────

val readPng(const val& file)
{
    return resultOf([&] {
        const Picture picture = pictureOf(elementsOf<std::uint8_t>(file));
        val object = val::object();
        object.set("width", picture.width);
        object.set("height", picture.height);
        object.set("pixels", copyInJavaScript("Uint8ClampedArray", picture.pixels));
        return object;
    });
}

val writePng(std::size_t width, std::size_t height, const val& pixels)
{
    return resultOf([&] {
        const Picture picture{width, height, elementsOf<Pixel>(pixels)};
        if (picture.pixels.size() != width * height) {
            throw std::invalid_argument("the pixels do not fill the picture");
        }
        return copyInJavaScript("Uint8Array", pngFileOf(picture));
    });
}

Shiny halvesNamed(const std::string& name)
{
    if (name == "head") {
        return Shiny::Head;
    }
    if (name == "body") {
        return Shiny::Body;
    }
    if (name == "both") {
        return Shiny::Both;
    }
    throw std::invalid_argument("the shiny halves are 'head', 'body' or 'both'");
}

val shinePixels(const val& pixels, const val& head, const val& body, const std::string& halves)
{
    return resultOf([&] { return copyInJavaScript("Uint8ClampedArray", shine(elementsOf<Pixel>(pixels), ruleOf(head), ruleOf(body), halvesNamed(halves))); });
}

// ─── Areas ───────────────────────────────────────────────────────────────────

// The place of a zone in a rule. A palette leaves out the zones that have no shade.
std::size_t placeInTheRule(const Zone& zone, const Palette& palette, const Rule& rule)
{
    auto shadesBefore = static_cast<std::size_t>(&zone - palette.zones().data()) + 1;
    const auto isTheOne = [&](const Rule::Zone& written) { return !written.shades.empty() && --shadesBefore == 0; };
    return static_cast<std::size_t>(std::ranges::find_if(rule.zones, isTheOne) - rule.zones.begin());
}

// Which zone each pixel looks like: { zones: [{ half: 'head', place: 0 }, ...], zoneOfEachPixel: Uint16Array }. In the array,
// 0 is a pixel that has no zone, 1 is one of the first zone of the list, 2 one of the second zone...
val findTheZones(const val& pixels, const val& head, const val& body)
{
    return resultOf([&] {
        const Drawing drawing(elementsOf<Pixel>(pixels));
        const Rule headRule = ruleOf(head);
        const Rule bodyRule = ruleOf(body);
        const Palette headPalette(headRule);
        const Palette bodyPalette(bodyRule);
        const Painter painter(drawing, headPalette, bodyPalette);

        val zones = val::array();
        std::vector<std::uint16_t> zoneOfEachColor(drawing.colorCount());
        std::uint16_t zoneNumber = 0;
        for (const Area& area : painter.areas()) {
            const bool isOfTheHead = headPalette.owns(area.zone());
            val zone = val::object();
            zone.set("half", isOfTheHead ? "head" : "body");
            zone.set("place", isOfTheHead ? placeInTheRule(area.zone(), headPalette, headRule) : placeInTheRule(area.zone(), bodyPalette, bodyRule));
            zones.call<void>("push", zone);
            ++zoneNumber;
            for (const ColorNumber color : area.colors()) {
                zoneOfEachColor[color] = zoneNumber;
            }
        }

        std::vector<std::uint16_t> zoneOfEachPixel;
        zoneOfEachPixel.reserve(drawing.numberOfEachPixel().size());
        for (const ColorNumber color : drawing.numberOfEachPixel()) {
            zoneOfEachPixel.push_back(zoneOfEachColor[color]);
        }
        val object = val::object();
        object.set("zones", zones);
        object.set("zoneOfEachPixel", val::global("Uint16Array").new_(emscripten::typed_memory_view(zoneOfEachPixel.size(), zoneOfEachPixel.data())));
        return object;
    });
}

}

EMSCRIPTEN_BINDINGS(pifshiny)
{
    emscripten::class_<RuleBook>("RuleBook")
        .constructor(+[](const std::string& files) { return resultOf([&] { return RuleBook(files); }); })
        .function("find", &find)
        .function("everyPokemon", &everyPokemon);

    emscripten::function("readRule", +[](const std::string& text) { return resultOf([&] { return objectOf(readRule(text)); }); });
    emscripten::function("textOf", +[](const val& rule) { return resultOf([&] { return textOf(ruleOf(rule)); }); });

    emscripten::function("distanceBetween", +[](const std::string& color, const std::string& otherColor) {
        return resultOf([&] { return colorOf(readColor(color)).distanceTo(colorOf(readColor(otherColor))); });
    });
    emscripten::function("shine", &shinePixels);
    emscripten::function("findTheZones", &findTheZones);

    emscripten::function("readPng", &readPng);
    emscripten::function("writePng", &writePng);
}
