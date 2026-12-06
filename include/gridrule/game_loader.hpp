#pragma once

#include "gridrule/engine.hpp"

#include <map>
#include <string>
#include <vector>

namespace gridrule {

struct GameDefinition {
    std::map<char, std::string> objects;
    std::vector<Board> levels;
    std::vector<Rule> rules;
};

// Loads and validates a GridRule game definition from a JSON file.
// Throws std::runtime_error if parsing or validation fails.
GameDefinition loadGameDefinition(const std::string& path);

} // namespace gridrule
