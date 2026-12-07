#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Board.hpp"
#include "Dictionary.hpp"
#include "MoveTypes.hpp"
#include "Observer.hpp"
#include "Player.hpp"
#include "TileBag.hpp"

class Move;


class Game {
public:
    
    Game(std::vector<std::unique_ptr<Player>> players, std::shared_ptr<Dictionary> dict);
 
    Game(const std::vector<std::string>& names, std::shared_ptr<Dictionary> dict);

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    const Board& board() const { return board_; }
    std::size_t playerCount() const { return players_.size(); }
    const Player& player(std::size_t i) const { return *players_[i]; }
    const Player& currentPlayer() const { return *players_[current_]; }
    std::size_t currentIndex() const { return current_; }
    std::size_t tilesInBag() const { return bag_.size(); }
    bool isOver() const { return over_; }
    const std::vector<std::string>& log() const { return history_->lines(); }
    const Dictionary& dictionary() const { return *dict_; }
    std::vector<std::size_t> winners() const;

    void addObserver(std::shared_ptr<GameObserver> observer) { observers_.push_back(std::move(observer)); }

    
    MoveResult previewMove(const std::vector<Placement>& placements) { return evaluate(placements); }


    MoveResult submit(const Move& move);

    
    MoveResult playMove(const std::vector<Placement>& placements);
    bool passTurn();
    bool exchangeRack(std::string& message);

    
    bool playComputerTurn();

    void shuffleCurrentRack() { players_[current_]->shuffleRack(); }

private:
    
    friend class PlayWordMove;
    friend class PassMove;
    friend class ExchangeMove;

    MoveResult evaluate(const std::vector<Placement>& placements);
    MoveResult commitPlay(const std::vector<Placement>& placements);
    bool commitPass();
    bool commitExchange(std::string& message);
    void advance();
    void finish(int outPlayer);
    void notify(const std::string& text);

    Board board_;
    TileBag bag_;
    std::vector<std::unique_ptr<Player>> players_;
    std::shared_ptr<Dictionary> dict_;
    std::size_t current_ = 0;
    int scorelessTurns_ = 0;
    bool over_ = false;
    std::vector<std::shared_ptr<GameObserver>> observers_;
    std::shared_ptr<HistoryLog> history_;
};
