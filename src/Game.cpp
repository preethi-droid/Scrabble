#include "Game.hpp"
#include <algorithm>
#include <cctype>
#include <set>
#include <stdexcept>
#include "Moves.hpp"
#include "Players.hpp"

namespace {

constexpr Position kAcross{0, 1};
constexpr Position kDown{1, 0};


class ScopedPlacement {
public:
    ScopedPlacement(Board& board, const std::vector<Placement>& placements)
        : board_(board), placements_(placements) {
        for (const auto& p : placements_) board_.place(p.row, p.col, p.tile);
    }
    ~ScopedPlacement() {
        for (const auto& p : placements_) board_.remove(p.row, p.col);
    }
    ScopedPlacement(const ScopedPlacement&) = delete;
    ScopedPlacement& operator=(const ScopedPlacement&) = delete;

private:
    Board& board_;
    const std::vector<Placement>& placements_;
};

std::vector<std::unique_ptr<Player>> makeHumans(const std::vector<std::string>& names) {
    std::vector<std::unique_ptr<Player>> players;
    for (const auto& n : names) players.push_back(std::make_unique<HumanPlayer>(n));
    return players;
}

}  // namespace

Game::Game(std::vector<std::unique_ptr<Player>> players, std::shared_ptr<Dictionary> dict)
    : players_(std::move(players)), dict_(std::move(dict)), history_(std::make_shared<HistoryLog>()) {
    if (players_.size() < 2 || players_.size() > 4)
        throw std::invalid_argument("A game needs between 2 and 4 players.");
    observers_.push_back(history_);
    for (auto& p : players_) p->refill(bag_);
}

Game::Game(const std::vector<std::string>& names, std::shared_ptr<Dictionary> dict)
    : Game(makeHumans(names), std::move(dict)) {}

MoveResult Game::evaluate(const std::vector<Placement>& pl) {
    MoveResult res;
    auto fail = [&](const std::string& msg) {
        res.ok = false;
        res.error = msg;
        res.words.clear();
        res.total = 0;
        return res;
    };

    if (over_) return fail("The game is over.");
    if (pl.empty()) return fail("Place at least one tile.");

    const Player& cur = *players_[current_];
    std::set<Position> newCells;
    std::set<int> usedRack;
    for (const auto& p : pl) {
        if (!Board::inBounds(p.pos())) return fail("Tile is off the board.");
        if (board_.occupied(p.pos())) return fail("Square already occupied.");
        if (!newCells.insert(p.pos()).second) return fail("Two tiles on one square.");
        if (p.rackIndex < 0 || p.rackIndex >= static_cast<int>(cur.rack().size()) ||
            !usedRack.insert(p.rackIndex).second)
            return fail("Invalid rack tile.");
        if (!std::isalpha(static_cast<unsigned char>(p.tile.letter())))
            return fail("Blank tile needs a letter.");
    }

    bool sameRow = true, sameCol = true;
    for (const auto& p : pl) {
        if (p.row != pl[0].row) sameRow = false;
        if (p.col != pl[0].col) sameCol = false;
    }
    if (!sameRow && !sameCol) return fail("Tiles must be in one row or column.");

    const bool firstMove = board_.isEmpty();
    if (firstMove) {
        if (pl.size() < 2) return fail("First word needs at least two tiles.");
        if (!newCells.count(Position{Board::kCenter, Board::kCenter}))
            return fail("First word must cover the centre star.");
    }

    ScopedPlacement scoped(board_, pl);  // tiles are on the board until we return

    // No gaps between the placed tiles.
    if (pl.size() > 1) {
        int lo = 99, hi = -1;
        for (const auto& p : pl) {
            int v = sameRow ? p.col : p.row;
            lo = std::min(lo, v);
            hi = std::max(hi, v);
        }
        for (int v = lo; v <= hi; ++v) {
            Position at = sameRow ? Position{pl[0].row, v} : Position{v, pl[0].col};
            if (!board_.occupied(at)) return fail("Tiles must form a continuous line.");
        }
    }

    using Cells = std::vector<Position>;
    auto collect = [&](Position p, Position step) {
        while (Board::inBounds(p - step) && board_.occupied(p - step)) p = p - step;
        Cells cells;
        while (Board::inBounds(p) && board_.occupied(p)) {
            cells.push_back(p);
            p = p + step;
        }
        return cells;
    };

    std::vector<Cells> words;
    if (pl.size() == 1) {
        for (const Position& step : {kAcross, kDown}) {
            Cells w = collect(pl[0].pos(), step);
            if (w.size() > 1) words.push_back(w);
        }
        if (words.empty()) return fail("Words must be at least two letters.");
    } else {
        const Position along = sameRow ? kAcross : kDown;
        const Position across = sameRow ? kDown : kAcross;
        words.push_back(collect(pl[0].pos(), along));
        for (const auto& p : pl) {
            Cells cross = collect(p.pos(), across);
            if (cross.size() > 1) words.push_back(cross);
        }
    }

    if (!firstMove) {
        bool connected = false;
        for (const auto& w : words)
            for (const auto& cell : w)
                if (!newCells.count(cell)) connected = true;
        if (!connected) return fail("Move must connect to existing tiles.");
    }

    std::vector<std::string> invalid;
    for (const auto& w : words) {
        std::string text;
        int pts = 0, mult = 1;
        for (const Position& pos : w) {
            const Tile& t = board_.tileAt(pos);
            int v = t.points();
            text += t.letter();
            if (newCells.count(pos)) {
                // Polymorphism: each Square subclass knows its own bonus.
                const Square& sq = board_.squareAt(pos);
                v *= sq.letterMultiplier();
                mult *= sq.wordMultiplier();
            }
            pts += v;
        }
        pts *= mult;
        if (!dict_->contains(text)) invalid.push_back(text);
        res.words.push_back({text, pts});
        res.total += pts;
    }
    if (!invalid.empty()) {
        std::string msg = "Not in dictionary: ";
        for (std::size_t i = 0; i < invalid.size(); ++i) msg += (i ? ", " : "") + invalid[i];
        return fail(msg);
    }

    if (pl.size() == Player::kRackSize) {
        res.bingo = true;
        res.total += 50;
    }
    res.ok = true;
    return res;
}



