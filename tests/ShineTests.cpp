#include "tools/ShinyTesting.hpp"

#include <cstddef>
#include <initializer_list>
#include <map>
#include <string>
#include <string_view>
#include <vector>

using namespace ShinyTesting;
using Testing::expectEqual;
using Testing::expectTrue;

namespace {

const Rule fox = readRule(R"(FOX: {
    orange: "#CD5241 > #5A5A6A, #EE8329 > #837B94",
    black:  "#101010 > #101010",
    lends:  "#EE8329 > #837B94",
},)");

const Rule frog = readRule(R"(FROG: {
    green: "#317300 > #6A2039, #6AAC31 > #AC4173",
    white: "#E6E6E6 > #F6E6A4",
    black: "#101010 > #101010",
    lends: "#6AAC31 > #AC4173, #E6E6E6 > #F6E6A4",
},)");

const Rule tree = readRule(R"(TREE: {
    brown: "#735738 > #A6A6A6",
    green: "#007541 > #B33636",
    black: "#101010 > #101010, #393636 > #393636",
    white: "#E6E6E6 > #E6E6E6",
    lends: "#735738 > #A6A6A6, #007541 > #B33636",
},)");

const Rule owl = readRule(R"(OWL: {
    yellow: "#EEC54A > #F6E6A4",
    blue:   "#395A9C > #313139",
    lends:  "#EEC54A > #F6E6A4, #395A9C > #313139",
},)");

const Rule moon = readRule(R"(MOON: {
    yellow: "#EEC54A > #F6E6A4",
    lends:  "#EEC54A > #F6E6A4",
},)");

// Its shadows do not have the tint of its body: orange and yellow, or violet and blue when it is shiny.
const Rule star = readRule(R"(STAR: {
    yellow: "#C58B18 > #6A4183, #FFE673 > #7BBDE6",
    lends:  "#FFE673 > #7BBDE6",
},)");

const Rule comet = readRule(R"(COMET: {
    red:   "#CD2920 > #31A494",
    lends: "#FFE673 > #7BBDE6",
},)");

const Rule nobody{"NOBODY", {}, {}};

// The drawings of these tests: # is a line, o and O the shades of the fox, g and G those of the frog, w its belly,
// t the trunk of the tree, l its leaves, b its black mouth.
const std::map<char, std::string_view> usualColors = {
    {'#', "#101010"}, {'o', "#EE8329"}, {'O', "#CD5241"}, {'g', "#6AAC31"}, {'G', "#317300"}, {'w', "#E6E6E6"}, {'t', "#735738"}, {'l', "#007541"}, {'b', "#393636"},
};

using Rows = std::initializer_list<std::string_view>;

constexpr Rows foxHeadOnFrogBody = {
    "...#######...",
    "..#ooooooo#..",
    ".#ooooooooO#.",
    ".#oooooooOO#.",
    "..#gggggwG#..",
    ".#ggggggwwG#.",
    ".#gggggwwGG#.",
    "...#######...",
};

constexpr Rows onlyTheColorsOfTheFrog = {
    "...#######...",
    "..#ggggggg#..",
    ".#ggggggggG#.",
    ".#gggggggGG#.",
    "..#gggggwG#..",
    ".#ggggggwwG#.",
    ".#gggggwwGG#.",
    "...#######...",
};

std::string shinyColorOf(std::string_view letter, Rows rows, const Rule& head, const Rule& body, Shiny halves)
{
    return colorAt(letter, shine(pictureOf(usualColors, rows), head, body, halves), rows);
}

}

TEST_CASE(aShinyHeadGivesItsColorsToTheHead)
{
    expectEqual(shinyColorOf("o", foxHeadOnFrogBody, fox, frog, Shiny::Head), "#837B94");
    expectEqual(shinyColorOf("O", foxHeadOnFrogBody, fox, frog, Shiny::Head), "#5A5A6A");
    expectEqual(shinyColorOf("g", foxHeadOnFrogBody, fox, frog, Shiny::Head), "#6AAC31");
    expectEqual(shinyColorOf("w", foxHeadOnFrogBody, fox, frog, Shiny::Head), "#E6E6E6");
}

