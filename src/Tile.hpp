#pragma once
#include <cctype>
#include <ostream>


class Tile {
public:
    explicit Tile(char letter = 'A', bool blank = false)
        : letter_(letter), blank_(blank) {}

    static Tile makeBlank() { return Tile('?', true); }

    // Point value of a letter (static: belongs to the class, not one tile).
    static int pointValue(char letter) {
        if (letter < 'A' || letter > 'Z') return 0;
        return kPoints[letter - 'A'];
    }

    char letter() const { return letter_; }
    bool isBlank() const { return blank_; }

    // Only meaningful for blank tiles.
    void assign(char c) { if (blank_) letter_ = static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }

    int points() const { return blank_ ? 0 : pointValue(letter_); }

    // Operator overloading: compare and print tiles.
    bool operator==(const Tile& o) const { return letter_ == o.letter_ && blank_ == o.blank_; }
    bool operator!=(const Tile& o) const { return !(*this == o); }
    friend std::ostream& operator<<(std::ostream& os, const Tile& t) {
        return os << (t.blank_ && t.letter_ == '?' ? '_' : t.letter_);
    }

private:
    char letter_;
    bool blank_;
    static constexpr int kPoints[26] = {1, 3, 3, 2, 1, 4, 2, 4, 1, 8, 5, 1, 3,
                                        1, 1, 3, 10, 1, 1, 1, 1, 4, 4, 8, 4, 10};
};