MoveResult Game::submit(const Move& move) { return move.execute(*this); }

MoveResult Game::playMove(const std::vector<Placement>& pl) { return submit(PlayWordMove(pl)); }

bool Game::passTurn() { return submit(PassMove()).ok; }

bool Game::exchangeRack(std::string& message) {
    MoveResult r = submit(ExchangeMove());
    message = r.error;
    return r.ok;
}

bool Game::playComputerTurn() {
    if (over_) return false;
    std::unique_ptr<Move> move = players_[current_]->chooseMove(*this);  // polymorphic call
    if (!move) return false;
    if (submit(*move)) return true;
    return passTurn();  // should not happen, but never leave the game stuck
}



MoveResult Game::commitPlay(const std::vector<Placement>& pl) {
    MoveResult res = evaluate(pl);
    if (!res.ok) return res;

    Player& cur = *players_[current_];
    std::vector<int> used;
    for (const auto& p : pl) {
        board_.place(p.row, p.col, p.tile);
        used.push_back(p.rackIndex);
    }
    cur.removeFromRack(used);
    cur.addScore(res.total);
    cur.refill(bag_);
    scorelessTurns_ = 0;

    notify(cur.name() + ": " + res.words[0].text + " for " + std::to_string(res.total) +
           (res.bingo ? " (BINGO!)" : ""));

    if (cur.rack().empty() && bag_.empty()) finish(static_cast<int>(current_));
    else advance();
    return res;
}

bool Game::commitPass() {
    if (over_) return false;
    notify(players_[current_]->name() + " passed.");
    if (++scorelessTurns_ >= static_cast<int>(players_.size()) * 2) finish(-1);
    else advance();
    return true;
}

bool Game::commitExchange(std::string& message) {
    if (over_) return false;
    if (bag_.size() < Player::kRackSize) {
        message = "Need at least 7 tiles in the bag to exchange.";
        return false;
    }
    Player& cur = *players_[current_];
    std::vector<Tile> old = cur.rack();
    cur.rack().clear();
    cur.refill(bag_);
    for (const auto& t : old) bag_.putBack(t);
    notify(cur.name() + " exchanged tiles.");
    ++scorelessTurns_;
    if (scorelessTurns_ >= static_cast<int>(players_.size()) * 2) finish(-1);
    else advance();
    return true;
}

void Game::advance() { current_ = (current_ + 1) % players_.size(); }

void Game::finish(int outPlayer) {
    over_ = true;
    for (std::size_t i = 0; i < players_.size(); ++i) {
        int penalty = players_[i]->rackValue();
        players_[i]->addScore(-penalty);
        if (outPlayer >= 0 && static_cast<int>(i) != outPlayer) players_[outPlayer]->addScore(penalty);
    }
    notify("Game over!");
    std::vector<std::string> names;
    for (std::size_t i : winners()) names.push_back(players_[i]->name());
    for (auto& o : observers_) o->onGameOver(names);
}

void Game::notify(const std::string& text) {
    for (auto& o : observers_) o->onEvent(text);
}

std::vector<std::size_t> Game::winners() const {
    // uses Player::operator< through the comparator
    auto top = std::max_element(players_.begin(), players_.end(),
                                [](const auto& a, const auto& b) { return *a < *b; });
    const int best = (*top)->score();
    std::vector<std::size_t> w;
    for (std::size_t i = 0; i < players_.size(); ++i)
        if (players_[i]->score() == best) w.push_back(i);
    return w;
}
