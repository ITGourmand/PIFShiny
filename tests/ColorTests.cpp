#include "PIFShiny/Color.hpp"
#include "PIFShiny/Eye.hpp"
#include "tools/ShinyTesting.hpp"

#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>

using namespace ShinyTesting;
using Testing::expectEqual;
using Testing::expectTrue;

namespace {

Color seen(std::string_view code)
{
    return colorOf(readColor(code));
}

std::string mixOf(std::string_view first, std::string_view second)
{
    return codeOf(levelsOf(seen(first).mixedWith(seen(second))));
}

}

TEST_CASE(everyLevelComesBackFromWhatTheEyeSees)
{
    for (int level = 0; level < 256; ++level) {
        const auto one = static_cast<std::uint8_t>(level);
        const auto other = static_cast<std::uint8_t>(level * 7 + 3);
        for (const Levels levels : {Levels{one, one, one}, Levels{one, 0, other}, Levels{255, one, other}, Levels{other, one, 128}}) {
            expectEqual(codeOf(levelsOf(colorOf(levels))), codeOf(levels));
        }
    }
}

TEST_CASE(theEyeSeesLightnessAndTints)
{
    expectTrue(std::abs(seen("#000000").lightness) < 0.001 && std::abs(seen("#FFFFFF").lightness - 1) < 0.001, "from black to white");
    expectTrue(seen("#808080").vividness() < 0.001, "a grey has no tint");
    expectTrue(seen("#FF0000").redSide > 0.1 && seen("#00FF00").redSide < -0.1, "red is on the red side, green is on the other one");
    expectTrue(seen("#FFFF00").yellowSide > 0.1 && seen("#0000FF").yellowSide < -0.1, "yellow is on the yellow side, blue is on the other one");
}

TEST_CASE(closeColorsLookTheSame)
{
    expectTrue(seen("#EE8329").looksLike(seen("#EE8B31")), "two close oranges");
    expectTrue(!seen("#EE8329").looksLike(seen("#837B94")), "an orange and a grey");
    expectTrue(seen("#101010").isAlmostBlack() && !seen("#4A4A4A").isAlmostBlack(), "the lines of a drawing are almost black");
}

TEST_CASE(lightAndDarkGreenHaveTheSameTint)
{
    expectTrue(seen("#83D54A").hasTheTintOf(seen("#317300")), "light green and dark green");
    expectTrue(!seen("#83D54A").hasTheTintOf(seen("#EED531")), "green and yellow");
}

TEST_CASE(theMixOfTwoColorsIsAsVividAsThem)
{
    expectEqual(mixOf("#837B94", "#837B94"), "#837B94");
    expectEqual(mixOf("#000000", "#FFFFFF"), "#636363");
    const double vividness = seen("#D03030").mixedWith(seen("#30A030")).vividness();
    expectTrue(vividness > seen("#806830").vividness(), "red and green do not give a dull brown");
}
