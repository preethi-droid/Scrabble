#pragma once


struct Position {
    int row = 0;
    int col = 0;

    constexpr bool operator==(const Position& o) const { return row == o.row && col == o.col; }
    constexpr bool operator!=(const Position& o) const { return !(*this == o); }
    constexpr bool operator<(const Position& o) const { return row < o.row || (row == o.row && col < o.col); }
    constexpr Position operator+(const Position& o) const { return {row + o.row, col + o.col}; }
    constexpr Position operator-(const Position& o) const { return {row - o.row, col - o.col}; }
    constexpr Position operator*(int k) const { return {row * k, col * k}; }
};
