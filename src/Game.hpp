#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Board.hpp"
#include "Dictionary.hpp"
#include "Player.hpp"
#include "TileBag.hpp"

// One tile the current player wants to put on the board.
struct Placement {
    int row;
    int col;
    Tile tile;      // for blanks: letter already assigned
    int rackIndex;  // which rack slot it comes from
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
};

// Owns the rules and state: board, bag, players, turns, scoring.
class Game {
public:
    Game(const std::vector<std::string>& names, std::shared_ptr<Dictionary> dict);

    const Board& board() const { return board_; }
    const std::vector<Player>& players() const { return players_; }
    const Player& currentPlayer() const { return players_[current_]; }
    std::size_t currentIndex() const { return current_; }
    std::size_t tilesInBag() const { return bag_.size(); }
    bool isOver() const { return over_; }
    const std::vector<std::string>& log() const { return log_; }
    const Dictionary& dictionary() const { return *dict_; }
    std::vector<std::size_t> winners() const;

    // Validate + score without changing anything.
    MoveResult previewMove(const std::vector<Placement>& placements) { return evaluate(placements); }
    // Validate, score and commit. Advances the turn on success.
    MoveResult playMove(const std::vector<Placement>& placements);

    bool passTurn();
    bool exchangeRack(std::string& message);
    void shuffleCurrentRack() { players_[current_].shuffleRack(); }

private:
    MoveResult evaluate(const std::vector<Placement>& placements);
    void advance();
    void finish(int outPlayer);

    Board board_;
    TileBag bag_;
    std::vector<Player> players_;
    std::shared_ptr<Dictionary> dict_;
    std::size_t current_ = 0;
    int scorelessTurns_ = 0;
    bool over_ = false;
    std::vector<std::string> log_;
};
