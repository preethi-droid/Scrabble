#pragma once
#include <string>
#include <vector>
#include "Game.hpp"


class MoveGenerator {
public:
    struct Candidate {
        std::vector<Placement> placements;
        int score = 0;
    };

    explicit MoveGenerator(std::size_t limit = 5000) : limit_(limit) {}

    [[nodiscard]] std::vector<Candidate> generate(Game& game) const {
        std::vector<Candidate> out;
        const Dictionary& dict = game.dictionary();
        if (!dict.isLoaded()) return out;  // cannot find words without a word list

        const Board& board = game.board();
        const std::vector<Tile> rack = game.currentPlayer().rack();

        int rackCount[26] = {};
        int boardCount[26] = {};
        int blanks = 0;
        for (const Tile& t : rack) {
            if (t.isBlank()) ++blanks;
            else ++rackCount[t.letter() - 'A'];
        }
        for (int r = 0; r < Board::kSize; ++r)
            for (int c = 0; c < Board::kSize; ++c)
                if (board.occupied(r, c)) {
                    char ch = board.tileAt(r, c).letter();
                    if (ch >= 'A' && ch <= 'Z') ++boardCount[ch - 'A'];
                }
        const bool boardEmpty = board.isEmpty();

        std::vector<Placement> pl;
        for (const std::string& w : dict.words()) {
            const int len = static_cast<int>(w.size());
            if (len < 2 || len > Board::kSize) continue;

            // quick check: could these letters come from the rack + board at all?
            int need[26] = {};
            bool valid = true;
            for (char ch : w) {
                if (ch < 'A' || ch > 'Z') { valid = false; break; }
                ++need[ch - 'A'];
            }
            if (!valid) continue;
            int missing = 0;
            for (int i = 0; i < 26; ++i)
                if (need[i] > rackCount[i] + boardCount[i]) missing += need[i] - rackCount[i] - boardCount[i];
            if (missing > blanks) continue;

            for (int h = 0; h < 2; ++h) {
                const bool horizontal = (h == 0);
                if (boardEmpty && !horizontal) continue;  // first word: one direction is enough
                for (int line = 0; line < Board::kSize; ++line)
                    for (int start = 0; start + len <= Board::kSize; ++start) {
                        if (!layWord(board, rack, w, horizontal, line, start, boardEmpty, pl)) continue;
                        MoveResult r = game.previewMove(pl);
                        if (!r) continue;
                        out.push_back({pl, r.total});
                        if (out.size() >= limit_) return out;
                    }
            }
        }
        return out;
    }

private:
    // Try to lay `w` starting at (line,start). Fills `pl` with the tiles needed from the rack.
    static bool layWord(const Board& board, const std::vector<Tile>& rack, const std::string& w,
                        bool horizontal, int line, int start, bool boardEmpty, std::vector<Placement>& pl) {
        const int len = static_cast<int>(w.size());
        const Position step = horizontal ? Position{0, 1} : Position{1, 0};
        const Position first = horizontal ? Position{line, start} : Position{start, line};

        const Position before = first - step, after = first + step * len;
        if (Board::inBounds(before) && board.occupied(before)) return false;  // word must not run into
        if (Board::inBounds(after) && board.occupied(after)) return false;    // neighbouring tiles

        pl.clear();
        std::vector<bool> used(rack.size(), false);
        bool touches = false, coversCenter = false;
        for (int i = 0; i < len; ++i) {
            const Position p = first + step * i;
            if (board.occupied(p)) {
                if (board.tileAt(p).letter() != w[i]) return false;
                touches = true;
                continue;
            }
            int idx = -1;
            for (std::size_t k = 0; k < rack.size() && idx < 0; ++k)
                if (!used[k] && !rack[k].isBlank() && rack[k].letter() == w[i]) idx = static_cast<int>(k);
            for (std::size_t k = 0; k < rack.size() && idx < 0; ++k)
                if (!used[k] && rack[k].isBlank()) idx = static_cast<int>(k);
            if (idx < 0) return false;

            used[idx] = true;
            Tile t = rack[idx];
            t.assign(w[i]);  // only changes blanks
            pl.push_back({p.row, p.col, t, idx});
            if (p.row == Board::kCenter && p.col == Board::kCenter) coversCenter = true;

            for (const Position& side : {Position{step.col, step.row}, Position{-step.col, -step.row}}) {
                const Position q = p + side;
                if (Board::inBounds(q) && board.occupied(q)) touches = true;
            }
        }
        if (pl.empty()) return false;
        return boardEmpty ? coversCenter : touches;
    }

    std::size_t limit_;
};
