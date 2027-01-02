#include "tools/ShinyTesting.hpp"

#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <vector>

using namespace ShinyTesting;
using Testing::expectEqual;
using Testing::expectTrue;

namespace {

constexpr std::string_view charizard = R"(  CHARIZARD: {
    orange: "#833118 > #313941, #CD5241 > #5A5A6A, #EE8329 > #837B94",
    teal:   "#084152 > #831029, #207394 > #BD2041",
    black:  "#000000 > #000000",
    lends:  "#EE8329 > #837B94, #084152 > #831029",
  },
)";

std::string whyIsRefused(std::string_view text)
{
    try {
        return std::format("{} is accepted", readRule(text).pokemon);
    } catch (const RuleError& error) {
        return error.what();
    }
}

}

TEST_CASE(aRuleHoldsWhatIsWritten)
{
    const Rule rule = readRule(charizard);
    expectEqual(rule.pokemon, "CHARIZARD");
    expectEqual(rule.zones.size(), std::size_t{3});
    expectEqual(rule.zones[1].name, "teal");
    expectEqual(rule.zones[0].shades.size(), std::size_t{3});
    expectEqual(codeOf(rule.zones[0].shades[2].usual), "#EE8329");
    expectEqual(codeOf(rule.zones[0].shades[2].shiny), "#837B94");
    expectTrue(rule.lends == std::vector<Rule::Shade>{rule.zones[0].shades[2], rule.zones[1].shades[0]}, "the lent shades keep their order");
}

TEST_CASE(aRuleIsWrittenLikeInTheFileOfTheGame)
{
    expectEqual(textOf(readRule(charizard)), charizard);
    expectEqual(textOf(Rule{"MISSINGNO", {}, {}}), "  MISSINGNO: {\n  },\n");
}

TEST_CASE(aRuleCanBeWrittenInManyWays)
{
    const Rule rule = readRule(charizard);
    expectTrue(readRule("CHARIZARD:{lends:'EE8329>837B94 084152>831029',orange:'833118>313941,cd5241>5a5a6a,ee8329>837b94',teal:'084152>831029,207394>bd2041',black:'000000>000000'}") == rule,
        "on one line, without the #, in small letters, with other quotation marks");
    expectTrue(readRule("# the starter\nCHARIZARD: { # Dracaufeu\n orange: \"#833118 > #313941, #CD5241 > #5A5A6A, #EE8329 > #837B94,\",\n teal: \"#084152 > #831029, #207394 > #BD2041\",\n"
                        " black: \"#000000 > #000000\", # its lines\n lends: \"#EE8329 > #837B94, #084152 > #831029\"\n}")
            == rule,
        "with comments");
}

TEST_CASE(aRuleThatIsNotWellWrittenIsRefusedWithItsLine)
{
    expectEqual(whyIsRefused(""), "line 1: the name of a Pokemon is missing before the end of the text");
    expectEqual(whyIsRefused("MEW { }"), "line 1: a : is missing before { }");
    expectEqual(whyIsRefused("MEW: {\n  pink \"#FF8BD5 > #6AC5F6\",\n}"), "line 2: a : is missing before \"#FF8BD5 > #6AC5F6\",");
    expectEqual(whyIsRefused("MEW: {\n  pink: \"#FF8BD > #6AC5F6\",\n}"), "line 2: a color like #EE8329 is missing before #FF8BD > #6AC5F6\",");
    expectEqual(whyIsRefused("MEW: {\n  pink: \"#FF8BD50 > #6AC5F6\",\n}"), "line 2: a color like #EE8329 is missing before #FF8BD50 > #6AC5F6\",");
    expectEqual(whyIsRefused("MEW: {\n  pink: \"#FF8BD5 = #6AC5F6\",\n}"), "line 2: a > is missing before = #6AC5F6\",");
    expectEqual(whyIsRefused("MEW: {\n  pink: \"#FF8BD5 > #6AC5F6\"\n  blue: \"\",\n}"), "line 3: a comma is missing before blue: \"\",");
    expectEqual(whyIsRefused("MEW: {\n  pink: \"\",\n  pink: \"\",\n}"), "line 3: MEW has two lines named pink");
    expectEqual(whyIsRefused("MEW: {\n  pink: \"#FF8BD5 > #6AC5F6"), "line 2: a color like #EE8329 is missing before the end of the text");
    expectEqual(whyIsRefused("MEW: {\n}, MEWTWO: {}"), "line 2: nothing should follow, but there is MEWTWO: {}");
    expectEqual(whyIsRefused("MEW: :MEWTWO"), "line 1: the colors are missing");
}

TEST_CASE(everyRuleOfTheGameIsReadAndWrittenBackTheSame)
{
    for (const std::string_view path : {"assets/SHINY_ZONES.rb", "assets/SHINY_ZONES_NOT_YET_IN_THE_GAME.rb"}) {
        const std::string file = contentOf(std::string(path));
        const std::vector<Rule> rules = readRules(file).rules;
        expectTrue(rules.size() > 500, "hundreds of Pokemon");
        for (const Rule& rule : rules) {
            expectTrue(file.contains(textOf(rule)), rule.pokemon);
        }
    }
}

TEST_CASE(theBookHasEveryPokemon)
{
    const RuleBook& rules = rulesOfTheGame();
    expectTrue(rules.everyPokemon().size() > 1'500, "with those that are not yet in the game");
    expectEqual(rules.find("CHARIZARD")->pokemon, "CHARIZARD");
    expectTrue(rules.find("CHARIZARD")->zones != rules.find("GARCHOMP")->zones, "with its own colors");
    expectTrue(rules.find("CHARIZARDO") == nullptr, "it does not make them up");
}

TEST_CASE(aPokemonCanHaveTheColorsOfAnotherOne)
{
    const Rule& unown = *rulesOfTheGame().find("UNOWN");
    const Rule& otherLetter = *rulesOfTheGame().find("UNOWN_5");
    expectEqual(otherLetter.pokemon, "UNOWN_5");
    expectTrue(otherLetter.zones == unown.zones && otherLetter.lends == unown.lends, "the same colors");
}

TEST_CASE(theBookKeepsTheFirstRuleOfAPokemon)
{
    const RuleBook rules("SHINY_ZONES = { MEW: { pink: '#FF8BD5 > #6AC5F6' } }\n"
                         "OTHERS = { MEW: { pink: '#000000 > #FFFFFF' }, MEWTWO: :MEW, MISSINGNO: :NOBODY }\n"
                         "OTHERS.each { |name, zones| SHINY_ZONES[name] ||= zones }");
    expectEqual(codeOf(rules.find("MEW")->zones[0].shades[0].shiny), "#6AC5F6");
    expectEqual(codeOf(rules.find("MEWTWO")->zones[0].shades[0].shiny), "#6AC5F6");
    expectTrue(rules.find("MISSINGNO") == nullptr, "the other one is nowhere");
}
