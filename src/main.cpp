#include "gridrule/game_loader.hpp"

#include <exception>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    const std::string path = argc >= 2 ? argv[1] : "examples/repositioning.json";

    try {
        gridrule::GameDefinition game = gridrule::loadGameDefinition(path);

        std::cout << "Loaded: " << path << "\n\nObjects:\n";
        for (const auto& [symbol, name] : game.objects) {
            std::cout << "  " << symbol << " = " << name << '\n';
        }

        gridrule::Board board = game.levels.front();
        std::cout << "\nInitial level 0:\n";
        board.print();

        for (const gridrule::Rule& rule : game.rules) {
            const std::size_t count = gridrule::applyRule(rule, board);
            std::cout << "\nApplied rule '" << rule.name << "': " << count << " match(es)\n";
            board.print();
        }
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
