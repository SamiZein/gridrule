# GridRule

GridRule is a C++20 declarative 2D puzzle-rule engine. Game definitions describe objects, board layouts, and rectangular pattern/replacement rules in JSON. The engine finds matching regions on a board and applies the corresponding replacements without encoding game-specific mechanics in C++ code.

The project includes a reusable rule engine, a game-definition loader, a command-line runner, and automated tests.

## Features

- Data-driven object symbols, levels, and rules
- Rectangular two-dimensional pattern matching
- Exact-symbol matching and `?` wildcards
- Replacement patterns that can preserve matched cells with `?` or clear cells with `.`
- Deterministic conflict handling for overlapping matches
- Sequential rule evaluation
- Validation of game definitions and pattern dimensions
- Automated tests for matching, replacement, wildcard behavior, and overlap handling

## Build and run

Requirements: CMake 3.20+ and a C++20 compiler.

```bash
cmake -S . -B build
cmake --build build
./build/gridrule_cli examples/repositioning.json
ctest --test-dir build --output-on-failure
```

On Windows, the executable will normally be under `build/Debug/` or `build/Release/`, depending on the generator.


## Example execution

Running the included example:

```bash
./build/gridrule_cli examples/repositioning.json
```

Produces the following board transformation:

```text
Initial level 0:
........
.P......
...B....
........

Applied rule 'diagonal_reposition': 1 match(es)
........
..P.....
....B...
........
```

The rule identifies a player and box in a specified two-dimensional arrangement, then repositions them according to the replacement pattern.

## Game-definition format

A game definition contains three top-level sections: `objects`, `levels`, and `rules`. The following example declares three object types, two board layouts, and a rule that repositions a player and a box when they appear in a specified 2D arrangement.

```json
{
  "objects": {
    "P": "Player",
    "B": "Box",
    "W": "Wall"
  },
  "levels": [
    [
      "........",
      ".P......",
      "...B....",
      "........"
    ],
    [
      "........",
      "..P.....",
      "....B...",
      "........"
    ]
  ],
  "rules": [
    {
      "name": "diagonal_reposition",
      "match": ["P..", "..B"],
      "replace": [".P.", ".B."]
    }
  ]
}
```

### Symbol semantics

- `.` represents an empty cell in a level or match pattern. In a replacement pattern, it clears the corresponding cell.
- `?` matches any cell in a match pattern. In a replacement pattern, it preserves the corresponding cell from the board snapshot.
- Any other one-byte character identifies a declared object.
- Match and replacement patterns must be rectangular and have identical dimensions.
- Each board cell stores one symbol. The board representation does not currently model multiple object layers or a single named entity spanning multiple cells.

The JSON reader supports objects, arrays, and strings, which are the value types used by this game-definition format.

## Rule execution model

Each rule is evaluated against a snapshot of the board. Candidate match origins are visited from top to bottom and left to right. When candidate match regions overlap, the first accepted match reserves its entire rectangular region; later overlapping candidates are skipped. Accepted replacements are committed together after match discovery.

Rules in a game definition are then applied sequentially, with each rule observing the board produced by the previous rule. Each rule is evaluated once during a pass through the rule list. The engine does not automatically repeat the rule list until the board reaches a stable state.

These semantics make rule application deterministic and are part of the engine's current execution model.

## Implementation details

### Board representation

The board is stored as a contiguous, one-dimensional `std::vector<char>` alongside its width and height. Two-dimensional coordinates are mapped to linear indices using:

\[
\text{index}(x,y) = y \times \text{width} + x
\]

This provides a simple representation for accessing and modifying individual cells while retaining the ability to construct and display boards as rows of characters.

### Pattern matching

For each rule, the engine enumerates every valid origin at which the rectangular match pattern can fit within the board. Candidate origins are visited in row-major order.

At each origin, the engine compares the pattern against the corresponding board region. Exact symbols must match their corresponding cells, while `?` acts as a wildcard that accepts any cell.

### Overlap resolution and replacement

Accepted matches reserve their entire rectangular regions using a board-sized occupancy mask. If a subsequent candidate intersects an already reserved region, it is skipped.

Matches are discovered against an immutable snapshot of the board. Once discovery is complete, replacements for all accepted matches are applied to a separate result board. This prevents earlier replacements from affecting the detection of later matches within the same rule.

Within replacement patterns, `?` preserves the original cell value, while other symbols overwrite the corresponding cell.

This separates match discovery from modification and makes the outcome deterministic under the engine's row-major conflict-resolution policy.


## Project structure

- `include/gridrule/engine.hpp`: board and rule interfaces
- `include/gridrule/minijson.hpp`: JSON value model and parser
- `include/gridrule/game_loader.hpp`, `src/game_loader.cpp`: game-definition loading and validation
- `src/engine.cpp`: two-dimensional matching and replacement
- `src/main.cpp`: command-line runner
- `examples/repositioning.json`: sample game definition
- `tests/engine_tests.cpp`: automated engine tests


## Testing

GridRule includes an automated test executable built through CMake and registered with CTest.

The current test suite covers:

- **Two-dimensional matching and replacement:** Verifies that rectangular patterns spanning multiple rows and columns are matched and replaced correctly.
- **Wildcard matching and preservation:** Verifies that wildcards match arbitrary board cells and preserve their original values during replacement.
- **Greedy overlap resolution:** Verifies that accepted matches reserve their regions and prevent subsequent overlapping matches.
- **Patterns larger than the board:** Verifies that patterns that cannot fit within the board produce no matches.

Run the test suite from the build directory with:

```bash
ctest --test-dir build --output-on-failure
```

## Design

The rule engine operates on an internal representation of boards and rules. Game-definition parsing is kept separate from matching and replacement, so the engine's core behavior is not coupled to the JSON syntax used to describe a game.
