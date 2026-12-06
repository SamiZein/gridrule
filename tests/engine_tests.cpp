#include "gridrule/engine.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void expect(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void testTwoDimensionalMatchAndReplacement() {
    gridrule::Board board({"P..", "..B"});
    const gridrule::Rule rule{
        "diagonal_reposition",
        {"P..", "..B"},
        {".P.", ".B."}
    };

    const std::size_t count = gridrule::applyRule(rule, board);
    expect(count == 1, "Expected one two-dimensional match.");
    expect(board.toRows() == std::vector<std::string>{".P.", ".B."},
           "Unexpected result after two-dimensional replacement.");
}

void testWildcardAndPreserve() {
    gridrule::Board board({"P.B"});
    const gridrule::Rule rule{
        "fill_middle",
        {"P?B"},
        {"?B?"}
    };

    const std::size_t count = gridrule::applyRule(rule, board);
    expect(count == 1, "Expected wildcard pattern to match.");
    expect(board.toRows() == std::vector<std::string>{"PBB"},
           "Replacement '?' should preserve the original cell.");
}

void testGreedyNonOverlappingMatches() {
    gridrule::Board board({"PPPP"});
    const gridrule::Rule rule{
        "pair_up",
        {"PP"},
        {"BB"}
    };

    const std::size_t count = gridrule::applyRule(rule, board);
    expect(count == 2, "Expected two non-overlapping matches.");
    expect(board.toRows() == std::vector<std::string>{"BBBB"},
           "Expected both accepted pairs to be replaced.");
}

void testPatternLargerThanBoard() {
    gridrule::Board board({"P"});
    const gridrule::Rule rule{
        "too_large",
        {"PP", "PP"},
        {"..", ".."}
    };
    expect(gridrule::applyRule(rule, board) == 0,
           "A pattern larger than the board should not match.");
}

} // namespace

int main() {
    try {
        testTwoDimensionalMatchAndReplacement();
        testWildcardAndPreserve();
        testGreedyNonOverlappingMatches();
        testPatternLargerThanBoard();
        std::cout << "All GridRule tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Test failure: " << error.what() << '\n';
        return 1;
    }
}
