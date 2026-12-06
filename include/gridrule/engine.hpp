#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace gridrule {

// Each board cell contains one symbol.
// '.' represents an empty cell. '?' has special meaning only inside a rule:
//   - in a match pattern: match any cell;
//   - in a replacement pattern: preserve the original cell.
struct Board {
    std::size_t width{};
    std::size_t height{};
    std::vector<char> cells;

    Board() = default;
    explicit Board(const std::vector<std::string>& rows);

    [[nodiscard]] char at(std::size_t x, std::size_t y) const;
    void set(std::size_t x, std::size_t y, char value);
    [[nodiscard]] std::vector<std::string> toRows() const;
    void print() const;
};

struct Rule {
    std::string name;
    std::vector<std::string> match;
    std::vector<std::string> replace;
};

// Applies a rule to the board.
//
// Matches are discovered against a snapshot of the board in row-major order.
// Overlapping matches are resolved greedily: the first accepted match reserves
// its rectangular region. All accepted replacements are committed together.
//
// Returns the number of accepted matches.
std::size_t applyRule(const Rule& rule, Board& board);

} // namespace gridrule
