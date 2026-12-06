#include "gridrule/game_loader.hpp"
#include "gridrule/minijson.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace gridrule {
namespace {

using minijson::Value;

const Value& required(const Value::Object& object, const std::string& key, const std::string& context) {
    const auto it = object.find(key);
    if (it == object.end()) throw std::runtime_error(context + " is missing required field '" + key + "'.");
    return it->second;
}

std::string requiredString(const Value::Object& object, const std::string& key, const std::string& context) {
    try {
        return required(object, key, context).asString();
    } catch (const std::runtime_error& error) {
        throw std::runtime_error(context + "." + key + ": " + error.what());
    }
}

std::vector<std::string> stringArray(const Value& value, const std::string& context) {
    Value::Array array;
    try {
        array = value.asArray();
    } catch (const std::runtime_error& error) {
        throw std::runtime_error(context + ": " + error.what());
    }

    std::vector<std::string> result;
    result.reserve(array.size());
    for (std::size_t i = 0; i < array.size(); ++i) {
        try {
            result.push_back(array[i].asString());
        } catch (const std::runtime_error& error) {
            throw std::runtime_error(context + "[" + std::to_string(i) + "]: " + error.what());
        }
    }
    return result;
}

void validatePattern(const std::vector<std::string>& rows,
                     const std::map<char, std::string>& objects,
                     const std::string& context,
                     bool isMatch) {
    if (rows.empty() || rows.front().empty()) throw std::runtime_error(context + " cannot be empty.");
    const std::size_t expectedWidth = rows.front().size();
    for (std::size_t y = 0; y < rows.size(); ++y) {
        if (rows[y].size() != expectedWidth) {
            throw std::runtime_error(context + " must be rectangular; row " + std::to_string(y) + " has a different width.");
        }
        for (std::size_t x = 0; x < rows[y].size(); ++x) {
            const char symbol = rows[y][x];
            if (symbol == '.' || (isMatch && symbol == '?') || (!isMatch && symbol == '?')) continue;
            if (!objects.contains(symbol)) {
                throw std::runtime_error(context + " uses undeclared object symbol '" + std::string(1, symbol) + "'.");
            }
        }
    }
}

} // namespace

GameDefinition loadGameDefinition(const std::string& path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Could not open game definition: " + path);

    std::ostringstream buffer;
    buffer << input.rdbuf();
    const Value root = minijson::parse(buffer.str());
    const Value::Object& rootObject = root.asObject();

    GameDefinition game;

    const auto objectsIt = rootObject.find("objects");
    if (objectsIt == rootObject.end()) throw std::runtime_error("game is missing required field 'objects'.");
    const Value::Object& objectDefinitions = objectsIt->second.asObject();
    for (const auto& [symbolText, definition] : objectDefinitions) {
        if (symbolText.size() != 1) {
            throw std::runtime_error("Object keys must be exactly one byte/symbol: '" + symbolText + "'.");
        }
        const char symbol = symbolText.front();
        if (symbol == '.' || symbol == '?') {
            throw std::runtime_error("Object symbols '.' and '?' are reserved by the rule format.");
        }
        const std::string name = definition.asString();
        if (name.empty()) throw std::runtime_error("Object '" + symbolText + "' has an empty name.");
        game.objects.emplace(symbol, name);
    }

    const auto levelsIt = rootObject.find("levels");
    if (levelsIt == rootObject.end()) throw std::runtime_error("game is missing required field 'levels'.");
    const Value::Array& levelDefinitions = levelsIt->second.asArray();
    if (levelDefinitions.empty()) throw std::runtime_error("game.levels must contain at least one level.");
    game.levels.reserve(levelDefinitions.size());
    for (std::size_t levelIndex = 0; levelIndex < levelDefinitions.size(); ++levelIndex) {
        const std::string context = "game.levels[" + std::to_string(levelIndex) + "]";
        Board board(stringArray(levelDefinitions[levelIndex], context));
        for (std::size_t y = 0; y < board.height; ++y) {
            for (std::size_t x = 0; x < board.width; ++x) {
                const char symbol = board.at(x, y);
                if (symbol != '.' && !game.objects.contains(symbol)) {
                    throw std::runtime_error(context + " uses undeclared object symbol '" + std::string(1, symbol) + "'.");
                }
            }
        }
        game.levels.push_back(std::move(board));
    }

    const auto rulesIt = rootObject.find("rules");
    if (rulesIt == rootObject.end()) throw std::runtime_error("game is missing required field 'rules'.");
    const Value::Array& ruleDefinitions = rulesIt->second.asArray();
    game.rules.reserve(ruleDefinitions.size());
    for (std::size_t i = 0; i < ruleDefinitions.size(); ++i) {
        const std::string context = "game.rules[" + std::to_string(i) + "]";
        const Value::Object& ruleObject = ruleDefinitions[i].asObject();
        Rule rule;
        rule.name = requiredString(ruleObject, "name", context);
        rule.match = stringArray(required(ruleObject, "match", context), context + ".match");
        rule.replace = stringArray(required(ruleObject, "replace", context), context + ".replace");

        validatePattern(rule.match, game.objects, context + ".match", true);
        validatePattern(rule.replace, game.objects, context + ".replace", false);
        if (rule.match.size() != rule.replace.size() || rule.match.front().size() != rule.replace.front().size()) {
            throw std::runtime_error(context + " match and replace patterns must have identical dimensions.");
        }
        game.rules.push_back(std::move(rule));
    }

    return game;
}

} // namespace gridrule
