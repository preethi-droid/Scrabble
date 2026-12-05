#pragma once
#include <array>
#include <optional>
#include <utility>
#include <vector>
#include "Tile.hpp"

enum class Premium { None, DoubleLetter, TripleLetter, DoubleWord, TripleWord };

class Board {
public:
    static constexpr int kSize = 15;
    static constexpr int kCenter = 7;

    Board() { buildPremiums(); }

    static bool inBounds(int r, int c) { return r >= 0 && r < kSize && c >= 0 && c < kSize; }

    bool occupied(int r, int c) const { return cells_[r][c].has_value(); }
    const Tile& tileAt(int r, int c) const { return *cells_[r][c]; }
    void place(int r, int c, const Tile& t) { cells_[r][c] = t; }
    void remove(int r, int c) { cells_[r][c].reset(); }
    Premium premiumAt(int r, int c) const { return premiums_[r][c]; }

    bool isEmpty() const {
        for (const auto& row : cells_)
            for (const auto& cell : row)
                if (cell) return false;
        return true;
    }

private:
    void set(Premium p, const std::vector<std::pair<int, int>>& coords) {
        for (auto [r, c] : coords) premiums_[r][c] = p;
    }

    void buildPremiums() {
        for (auto& row : premiums_) row.fill(Premium::None);
        set(Premium::TripleWord, {{0,0},{0,7},{0,14},{7,0},{7,14},{14,0},{14,7},{14,14}});
        for (int i = 1; i <= 4; ++i) {
            premiums_[i][i] = premiums_[i][14 - i] = Premium::DoubleWord;
            premiums_[14 - i][i] = premiums_[14 - i][14 - i] = Premium::DoubleWord;
        }
        premiums_[7][7] = Premium::DoubleWord;
        set(Premium::TripleLetter, {{1,5},{1,9},{5,1},{5,5},{5,9},{5,13},
                                    {9,1},{9,5},{9,9},{9,13},{13,5},{13,9}});
        set(Premium::DoubleLetter, {{0,3},{0,11},{2,6},{2,8},{3,0},{3,7},{3,14},
                                    {6,2},{6,6},{6,8},{6,12},{7,3},{7,11},
                                    {8,2},{8,6},{8,8},{8,12},{11,0},{11,7},{11,14},
                                    {12,6},{12,8},{14,3},{14,11}});
    }

    std::array<std::array<std::optional<Tile>, kSize>, kSize> cells_{};
    std::array<std::array<Premium, kSize>, kSize> premiums_{};
};
