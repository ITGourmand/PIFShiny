#include "PIFShiny/RuleReader.hpp"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace PIFShiny {

namespace {

bool isBlank(char character)
{
    return character == ' ' || character == '\t' || character == '\r' || character == '\n';
}

bool isDigit(char character)
{
    return character >= '0' && character <= '9';
}

bool isHexadecimalDigit(char character)
{
    return isDigit(character) || (character >= 'a' && character <= 'f') || (character >= 'A' && character <= 'F');
}

// Ruby takes every character that is not ASCII for a letter.
bool isPartOfAName(char character)
{
    const bool isLetter = (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z');
    const bool isAscii = static_cast<unsigned char>(character) < 0x80;
    return isLetter || isDigit(character) || character == '_' || !isAscii;
}

class Reader {
public:
    explicit Reader(std::string_view wholeText)
        : text(wholeText)
    {
    }

    RulesOfAFile readEveryTable()
    {
        RulesOfAFile file;
        while (goToTheNextTable()) {
            while (!tryToRead('}')) {
                readAPokemon(file);
            }
        }
        return file;
    }

    Rule readTheOnlyRule()
    {
        RulesOfAFile file;
        readAPokemon(file);
        expectTheEnd();
        if (file.rules.empty()) {
            refuse("the colors are missing");
        }
        return std::move(file.rules.front());
    }

    Levels readTheOnlyColor()
    {
        const Levels color = readAColor();
        expectTheEnd();
        return color;
    }

private:
    // ─── A table ─────────────────────────────────────────────────────────────

    // A table starts with SHINY_ZONES = {
    bool goToTheNextTable()
    {
        while (!isAtTheEnd()) {
            if (tryToRead('=') && tryToRead('{')) {
                return true;
            }
            skipACharacter();
        }
        return false;
    }

    // CHARIZARD: { ... },   or   UNOWN_5: :UNOWN,
    void readAPokemon(RulesOfAFile& file)
    {
        std::string pokemon = readAName("the name of a Pokemon");
        expect(':');
        if (tryToRead(':')) {
            file.sameColors.push_back({std::move(pokemon), readAName("the name of another Pokemon")});
        } else {
            file.rules.push_back(readTheRuleOf(std::move(pokemon)));
        }
        expectACommaUnlessItIsTheLast();
    }

    // ─── A rule ──────────────────────────────────────────────────────────────

    Rule readTheRuleOf(std::string pokemon)
    {
        Rule rule;
        rule.pokemon = std::move(pokemon);
        expect('{');
        while (!tryToRead('}')) {
            readALine(rule);
        }
        return rule;
    }

    // orange: "#833118 > #313941, #CD5241 > #5A5A6A",
    void readALine(Rule& rule)
    {
        std::string title = readAName("the name of a zone");
        refuseIfAlreadyRead(title, rule);
        expect(':');
        std::vector<Rule::Shade> shades = readTheShades();
        if (title == titleOfTheLentShades) {
            rule.lends = std::move(shades);
        } else {
            rule.zones.push_back({std::move(title), std::move(shades)});
        }
        expectACommaUnlessItIsTheLast();
    }

    // Ruby would forget the first of two lines that have the same name.
    void refuseIfAlreadyRead(std::string_view title, const Rule& rule) const
    {
        const bool isAZone = std::ranges::contains(rule.zones, title, &Rule::Zone::name);
        const bool isTheLentShades = title == titleOfTheLentShades && !rule.lends.empty();
        if (isAZone || isTheLentShades) {
            refuse(rule.pokemon + " has two lines named " + std::string(title));
        }
    }

    std::vector<Rule::Shade> readTheShades()
    {
        std::vector<Rule::Shade> shades;
        const char quotationMark = readAQuotationMark();
        while (!tryToReadBetweenQuotationMarks(quotationMark)) {
            const Levels usual = readAColor();
            expectBetweenQuotationMarks('>');
            const Levels shiny = readAColor();
            shades.push_back({usual, shiny});
            tryToReadBetweenQuotationMarks(',');
        }
        return shades;
    }

    // Ruby has two kinds of them.
    char readAQuotationMark()
    {
        if (tryToRead('\'')) {
            return '\'';
        }
        expect('"');
        return '"';
    }

    // The # is only there to help the eye, and the editors that show the color.
    Levels readAColor()
    {
        skipBlanks();
        const std::size_t start = position + (startsWith('#') ? 1 : 0);
        const std::string_view digits = text.substr(start, lengthOfTheWordAt(start));
        if (digits.size() != 6 || !std::ranges::all_of(digits, isHexadecimalDigit)) {
            refuseWhatIsHere("a color like #EE8329");
        }
        position = start + digits.size();
        return {readALevel(digits.substr(0, 2)), readALevel(digits.substr(2, 2)), readALevel(digits.substr(4, 2))};
    }

    static std::uint8_t readALevel(std::string_view twoDigits)
    {
        std::uint8_t level = 0;
        std::from_chars(twoDigits.data(), twoDigits.data() + twoDigits.size(), level, 16);
        return level;
    }

    // ─── Its words and its signs ─────────────────────────────────────────────

    std::string readAName(std::string_view whatItIs)
    {
        skipBlanksAndComments();
        const std::size_t length = lengthOfTheWordAt(position);
        if (length == 0 || isDigit(text[position])) {
            refuseWhatIsHere(whatItIs);
        }
        const std::string_view name = text.substr(position, length);
        position += length;
        return std::string(name);
    }

    std::size_t lengthOfTheWordAt(std::size_t start) const
    {
        const std::string_view rest = text.substr(std::min(start, text.size()));
        return static_cast<std::size_t>(std::ranges::find_if_not(rest, isPartOfAName) - rest.begin());
    }

    bool tryToRead(char sign)
    {
        skipBlanksAndComments();
        return tryToReadHere(sign);
    }

    void expect(char sign)
    {
        if (!tryToRead(sign)) {
            refuseWhatIsHere(std::string("a ") + sign);
        }
    }

    // A comma is needed between two lines, not after the last one.
    void expectACommaUnlessItIsTheLast()
    {
        if (!tryToRead(',') && !startsWith('}') && !isAtTheEnd()) {
            refuseWhatIsHere("a comma");
        }
    }

    // There are no comments between quotation marks: a # starts a color there.
    bool tryToReadBetweenQuotationMarks(char sign)
    {
        skipBlanks();
        return tryToReadHere(sign);
    }

    void expectBetweenQuotationMarks(char sign)
    {
        if (!tryToReadBetweenQuotationMarks(sign)) {
            refuseWhatIsHere(std::string("a ") + sign);
        }
    }

    void expectTheEnd()
    {
        skipBlanksAndComments();
        if (!isAtTheEnd()) {
            refuse("nothing should follow, but there is " + whatIsHere());
        }
    }

    // ─── Its characters ──────────────────────────────────────────────────────

    bool isAtTheEnd() const { return position >= text.size(); }
    bool startsWith(char character) const { return !isAtTheEnd() && text[position] == character; }

    bool tryToReadHere(char sign)
    {
        const bool isHere = startsWith(sign);
        position += isHere ? 1 : 0;
        return isHere;
    }

    void skipACharacter() { position = std::min(position + 1, text.size()); }

    void skipBlanks()
    {
        while (!isAtTheEnd() && isBlank(text[position])) {
            ++position;
        }
    }

    void skipBlanksAndComments()
    {
        skipBlanks();
        while (startsWith('#')) {
            position = std::min(text.find('\n', position), text.size());
            skipBlanks();
        }
    }

    // ─── What is wrong ───────────────────────────────────────────────────────

    [[noreturn]] void refuse(const std::string& reason) const
    {
        const auto lineBreaksBefore = std::ranges::count(text.substr(0, std::min(position, text.size())), '\n');
        throw RuleError("line " + std::to_string(lineBreaksBefore + 1) + ": " + reason);
    }

    [[noreturn]] void refuseWhatIsHere(std::string_view whatIsMissing) const
    {
        refuse(std::string(whatIsMissing) + " is missing before " + whatIsHere());
    }

    std::string whatIsHere() const
    {
        constexpr std::size_t mostCharactersShown = 20;
        if (isAtTheEnd()) {
            return "the end of the text";
        }
        const std::string_view restOfTheLine = text.substr(position, text.find('\n', position) - position);
        return std::string(restOfTheLine.substr(0, mostCharactersShown));
    }

    std::string_view text;
    std::size_t position = 0;
};

}

RulesOfAFile readRules(std::string_view file)
{
    return Reader(file).readEveryTable();
}

Rule readRule(std::string_view text)
{
    return Reader(text).readTheOnlyRule();
}

Levels readColor(std::string_view text)
{
    return Reader(text).readTheOnlyColor();
}

}
