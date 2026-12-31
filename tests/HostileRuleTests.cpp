#include "tools/ShinyTesting.hpp"

#include <cstdint>
#include <iterator>
#include <random>
#include <string>
#include <string_view>

using namespace ShinyTesting;
using Testing::expectTrue;

// A rule is written by hand, on the web page too: whatever the text is, it is read or refused with a reason.
TEST_CASE(aTextWrittenAtRandomDoesNoHarm)
{
    constexpr std::string_view pieces[] = {"MEW", "pink", "lends", ": ", ":", "{", "}", "\"", "'", "#FF8BD5", "#FF8B", " > ", ">", ", ", "\n", "#", "= {", "é", "\0", "9"};
    std::mt19937 random(1);
    int readCount = 0;
    for (int trial = 0; trial < 50'000; ++trial) {
        std::string text = trial % 2 == 0 ? "T = { MEW: { pink: \"" : "";
        for (std::uint32_t piece = 0; piece < random() % 14; ++piece) {
            text += pieces[random() % std::size(pieces)];
        }
        try {
            readCount += static_cast<int>(readRules(text).rules.size());
        } catch (const RuleError& error) {
            expectTrue(std::string_view(error.what()).starts_with("line "), text);
        }
    }
    expectTrue(readCount > 0, "some of them are rules");
}
