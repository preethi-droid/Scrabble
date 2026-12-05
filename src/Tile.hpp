#pragma once
#include <cctype>

// A single Scrabble tile. A blank tile has no points; its letter is assigned by the player when it is placed on the board.
class Tile {
public:
    explicit Tile(char letter = 'A', bool blank = false)
        : letter_(letter), blank_(blank) {}

    static Tile makeBlank() { return Tile('?', true); }

    char letter() const { return letter_; }
    bool isBlank() const { return blank_; }

    // Only meaningful for blank tiles.
    void assign(char c) { if (blank_) letter_ = static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }

    int points() const {
        if (blank_ || letter_ < 'A' || letter_ > 'Z') return 0;
        return kPoints[letter_ - 'A'];
    }

private:
    char letter_;
    bool blank_;
    static constexpr int kPoints[26] = {1, 3, 3, 2, 1, 4, 2, 4, 1, 8, 5, 1, 3,
                                        1, 1, 3, 10, 1, 1, 1, 1, 4, 4, 8, 4, 10};
};
