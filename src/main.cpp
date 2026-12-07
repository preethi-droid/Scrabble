#include <iostream>
#include <memory>
#include "Game.hpp"
#include "GameWindow.hpp"
#include "Players.hpp"


int main(int argc, char** argv) {
    std::vector<std::string> specs;
    bool verbose = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-v") { verbose = true; continue; }
        if (specs.size() < 4) specs.push_back(arg);
    }
    while (specs.size() < 2) specs.push_back("Player " + std::to_string(specs.size() + 1));

    auto dict = std::make_shared<Dictionary>();
    bool ok = dict->loadFirstAvailable({"assets/words.txt", "words.txt", "/usr/share/dict/words",
                                        "/usr/share/dict/american-english"});
    std::string status = ok ? "Dictionary: " + std::to_string(dict->size()) + " words"
                            : "No word list found: all words accepted";
    std::cout << status << "\n";

    try {
        std::vector<std::unique_ptr<Player>> players;
        for (std::size_t i = 0; i < specs.size(); ++i) players.push_back(PlayerFactory::create(specs[i], i));

        Game game(std::move(players), dict);
        if (verbose) game.addObserver(std::make_shared<ConsoleLogger>());

        GameWindow window(game, status);
        window.run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
