#pragma once
#include <algorithm>
#include <functional>
#include <memory>
#include <random>
#include <string>
#include <vector>
#include "Tile.hpp"
#include "TileBag.hpp"

class Game;
class Move;


class Player {
public:
    static constexpr std::size_t kRackSize = 7;

    explicit Player(std::string name) : name_(std::move(name)) { ++created_; }

    // A player is unique: copying would "slice" subclasses, so it is forbidden.
    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;
    virtual ~Player() = default;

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

  
    [[nodiscard]] virtual bool isHuman() const = 0;
    [[nodiscard]] virtual std::string kind() const = 0;

    virtual std::unique_ptr<Move> chooseMove(Game& game) = 0;

    // Operator overloading: players compare by score.
    bool operator<(const Player& other) const { return score_ < other.score_; }

    // Static member: how many players have been created so far.
    static int created() { return created_; }

private:
    static inline int created_ = 0;

    std::string name_;
    int score_ = 0;
    std::vector<Tile> rack_;
};
