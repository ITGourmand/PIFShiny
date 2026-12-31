#include "PIFShiny/PIFShiny.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <print>
#include <random>
#include <string_view>
#include <vector>

namespace {

using namespace PIFShiny;

constexpr std::string_view charizard = R"(CHARIZARD: {
    orange: "#833118 > #313941, #CD5241 > #5A5A6A, #EE8329 > #837B94, #F6A462 > #A49CB4",
    teal:   "#084152 > #831029, #207394 > #BD2041",
    yellow: "#F6D562 > #F6D562, #FFFFFF > #FFFFFF",
    black:  "#000000 > #000000",
    lends:  "#EE8329 > #837B94, #084152 > #831029",
},)";

constexpr std::string_view garchomp = R"(GARCHOMP: {
    blue:   "#292952 > #523A7B, #41418B > #7B529C, #6262A4 > #9C73B4",
    red:    "#A42929 > #BD6231, #DE4141 > #E68B41",
    yellow: "#C58B10 > #C58B10, #F6CD41 > #F6CD41",
    black:  "#101010 > #101010",
    lends:  "#41418B > #7B529C, #DE4141 > #E68B41",
},)";

// Runs of the usual colors of both, and of colors that are close to them, as in a sprite.
Picture spriteOf(const Rule& head, const Rule& body, std::size_t side)
{
    std::mt19937 random(1);
    std::vector<Levels> colors;
    for (const Rule* const rule : {&head, &body}) {
        for (const Rule::Zone& zone : rule->zones) {
            for (const Rule::Shade& shade : zone.shades) {
                colors.push_back(shade.usual);
                colors.push_back({shade.usual.red, static_cast<std::uint8_t>(shade.usual.green / 2 + 40), shade.usual.blue});
            }
        }
    }
    Picture sprite{side, side, {}};
    while (sprite.pixels.size() < side * side) {
        const Pixel pixel = random() % 3 == 0 ? Pixel{} : Pixel{colors[random() % colors.size()], 255};
        sprite.pixels.insert(sprite.pixels.end(), std::min(1 + random() % (side / 10), side * side - sprite.pixels.size()), pixel);
    }
    return sprite;
}

template <typename Work>
void measure(std::string_view title, int turnCount, const Work& work)
{
    std::size_t total = 0;
    const auto start = std::chrono::steady_clock::now();
    for (int turn = 0; turn < turnCount; ++turn) {
        total += work();
    }
    const std::chrono::duration<double, std::micro> duration = std::chrono::steady_clock::now() - start;
    std::println("  {:<34} {:7.1f} us{}", title, duration.count() / turnCount, total == 0 ? " (nothing was done)" : "");
}

}

int main()
{
    const Rule head = readRule(charizard);
    const Rule body = readRule(garchomp);
    for (const std::size_t side : {std::size_t{96}, std::size_t{288}}) {
        const Picture sprite = spriteOf(head, body, side);
        const std::vector<std::uint8_t> file = pngFileOf(sprite);
        std::println("a sprite of {} x {} pixels", side, side);
        measure("its shiny picture", 2'000, [&] { return shine(sprite, head, body, Shiny::Both).pixels.size(); });
        measure("read from a PNG file", 500, [&] { return pictureOf(file).pixels.size(); });
        measure("written to a PNG file", 500, [&] { return pngFileOf(sprite).size(); });
    }
}
