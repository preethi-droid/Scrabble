#pragma once
#include <memory>
#include <string>

enum class Premium { None, DoubleLetter, TripleLetter, DoubleWord, TripleWord };


class Square {
public:
    virtual ~Square() = default;

    [[nodiscard]] virtual int letterMultiplier() const { return 1; }
    [[nodiscard]] virtual int wordMultiplier() const { return 1; }
    [[nodiscard]] virtual Premium premium() const = 0;       // pure virtual
    [[nodiscard]] virtual std::string name() const = 0;      // pure virtual
    [[nodiscard]] virtual std::unique_ptr<Square> clone() const = 0;  // "virtual copy constructor"
};

// Middle layer of the hierarchy: shared behaviour for letter bonuses...
class LetterPremiumSquare : public Square {
public:
    int letterMultiplier() const override { return multiplier_; }

protected:
    explicit LetterPremiumSquare(int multiplier) : multiplier_(multiplier) {}

private:
    int multiplier_;
};

// ...and for word bonuses.
class WordPremiumSquare : public Square {
public:
    int wordMultiplier() const override { return multiplier_; }

protected:
    explicit WordPremiumSquare(int multiplier) : multiplier_(multiplier) {}

private:
    int multiplier_;
};

class PlainSquare final : public Square {
public:
    Premium premium() const override { return Premium::None; }
    std::string name() const override { return "plain"; }
    std::unique_ptr<Square> clone() const override { return std::make_unique<PlainSquare>(*this); }
};

class DoubleLetterSquare final : public LetterPremiumSquare {
public:
    DoubleLetterSquare() : LetterPremiumSquare(2) {}
    Premium premium() const override { return Premium::DoubleLetter; }
    std::string name() const override { return "double letter"; }
    std::unique_ptr<Square> clone() const override { return std::make_unique<DoubleLetterSquare>(*this); }
};

class TripleLetterSquare final : public LetterPremiumSquare {
public:
    TripleLetterSquare() : LetterPremiumSquare(3) {}
    Premium premium() const override { return Premium::TripleLetter; }
    std::string name() const override { return "triple letter"; }
    std::unique_ptr<Square> clone() const override { return std::make_unique<TripleLetterSquare>(*this); }
};

class DoubleWordSquare final : public WordPremiumSquare {
public:
    DoubleWordSquare() : WordPremiumSquare(2) {}
    Premium premium() const override { return Premium::DoubleWord; }
    std::string name() const override { return "double word"; }
    std::unique_ptr<Square> clone() const override { return std::make_unique<DoubleWordSquare>(*this); }
};

class TripleWordSquare final : public WordPremiumSquare {
public:
    TripleWordSquare() : WordPremiumSquare(3) {}
    Premium premium() const override { return Premium::TripleWord; }
    std::string name() const override { return "triple word"; }
    std::unique_ptr<Square> clone() const override { return std::make_unique<TripleWordSquare>(*this); }
};

// The centre star: a double-word square with its own identity.
class CenterSquare final : public WordPremiumSquare {
public:
    CenterSquare() : WordPremiumSquare(2) {}
    Premium premium() const override { return Premium::DoubleWord; }
    std::string name() const override { return "centre star"; }
    std::unique_ptr<Square> clone() const override { return std::make_unique<CenterSquare>(*this); }
};

// FACTORY FUNCTION: callers ask for a kind of square and get the right subclass.
inline std::unique_ptr<Square> makeSquare(Premium p, bool isCenter = false) {
    if (isCenter) return std::make_unique<CenterSquare>();
    switch (p) {
        case Premium::DoubleLetter: return std::make_unique<DoubleLetterSquare>();
        case Premium::TripleLetter: return std::make_unique<TripleLetterSquare>();
        case Premium::DoubleWord:   return std::make_unique<DoubleWordSquare>();
        case Premium::TripleWord:   return std::make_unique<TripleWordSquare>();
        default:                    return std::make_unique<PlainSquare>();
    }
}
