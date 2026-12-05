#pragma once
#include <algorithm>
#include <random>
#include <vector>
#include "Tile.hpp"

// The pool of 100 standard tiles, drawn at random.
class TileBag {
public:
    TileBag() { reset(); }

    void reset() {
        static const int dist[26] = {9, 2, 2, 4, 12, 2, 3, 2, 9, 1, 1, 4, 2,
                                     6, 8, 2, 1, 6, 4, 6, 4, 2, 2, 1, 2, 1};
        tiles_.clear();
        for (int i = 0; i < 26; ++i)
            for (int k = 0; k < dist[i]; ++k) tiles_.emplace_back(static_cast<char>('A' + i));
        tiles_.push_back(Tile::makeBlank());
        tiles_.push_back(Tile::makeBlank());
        shuffle();
    }

    bool empty() const { return tiles_.empty(); }
    std::size_t size() const { return tiles_.size(); }

    Tile draw() {
        Tile t = tiles_.back();
        tiles_.pop_back();
        return t;
    }

    void putBack(Tile t) {
        if (t.isBlank()) t = Tile::makeBlank();  // forget any assigned letter
        tiles_.push_back(t);
        shuffle();
    }

private:
    void shuffle() { std::shuffle(tiles_.begin(), tiles_.end(), rng_); }

    std::vector<Tile> tiles_;
    std::mt19937 rng_{std::random_device{}()};
};
