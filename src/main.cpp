#include <iostream>
#include <memory>
#include "Game.hpp"
#include "GameWindow.hpp"

// Usage: ./scrabble [player names...]   (2-4 players, default "Player 1" "Player 2")
int main(int argc, char** argv) {
    std::vector<std::string> names;
    for (int i = 1; i < argc && names.size() < 4; ++i) names.emplace_back(argv[i]);
    while (names.size() < 2) names.push_back("Player " + std::to_string(names.size() + 1));

    auto dict = std::make_shared<Dictionary>();
    bool ok = dict->loadFirstAvailable({"assets/words.txt", "words.txt", "/usr/share/dict/words",
                                        "/usr/share/dict/american-english"});
    std::string status = ok ? "Dictionary: " + std::to_string(dict->size()) + " words"
                            : "No word list found: all words accepted";
    std::cout << status << "\n";

    try {
        Game game(names, dict);
        GameWindow window(game, status);
        window.run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