TEST_CASE(aShinyBodyGivesItsColorsToTheBody)
{
    expectEqual(shinyColorOf("o", foxHeadOnFrogBody, fox, frog, Shiny::Body), "#EE8329");
    expectEqual(shinyColorOf("g", foxHeadOnFrogBody, fox, frog, Shiny::Body), "#AC4173");
    expectEqual(shinyColorOf("G", foxHeadOnFrogBody, fox, frog, Shiny::Body), "#6A2039");
    expectEqual(shinyColorOf("w", foxHeadOnFrogBody, fox, frog, Shiny::Body), "#F6E6A4");
}

TEST_CASE(bothShinyHalvesGiveTheirColors)
{
    expectEqual(shinyColorOf("o", foxHeadOnFrogBody, fox, frog, Shiny::Both), "#837B94");
    expectEqual(shinyColorOf("g", foxHeadOnFrogBody, fox, frog, Shiny::Both), "#AC4173");
}

TEST_CASE(theLinesStayBlack)
{
    for (const Shiny halves : {Shiny::Head, Shiny::Body, Shiny::Both}) {
        expectEqual(shinyColorOf("#", foxHeadOnFrogBody, fox, frog, halves), "#101010");
    }
}

TEST_CASE(aColorThatIsNotInTheRuleFollowsTheClosestOne)
{
    const Picture picture = pictureOf({{'o', "#EE8329"}, {'l', "#F69339"}, {'d', "#DE7318"}}, {"ooold"});
    const Picture shinyPicture = shine(picture, fox, fox, Shiny::Both);
    expectEqual(codeOf(shinyPicture.pixels[0].levels), "#837B94");
    expectEqual(codeOf(shinyPicture.pixels[3].levels), "#8E86A0");
    expectEqual(codeOf(shinyPicture.pixels[4].levels), "#756D85");
}

TEST_CASE(aHalfThatNobodyWouldSeeLendsItsColors)
{
    expectEqual(shinyColorOf("g", onlyTheColorsOfTheFrog, fox, frog, Shiny::Head), "#837B94");
    expectEqual(shinyColorOf("#", onlyTheColorsOfTheFrog, fox, frog, Shiny::Head), "#101010");
    expectEqual(shinyColorOf("w", onlyTheColorsOfTheFrog, fox, frog, Shiny::Head), "#E6E6E6");
    expectEqual(shinyColorOf("g", onlyTheColorsOfTheFrog, fox, frog, Shiny::Body), "#AC4173");
}

TEST_CASE(theShadowsOfAPartTakeTheDarkShadeOfTheLentZone)
{
    expectEqual(shinyColorOf("g", onlyTheColorsOfTheFrog, star, frog, Shiny::Head), "#7BBDE6");
    expectEqual(shinyColorOf("G", onlyTheColorsOfTheFrog, star, frog, Shiny::Head), "#7C5396");
}

TEST_CASE(aLentColorThatIsInNoZoneIsLentAlone)
{
    expectEqual(shinyColorOf("g", onlyTheColorsOfTheFrog, comet, frog, Shiny::Head), "#7BBDE6");
    expectEqual(shinyColorOf("G", onlyTheColorsOfTheFrog, comet, frog, Shiny::Head), "#4284AA");
}

// The first color goes to the trunk, the black mouth does not want the second one, which is light: the leaves take it.
TEST_CASE(aBlackPartStaysBlack)
{
    static constexpr Rows aTreeWithABlackMouth = {"tttttttt", "ttbbbbtt", "ttbbbbtt", "tttlllll"};
    expectEqual(shinyColorOf("t", aTreeWithABlackMouth, tree, frog, Shiny::Body), "#AC4173");
    expectEqual(shinyColorOf("b", aTreeWithABlackMouth, tree, frog, Shiny::Body), "#393636");
    expectEqual(shinyColorOf("l", aTreeWithABlackMouth, tree, frog, Shiny::Body), "#F6E6A4");
}

// The snow does not want the second color, which is black: the leaves take it.
TEST_CASE(aLightPartDoesNotBecomeBlack)
{
    static constexpr Rows aTreeWithSnow = {"wwwwwwww", "ttttwwww", "tttttttt", "tttlllll"};
    expectEqual(shinyColorOf("t", aTreeWithSnow, tree, owl, Shiny::Body), "#F6E6A4");
    expectEqual(shinyColorOf("w", aTreeWithSnow, tree, owl, Shiny::Body), "#E6E6E6");
    expectEqual(shinyColorOf("l", aTreeWithSnow, tree, owl, Shiny::Body), "#313139");
}

