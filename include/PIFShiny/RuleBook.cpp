#include "PIFShiny/RuleBook.hpp"

#include "PIFShiny/RuleReader.hpp"

#include <utility>

namespace PIFShiny {

RuleBook::RuleBook(std::string_view files)
{
    RulesOfAFile file = readRules(files);
    for (Rule& rule : file.rules) {
        std::string pokemon = rule.pokemon;
        rules.try_emplace(std::move(pokemon), std::move(rule));
    }
    for (const SameColors& same : file.sameColors) {
        if (const Rule* const other = find(same.otherPokemon)) {
            Rule rule = *other;
            rule.pokemon = same.pokemon;
            rules.try_emplace(same.pokemon, std::move(rule));
        }
    }
}

const Rule* RuleBook::find(std::string_view pokemon) const
{
    const auto found = rules.find(pokemon);
    return found == rules.end() ? nullptr : &found->second;
}

std::vector<std::string> RuleBook::everyPokemon() const
{
    std::vector<std::string> names;
    names.reserve(rules.size());
    for (const auto& [pokemon, rule] : rules) {
        names.push_back(pokemon);
    }
    return names;
}

}
