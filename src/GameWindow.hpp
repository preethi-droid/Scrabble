#pragma once
#include <SFML/Graphics.hpp>
#include <functional>
#include <string>
#include <vector>
#include "Game.hpp"


class GameWindow {
public:
    GameWindow(Game& game, std::string dictionaryStatus);
    void run();

private:
    struct Button {
        sf::FloatRect rect;
        std::string label;
        std::function<void()> onClick;
        std::function<bool()> enabled;
        bool primary = false;
    };

    // events
    void handleClick(float x, float y);
    void handleText(sf::Uint32 unicode);
    void handleKey(sf::Keyboard::Key key);

    // actions
    void recall();
    void commitPlay();
    void doPass();
    void doExchange();
    void doShuffle();
    void refreshPreview();
    void turnEnded();
    void updateComputerTurn();

    // helpers
    int findPending(int r, int c) const;
    bool rackSlotUsed(int idx) const;
    sf::FloatRect rackSlotRect(int i) const;
    void buildGrain();

    // drawing
    void draw();
    void drawBoard();
    void drawRack();
    void drawPanel();
    void drawTile(float x, float y, float size, const Tile& t, bool pending, bool selected,
                  bool faceDown = false, unsigned seed = 0);
    void drawText(const std::string& s, float x, float y, unsigned size, sf::Color col,
                  bool center = false, bool bold = false, float spacing = 0.f, bool italic = false);
    void drawTextRight(const std::string& s, float rightX, float y, unsigned size, sf::Color col, bool bold = false);
    void drawRect(float x, float y, float w, float h, sf::Color fill,
                  sf::Color outline = sf::Color(0, 0, 0, 0), float thick = 0.f);
    void drawRounded(float x, float y, float w, float h, float radius, sf::Color fill,
                     sf::Color outline = sf::Color(0, 0, 0, 0), float thick = 0.f);
    void drawStar(float cx, float cy, float outer, float inner, int points, sf::Color col);
    void drawShadow(float x, float y, float w, float h, float radius);
    void drawAging(float x, float y, float w, float h, float radius);
    void drawGrain(float x, float y, float w, float h, sf::Uint8 alpha);
    static std::vector<std::string> wrap(const std::string& s, std::size_t maxChars);

    Game& game_;
    std::string dictStatus_;
    sf::RenderWindow window_;
    sf::Font font_;
    sf::Texture grain_;
    sf::RenderStates states_;  // per-tile transform (tiny hand-placed tilt)
    std::vector<Button> buttons_;

    std::vector<Placement> pending_;
    int selectedRack_ = -1;
    bool awaitingBlank_ = false;
    bool revealed_ = false;
    bool havePreview_ = false;
    MoveResult preview_;
    std::string message_;

    sf::Clock cpuClock_;
    bool cpuThinking_ = false;
};
