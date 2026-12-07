#pragma once
#include <initializer_list>
#include <memory>
#include <optional>
#include <utility>
#include "Grid.hpp"
#include "Position.hpp"
#include "Square.hpp"
#include "Tile.hpp"


class Board {
public:
    static constexpr int kSize = 15;
    static constexpr int kCenter = 7;

    Board() { buildSquares(); }

    // Rule of five: copy, move, assign, destroy.
    Board(const Board& other) : cells_(other.cells_) {
        for (int r = 0; r < kSize; ++r)
            for (int c = 0; c < kSize; ++c) squares_(r, c) = other.squares_(r, c)->clone();
    }
    Board(Board&&) noexcept = default;
    Board& operator=(Board other) noexcept { swap(other); return *this; }  // copy-and-swap
    ~Board() = default;

    void swap(Board& other) noexcept {
        std::swap(cells_, other.cells_);
        std::swap(squares_, other.squares_);
    }

    
    static bool inBounds(int r, int c) { return r >= 0 && r < kSize && c >= 0 && c < kSize; }
    static bool inBounds(Position p) { return inBounds(p.row, p.col); }

    bool occupied(int r, int c) const { return cells_(r, c).has_value(); }
    bool occupied(Position p) const { return occupied(p.row, p.col); }

    const Tile& tileAt(int r, int c) const { return *cells_(r, c); }
    const Tile& tileAt(Position p) const { return tileAt(p.row, p.col); }

    void place(int r, int c, const Tile& t) { cells_(r, c) = t; }
    void remove(int r, int c) { cells_(r, c).reset(); }

    
    const Square& squareAt(int r, int c) const { return *squares_(r, c); }
    const Square& squareAt(Position p) const { return squareAt(p.row, p.col); }
    Premium premiumAt(int r, int c) const { return squareAt(r, c).premium(); }

    bool isEmpty() const {
        for (const auto& cell : cells_)
            if (cell) return false;
        return true;
    }

private:
    void buildSquares() {
        Grid<Premium, kSize, kSize> layout;  
        auto mark = [&](Premium p, std::initializer_list<std::pair<int, int>> spots) {
            for (auto [r, c] : spots) layout(r, c) = p;
        };
        mark(Premium::TripleWord, {{0,0},{0,7},{0,14},{7,0},{7,14},{14,0},{14,7},{14,14}});
        for (int i = 1; i <= 4; ++i) {
            layout(i, i) = layout(i, 14 - i) = Premium::DoubleWord;
            layout(14 - i, i) = layout(14 - i, 14 - i) = Premium::DoubleWord;
        }
        mark(Premium::DoubleWord, {{7, 7}});
        mark(Premium::TripleLetter, {{1,5},{1,9},{5,1},{5,5},{5,9},{5,13},
                                     {9,1},{9,5},{9,9},{9,13},{13,5},{13,9}});
        mark(Premium::DoubleLetter, {{0,3},{0,11},{2,6},{2,8},{3,0},{3,7},{3,14},
                                     {6,2},{6,6},{6,8},{6,12},{7,3},{7,11},
                                     {8,2},{8,6},{8,8},{8,12},{11,0},{11,7},{11,14},
                                     {12,6},{12,8},{14,3},{14,11}});

        for (int r = 0; r < kSize; ++r)
            for (int c = 0; c < kSize; ++c)
                squares_(r, c) = makeSquare(layout(r, c), r == kCenter && c == kCenter);
    }

    Grid<std::optional<Tile>, kSize, kSize> cells_;
    Grid<std::unique_ptr<Square>, kSize, kSize> squares_;
};
