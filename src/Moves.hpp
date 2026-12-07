#pragma once
#include <string>
#include <vector>
#include "Game.hpp"


class Move {
public:
    virtual ~Move() = default;
    virtual MoveResult execute(Game& game) const = 0;
};

class PlayWordMove final : public Move {
public:
    explicit PlayWordMove(std::vector<Placement> placements) : placements_(std::move(placements)) {}
    MoveResult execute(Game& game) const override { return game.commitPlay(placements_); }

private:
    std::vector<Placement> placements_;
};

class PassMove final : public Move {
public:
    MoveResult execute(Game& game) const override {
        MoveResult r;
        r.ok = game.commitPass();
        if (!r.ok) r.error = "The game is over.";
        return r;
    }
};

class ExchangeMove final : public Move {
public:
    MoveResult execute(Game& game) const override {
        MoveResult r;
        std::string message;
        r.ok = game.commitExchange(message);
        r.error = message;
        return r;
    }
};
