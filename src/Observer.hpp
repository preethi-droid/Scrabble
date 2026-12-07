#pragma once
#include <iostream>
#include <memory>
#include <string>
#include <vector>

class GameObserver {
public:
    virtual ~GameObserver() = default;
    virtual void onEvent(const std::string& text) = 0;
    virtual void onGameOver(const std::vector<std::string>& /*winnerNames*/) {}  // optional
};

// Keeps the "Recent moves" list shown in the window.
class HistoryLog final : public GameObserver {
public:
    void onEvent(const std::string& text) override { lines_.push_back(text); }
    const std::vector<std::string>& lines() const { return lines_; }

private:
    std::vector<std::string> lines_;
};

// Prints every event to the terminal (run the game with -v).
class ConsoleLogger final : public GameObserver {
public:
    void onEvent(const std::string& text) override { std::cout << text << "\n"; }
    void onGameOver(const std::vector<std::string>& winners) override {
        std::cout << "Winner(s):";
        for (const auto& w : winners) std::cout << " " << w;
        std::cout << "\n";
    }
};
