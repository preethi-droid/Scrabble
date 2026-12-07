#pragma once
#include <algorithm>
#include <memory>
#include <random>
#include <string>
#include <vector>
#include "MoveGenerator.hpp"
#include "Moves.hpp"


class MoveStrategy {
public:
    virtual ~MoveStrategy() = default;
    [[nodiscard]] virtual std::string label() const = 0;

    std::unique_ptr<Move> choose(Game& game) const {
        std::vector<MoveGenerator::Candidate> options = generator_.generate(game);
        if (options.empty()) return fallback(game);
        const std::size_t i = select(options);
        return std::make_unique<PlayWordMove>(options[i].placements);
    }

protected:
    virtual std::size_t select(const std::vector<MoveGenerator::Candidate>& options) const = 0;

private:
    // Nothing playable: swap tiles if the bag allows it, otherwise pass.
    static std::unique_ptr<Move> fallback(Game& game) {
        if (game.tilesInBag() >= Player::kRackSize) return std::make_unique<ExchangeMove>();
        return std::make_unique<PassMove>();
    }

    MoveGenerator generator_;
};

// Always plays the highest-scoring word it can find.
class GreedyStrategy final : public MoveStrategy {
public:
    std::string label() const override { return "greedy"; }

protected:
    std::size_t select(const std::vector<MoveGenerator::Candidate>& options) const override {
        auto best = std::max_element(options.begin(), options.end(),
                                     [](const auto& a, const auto& b) { return a.score < b.score; });
        return static_cast<std::size_t>(best - options.begin());
    }
};

// Plays any legal word at random: a gentle opponent.
class RandomStrategy final : public MoveStrategy {
public:
    std::string label() const override { return "easy"; }

protected:
    std::size_t select(const std::vector<MoveGenerator::Candidate>& options) const override {
        std::uniform_int_distribution<std::size_t> pick(0, options.size() - 1);
        return pick(rng_);
    }

private:
    mutable std::mt19937 rng_{std::random_device{}()};
};
