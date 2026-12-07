#pragma once
#include <algorithm>
#include <cctype>
#include <memory>
#include <string>
#include "Moves.hpp"
#include "Player.hpp"
#include "Strategy.hpp"


class HumanPlayer final : public Player {
public:
    using Player::Player;  // reuse the base constructor
    bool isHuman() const override { return true; }
    std::string kind() const override { return "human"; }
    std::unique_ptr<Move> chooseMove(Game&) override { return nullptr; }  // the window decides
};


class ComputerPlayer final : public Player {
public:
    ComputerPlayer(std::string name, std::unique_ptr<MoveStrategy> strategy)
        : Player(std::move(name)), strategy_(std::move(strategy)) {}

    bool isHuman() const override { return false; }
    std::string kind() const override { return "computer (" + strategy_->label() + ")"; }
    std::unique_ptr<Move> chooseMove(Game& game) override { return strategy_->choose(game); }

private:
    std::unique_ptr<MoveStrategy> strategy_;
};

class PlayerFactory {
public:
    static std::unique_ptr<Player> create(const std::string& spec, std::size_t seat) {
        const std::size_t colon = spec.find(':');
        std::string head = spec.substr(0, colon);
        std::transform(head.begin(), head.end(), head.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        const std::string given = (colon == std::string::npos) ? "" : spec.substr(colon + 1);

        if (head == "cpu")
            return std::make_unique<ComputerPlayer>(given.empty() ? "Computer" : given,
                                                    std::make_unique<GreedyStrategy>());
        if (head == "cpu-easy")
            return std::make_unique<ComputerPlayer>(given.empty() ? "Computer (easy)" : given,
                                                    std::make_unique<RandomStrategy>());

        return std::make_unique<HumanPlayer>(spec.empty() ? "Player " + std::to_string(seat + 1) : spec);
    }
};
