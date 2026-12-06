#include "gridrule/engine.hpp"

#include <iostream>
#include <stdexcept>
#include <utility>

namespace gridrule {

Board::Board(const std::vector<std::string>& rows) {
    if (rows.empty()) throw std::invalid_argument("A board must contain at least one row.");
    width = rows.front().size();
    height = rows.size();
    if (width == 0) throw std::invalid_argument("A board row cannot be empty.");

    cells.reserve(width * height);
    for (const std::string& row : rows) {
        if (row.size() != width) {
            throw std::invalid_argument("All board rows must have the same width.");
        }
        cells.insert(cells.end(), row.begin(), row.end());
    }
}

char Board::at(std::size_t x, std::size_t y) const {
    if (x >= width || y >= height) throw std::out_of_range("Board coordinate is out of range.");
    return cells[y * width + x];
}

void Board::set(std::size_t x, std::size_t y, char value) {
    if (x >= width || y >= height) throw std::out_of_range("Board coordinate is out of range.");
    cells[y * width + x] = value;
}

std::vector<std::string> Board::toRows() const {
    std::vector<std::string> rows;
    rows.reserve(height);
    for (std::size_t y = 0; y < height; ++y) {
        rows.emplace_back(cells.begin() + static_cast<std::ptrdiff_t>(y * width),
                          cells.begin() + static_cast<std::ptrdiff_t>((y + 1) * width));
    }
    return rows;
}

void Board::print() const {
    for (const std::string& row : toRows()) std::cout << row << '\n';
}

namespace {

struct MatchPosition {
    std::size_t x{};
    std::size_t y{};
};

void validateRuleShape(const Rule& rule) {
    if (rule.match.empty() || rule.match.front().empty()) {
        throw std::invalid_argument("Rule '" + rule.name + "' has an empty match pattern.");
    }
    if (rule.match.size() != rule.replace.size()) {
        throw std::invalid_argument("Rule '" + rule.name + "' has different match/replacement heights.");
    }

    const std::size_t width = rule.match.front().size();
    for (std::size_t y = 0; y < rule.match.size(); ++y) {
        if (rule.match[y].size() != width || rule.replace[y].size() != width) {
            throw std::invalid_argument("Rule '" + rule.name + "' must use rectangular, equal-sized patterns.");
        }
    }
}

bool matchesAt(const Rule& rule, const Board& snapshot, std::size_t originX, std::size_t originY) {
    for (std::size_t patternY = 0; patternY < rule.match.size(); ++patternY) {
        for (std::size_t patternX = 0; patternX < rule.match.front().size(); ++patternX) {
            const char expected = rule.match[patternY][patternX];
            if (expected == '?') continue;
            if (snapshot.at(originX + patternX, originY + patternY) != expected) return false;
        }
    }
    return true;
}

} // namespace

std::size_t applyRule(const Rule& rule, Board& board) {
    validateRuleShape(rule);
    const std::size_t patternHeight = rule.match.size();
    const std::size_t patternWidth = rule.match.front().size();
    if (patternWidth > board.width || patternHeight > board.height) return 0;

    // Matches are discovered against an immutable snapshot for this rule.
    const Board snapshot = board;
    std::vector<bool> reserved(board.width * board.height, false);
    std::vector<MatchPosition> accepted;

    for (std::size_t y = 0; y <= board.height - patternHeight; ++y) {
        for (std::size_t x = 0; x <= board.width - patternWidth; ++x) {
            if (!matchesAt(rule, snapshot, x, y)) continue;

            bool overlaps = false;
            for (std::size_t dy = 0; dy < patternHeight && !overlaps; ++dy) {
                for (std::size_t dx = 0; dx < patternWidth; ++dx) {
                    if (reserved[(y + dy) * board.width + (x + dx)]) {
                        overlaps = true;
                        break;
                    }
                }
            }
            if (overlaps) continue;

            accepted.push_back({x, y});
            for (std::size_t dy = 0; dy < patternHeight; ++dy) {
                for (std::size_t dx = 0; dx < patternWidth; ++dx) {
                    reserved[(y + dy) * board.width + (x + dx)] = true;
                }
            }
        }
    }

    Board result = snapshot;
    for (const MatchPosition position : accepted) {
        for (std::size_t dy = 0; dy < patternHeight; ++dy) {
            for (std::size_t dx = 0; dx < patternWidth; ++dx) {
                const char replacement = rule.replace[dy][dx];
                if (replacement == '?') continue; // Keep the original cell.
                result.set(position.x + dx, position.y + dy, replacement);
            }
        }
    }

    board = std::move(result);
    return accepted.size();
}

} // namespace gridrule
