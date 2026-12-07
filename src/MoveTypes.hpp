#pragma once
#include <string>
#include <vector>
#include "Position.hpp"
#include "Tile.hpp"

struct Placement {
    int row;
    int col;
    Tile tile;      // for blanks: letter already assigned
    int rackIndex;  // which rack slot it comes from

    [[nodiscard]] Position pos() const { return {row, col}; }
};

struct ScoredWord {
    std::string text;
    int points;
};

struct MoveResult {
    bool ok = false;
    std::string error;
    std::vector<ScoredWord> words;
    int total = 0;
    bool bingo = false;

    explicit operator bool() const noexcept { return ok; }  // if (result) { ... }
};