TEST_CASE(aDrawingThatIsMostlyBlackShowsTheShinyToo)
{
    static constexpr Rows moreThanItsMouthIsBlack = {"bbbbbbbb", "bbbbtttt", "tttttttt"};
    expectEqual(shinyColorOf("b", moreThanItsMouthIsBlack, tree, moon, Shiny::Body), "#393636");
    expectEqual(shinyColorOf("t", moreThanItsMouthIsBlack, tree, moon, Shiny::Body), "#F6E6A4");

    static constexpr Rows almostEverythingIsBlack = {"bbbbbbbb", "bbbbbbbb", "bbbbbttt"};
    expectEqual(shinyColorOf("b", almostEverythingIsBlack, tree, moon, Shiny::Body), "#F6E6A4");
}

// The middle between the grey that the fox lends and the pink of the frog.
TEST_CASE(aColorThatBothHalvesChangeIsTheirMix)
{
    expectEqual(shinyColorOf("g", onlyTheColorsOfTheFrog, fox, frog, Shiny::Both), "#9D5F84");
}

TEST_CASE(aPokemonFusedWithItselfShinesAsAWhole)
{
    const Picture picture = pictureOf(usualColors, onlyTheColorsOfTheFrog);
    const Picture shinyPicture = shine(picture, frog, frog, Shiny::Both);
    expectTrue(shine(picture, frog, frog, Shiny::Head) == shinyPicture, "whatever its shiny half is");
    expectTrue(shine(picture, frog, frog, Shiny::Body) == shinyPicture, "whatever its shiny half is");
    expectTrue(shine(picture, frog, Rule(frog), Shiny::Head) == shinyPicture, "even when its rule is given twice");
    expectEqual(colorAt("w", shinyPicture, onlyTheColorsOfTheFrog), "#F6E6A4");
}

TEST_CASE(aRuleWithoutColorsChangesNothing)
{
    const Picture picture = pictureOf(usualColors, foxHeadOnFrogBody);
    expectTrue(shine(picture, nobody, nobody, Shiny::Both) == picture, "there is no color at all");
    expectTrue(shine(picture, nobody, frog, Shiny::Head) == picture, "the shiny half has none");
    expectTrue(shine(picture, Rule{"MEW", {{"pink", {}}}, {}}, nobody, Shiny::Head) == picture, "its zone is empty");
    expectEqual(shinyColorOf("g", foxHeadOnFrogBody, nobody, frog, Shiny::Both), "#AC4173");
}

TEST_CASE(anInvisiblePixelStaysAsItIs)
{
    Picture picture = pictureOf(usualColors, foxHeadOnFrogBody);
    picture.pixels[0] = pixelOf("#EE8329", 0);
    picture.pixels[1] = pixelOf("#EE8329", 90);
    const Picture shinyPicture = shine(picture, fox, frog, Shiny::Both);
    expectTrue(shinyPicture.pixels[0] == picture.pixels[0], "nobody sees it");
    expectTrue(shinyPicture.pixels[1] == pixelOf("#837B94", 90), "a transparent one stays as transparent as before");
}

TEST_CASE(aPictureCanBeEmpty)
{
    expectTrue(shine(Picture{}, fox, frog, Shiny::Both) == Picture{}, "nothing to paint");
    const Picture invisible{2, 2, std::vector<Pixel>(4)};
    expectTrue(shine(invisible, fox, frog, Shiny::Both) == invisible, "nothing to see");
}

// The game shows its sprites three times as large as they are drawn.
TEST_CASE(theSizeOfASpriteChangesNothing)
{
    const Picture small = pictureOf(usualColors, onlyTheColorsOfTheFrog);
    Picture large{small.width * 3, small.height * 3, {}};
    for (std::size_t place = 0; place < large.width * large.height; ++place) {
        large.pixels.push_back(small.pixels[place / large.width / 3 * small.width + place % large.width / 3]);
    }
    for (const Shiny halves : {Shiny::Head, Shiny::Body, Shiny::Both}) {
        const Picture shinySmall = shine(small, fox, frog, halves);
        const Picture shinyLarge = shine(large, fox, frog, halves);
        for (std::size_t place = 0; place < shinyLarge.pixels.size(); ++place) {
            expectTrue(shinyLarge.pixels[place] == shinySmall.pixels[place / large.width / 3 * small.width + place % large.width / 3], "the same colors at the same places");
        }
    }
}
