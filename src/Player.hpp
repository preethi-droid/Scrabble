#pragma once
#include <algorithm>
#include <random>
#include <string>
#include <vector>
#include "Tile.hpp"
#include "TileBag.hpp"

class Player {
public:
    static constexpr std::size_t kRackSize = 7;

    explicit Player(std::string name) : name_(std::move(name)) {}

    const std::string& name() const { return name_; }
    int score() const { return score_; }
    void addScore(int pts) { score_ += pts; }

    const std::vector<Tile>& rack() const { return rack_; }
    std::vector<Tile>& rack() { return rack_; }

    void refill(TileBag& bag) {
        while (rack_.size() < kRackSize && !bag.empty()) rack_.push_back(bag.draw());
    }

    // Remove tiles at the given rack indices (any order).
    void removeFromRack(std::vector<int> indices) {
        std::sort(indices.begin(), indices.end(), std::greater<int>());
        for (int i : indices) rack_.erase(rack_.begin() + i);
    }

    int rackValue() const {
        int v = 0;
        for (const auto& t : rack_) v += t.points();
        return v;
    }

    void shuffleRack() {
        static std::mt19937 rng{std::random_device{}()};
        std::shuffle(rack_.begin(), rack_.end(), rng);
    }

private:
    std::string name_;
    int score_ = 0;
    std::vector<Tile> rack_;
};
