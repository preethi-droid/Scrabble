#include "Game.hpp"
#include <algorithm>
#include <set>

Game::Game(const std::vector<std::string>& names, std::shared_ptr<Dictionary> dict)
    : dict_(std::move(dict)) {
    for (const auto& n : names) players_.emplace_back(n);
    for (auto& p : players_) p.refill(bag_);
}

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

    const Player& cur = currentPlayer();
    std::set<std::pair<int, int>> newCells;
    std::set<int> usedRack;
    for (const auto& p : pl) {
        if (!Board::inBounds(p.row, p.col)) return fail("Tile is off the board.");
        if (board_.occupied(p.row, p.col)) return fail("Square already occupied.");
        if (!newCells.insert({p.row, p.col}).second) return fail("Two tiles on one square.");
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
        if (!newCells.count({Board::kCenter, Board::kCenter}))
            return fail("First word must cover the centre star.");
    }

    // Temporarily put the tiles on the board; removed automatically on exit.
    for (const auto& p : pl) board_.place(p.row, p.col, p.tile);
    struct Cleanup {
        Board& b;
        const std::vector<Placement>& p;
        ~Cleanup() { for (const auto& x : p) b.remove(x.row, x.col); }
    } cleanup{board_, pl};

    // No gaps between the placed tiles.
    if (pl.size() > 1) {
        int lo = 99, hi = -1;
        for (const auto& p : pl) {
            int v = sameRow ? p.col : p.row;
            lo = std::min(lo, v);
            hi = std::max(hi, v);
        }
        for (int v = lo; v <= hi; ++v) {
            int r = sameRow ? pl[0].row : v;
            int c = sameRow ? v : pl[0].col;
            if (!board_.occupied(r, c)) return fail("Tiles must form a continuous line.");
        }
    }

    using Cells = std::vector<std::pair<int, int>>;
    auto collect = [&](int r, int c, int dr, int dc) {
        while (Board::inBounds(r - dr, c - dc) && board_.occupied(r - dr, c - dc)) { r -= dr; c -= dc; }
        Cells cells;
        while (Board::inBounds(r, c) && board_.occupied(r, c)) {
            cells.push_back({r, c});
            r += dr;
            c += dc;
        }
        return cells;
    };

    std::vector<Cells> words;
    if (pl.size() == 1) {
        for (auto [dr, dc] : {std::pair{0, 1}, std::pair{1, 0}}) {
            Cells w = collect(pl[0].row, pl[0].col, dr, dc);
            if (w.size() > 1) words.push_back(w);
        }
        if (words.empty()) return fail("Words must be at least two letters.");
    } else {
        int dr = sameRow ? 0 : 1, dc = sameRow ? 1 : 0;
        words.push_back(collect(pl[0].row, pl[0].col, dr, dc));
        for (const auto& p : pl) {
            Cells cross = collect(p.row, p.col, dc, dr);  // perpendicular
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
        for (auto [r, c] : w) {
            const Tile& t = board_.tileAt(r, c);
            int v = t.points();
            text += t.letter();
            if (newCells.count({r, c})) {
                switch (board_.premiumAt(r, c)) {
                    case Premium::DoubleLetter: v *= 2; break;
                    case Premium::TripleLetter: v *= 3; break;
                    case Premium::DoubleWord: mult *= 2; break;
                    case Premium::TripleWord: mult *= 3; break;
                    default: break;
                }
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

MoveResult Game::playMove(const std::vector<Placement>& pl) {
    MoveResult res = evaluate(pl);
    if (!res.ok) return res;

    Player& cur = players_[current_];
    std::vector<int> used;
    for (const auto& p : pl) {
        board_.place(p.row, p.col, p.tile);
        used.push_back(p.rackIndex);
    }
    cur.removeFromRack(used);
    cur.addScore(res.total);
    cur.refill(bag_);
    scorelessTurns_ = 0;

    log_.push_back(cur.name() + ": " + res.words[0].text + " for " + std::to_string(res.total) +
                   (res.bingo ? " (BINGO!)" : ""));

    if (cur.rack().empty() && bag_.empty()) finish(static_cast<int>(current_));
    else advance();
    return res;
}

bool Game::passTurn() {
    if (over_) return false;
    log_.push_back(players_[current_].name() + " passed.");
    if (++scorelessTurns_ >= static_cast<int>(players_.size()) * 2) finish(-1);
    else advance();
    return true;
}

bool Game::exchangeRack(std::string& message) {
    if (over_) return false;
    if (bag_.size() < Player::kRackSize) {
        message = "Need at least 7 tiles in the bag to exchange.";
        return false;
    }
    Player& cur = players_[current_];
    std::vector<Tile> old = cur.rack();
    cur.rack().clear();
    cur.refill(bag_);
    for (const auto& t : old) bag_.putBack(t);
    log_.push_back(cur.name() + " exchanged tiles.");
    ++scorelessTurns_;
    if (scorelessTurns_ >= static_cast<int>(players_.size()) * 2) finish(-1);
    else advance();
    return true;
}

void Game::advance() { current_ = (current_ + 1) % players_.size(); }

void Game::finish(int outPlayer) {
    over_ = true;
    for (std::size_t i = 0; i < players_.size(); ++i) {
        int penalty = players_[i].rackValue();
        players_[i].addScore(-penalty);
        if (outPlayer >= 0 && static_cast<int>(i) != outPlayer) players_[outPlayer].addScore(penalty);
    }
    log_.push_back("Game over!");
}

std::vector<std::size_t> Game::winners() const {
    int best = players_[0].score();
    for (const auto& p : players_) best = std::max(best, p.score());
    std::vector<std::size_t> w;
    for (std::size_t i = 0; i < players_.size(); ++i)
        if (players_[i].score() == best) w.push_back(i);
    return w;
}
