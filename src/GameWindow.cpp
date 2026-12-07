#include "GameWindow.hpp"
#include <algorithm>
#include <cmath>
#include <random>
#include <sstream>
#include <stdexcept>



namespace {
constexpr float kPi = 3.14159265f;
constexpr float kCell = 40.f;
constexpr float kBoardX = 22.f, kBoardY = 22.f;
constexpr float kRackX = 28.f, kRackY = 668.f, kRackTile = 52.f, kRackGap = 8.f;
constexpr float kPanelX = 654.f, kPanelW = 308.f, kPanelY = 22.f, kPanelH = 696.f;

const sf::Color kTableTop(64, 56, 52);     // warm charcoal, lighter at the top
const sf::Color kTableBottom(36, 31, 29);
const sf::Color kPaper(240, 230, 208);     // board / ledger paper
const sf::Color kInk(50, 36, 24);          // ink
const sf::Color kInkSoft(120, 102, 82);    // secondary ink
const sf::Color kBrick(160, 58, 46);       // red ink
const sf::Color kGreenInk(52, 92, 60);
const sf::Color kCream(226, 214, 186);     // text on the table
const sf::Color kWoodFace(234, 207, 157);  // tile top
const sf::Color kWoodEdge(170, 132, 82);   // tile side
const sf::Color kWalnut(92, 62, 38);       // rack
const sf::Color kCellPaper(229, 217, 192); // plain squares

sf::Color premiumColor(Premium p) {
    switch (p) {
        case Premium::TripleWord:   return {170, 66, 52};
        case Premium::DoubleWord:   return {224, 172, 160};
        case Premium::TripleLetter: return {58, 92, 122};
        case Premium::DoubleLetter: return {168, 196, 210};
        default:                    return kCellPaper;
    }
}
bool premiumDark(Premium p) { return p == Premium::TripleWord || p == Premium::TripleLetter; }
const char* premiumMult(Premium p) {
    return (p == Premium::TripleWord || p == Premium::TripleLetter) ? "x3" : "x2";
}
const char* premiumKind(Premium p) {
    return (p == Premium::TripleWord || p == Premium::DoubleWord) ? "WORD" : "LETTER";
}
}  // namespace

GameWindow::GameWindow(Game& game, std::string dictionaryStatus)
    : game_(game), dictStatus_(std::move(dictionaryStatus)) {
    sf::ContextSettings settings;
    settings.antialiasingLevel = 8;  
    window_.create(sf::VideoMode(980, 740), "Criss-Crosswords", sf::Style::Titlebar | sf::Style::Close, settings);
    window_.setFramerateLimit(60);

    
    const char* fonts[] = {"assets/font.ttf", "font.ttf",
                           "/usr/share/fonts/truetype/liberation/LiberationSerif-Regular.ttf",
                           "/usr/share/fonts/truetype/noto/NotoSerif-Regular.ttf",
                           "/usr/share/fonts/liberation/LiberationSerif-Regular.ttf",
                           "/System/Library/Fonts/Supplemental/Georgia.ttf",
                           "/System/Library/Fonts/Supplemental/Times New Roman.ttf",
                           "C:/Windows/Fonts/georgia.ttf",
                           "C:/Windows/Fonts/times.ttf",
                           "/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf",
                           "/usr/share/fonts/TTF/DejaVuSerif.ttf",
                           "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                           "C:/Windows/Fonts/arial.ttf"};
    bool loaded = false;
    for (const char* f : fonts)
        if (font_.loadFromFile(f)) { loaded = true; break; }
    if (!loaded) throw std::runtime_error("No font found. Put a TrueType font at assets/font.ttf");

    buildGrain();

    auto always = [] { return true; };
    float bx = kPanelX + 25, fw = kPanelW - 50, hw = (fw - 8) / 2;
    buttons_ = {
        {{bx, 410, fw, 42}, "Play word", [this] { commitPlay(); },
         [this] { return revealed_ && !pending_.empty() && !awaitingBlank_; }, true},
        {{bx, 460, hw, 36}, "Recall", [this] { recall(); }, always},
        {{bx + hw + 8, 460, hw, 36}, "Shuffle", [this] { doShuffle(); }, [this] { return revealed_; }},
        {{bx, 504, hw, 36}, "Pass", [this] { doPass(); }, always},
        {{bx + hw + 8, 504, hw, 36}, "Exchange", [this] { doExchange(); }, always},
    };
    message_ = "Click the rack when you're ready.";
}


void GameWindow::buildGrain() {
    const unsigned n = 256;
    std::vector<sf::Uint8> px(n * n * 4);
    std::mt19937 rng(7);
    for (unsigned i = 0; i < n * n; ++i) {
        sf::Uint8 v = (rng() & 1) ? 255 : 0;
        px[i * 4 + 0] = px[i * 4 + 1] = px[i * 4 + 2] = v;
        px[i * 4 + 3] = static_cast<sf::Uint8>(rng() % 256);
    }
    sf::Image img;
    img.create(n, n, px.data());
    grain_.loadFromImage(img);
    grain_.setRepeated(true);
}

void GameWindow::run() {
    while (window_.isOpen()) {
        sf::Event e;
        while (window_.pollEvent(e)) {
            switch (e.type) {
                case sf::Event::Closed: window_.close(); break;
                case sf::Event::MouseButtonPressed:
                    if (e.mouseButton.button == sf::Mouse::Left)
                        handleClick(static_cast<float>(e.mouseButton.x), static_cast<float>(e.mouseButton.y));
                    break;
                case sf::Event::TextEntered: handleText(e.text.unicode); break;
                case sf::Event::KeyPressed: handleKey(e.key.code); break;
                default: break;
            }
        }
        updateComputerTurn();
        draw();
    }
}


void GameWindow::updateComputerTurn() {
    if (game_.isOver() || game_.currentPlayer().isHuman()) { cpuThinking_ = false; return; }
    if (!cpuThinking_) {
        cpuThinking_ = true;
        cpuClock_.restart();
        message_ = game_.currentPlayer().name() + " is thinking...";
        return;
    }
    if (cpuClock_.getElapsedTime().asMilliseconds() < 900) return;
    cpuThinking_ = false;
    game_.playComputerTurn();
    if (!game_.log().empty()) message_ = game_.log().back();
    turnEnded();
}



sf::FloatRect GameWindow::rackSlotRect(int i) const {
    return {kRackX + i * (kRackTile + kRackGap), kRackY, kRackTile, kRackTile};
}

int GameWindow::findPending(int r, int c) const {
    for (std::size_t i = 0; i < pending_.size(); ++i)
        if (pending_[i].row == r && pending_[i].col == c) return static_cast<int>(i);
    return -1;
}

bool GameWindow::rackSlotUsed(int idx) const {
    for (const auto& p : pending_)
        if (p.rackIndex == idx) return true;
    return false;
}

void GameWindow::handleClick(float x, float y) {
    if (game_.isOver() || !game_.currentPlayer().isHuman()) return;  // not a human turn
    if (awaitingBlank_) { message_ = "Type a letter for the blank (Esc to cancel)."; return; }

    for (auto& b : buttons_)
        if (b.rect.contains(x, y)) {
            if (b.enabled()) b.onClick();
            return;
        }

    const int rackCount = static_cast<int>(game_.currentPlayer().rack().size());
    if (!revealed_) {
        sf::FloatRect area(kRackX, kRackY, 7 * (kRackTile + kRackGap), kRackTile);
        if (area.contains(x, y)) { revealed_ = true; message_ = "Pick a tile, then a square."; }
        return;
    }

    for (int i = 0; i < rackCount; ++i)
        if (rackSlotRect(i).contains(x, y)) {
            if (!rackSlotUsed(i)) selectedRack_ = (selectedRack_ == i) ? -1 : i;
            return;
        }

    int c = static_cast<int>(std::floor((x - kBoardX) / kCell));
    int r = static_cast<int>(std::floor((y - kBoardY) / kCell));
    if (x < kBoardX || y < kBoardY || !Board::inBounds(r, c)) return;

    int existing = findPending(r, c);
    if (existing >= 0) {  // pick a pending tile back up
        pending_.erase(pending_.begin() + existing);
        refreshPreview();
        return;
    }
    if (selectedRack_ >= 0 && !game_.board().occupied(r, c)) {
        Tile t = game_.currentPlayer().rack()[selectedRack_];
        pending_.push_back({r, c, t, selectedRack_});
        selectedRack_ = -1;
        if (t.isBlank()) awaitingBlank_ = true;
        refreshPreview();
    }
}

void GameWindow::handleText(sf::Uint32 u) {
    if (awaitingBlank_ && u < 128 && std::isalpha(static_cast<int>(u))) {
        pending_.back().tile.assign(static_cast<char>(u));
        awaitingBlank_ = false;
        refreshPreview();
    }
}

void GameWindow::handleKey(sf::Keyboard::Key key) {
    if (key == sf::Keyboard::Escape && awaitingBlank_) {
        pending_.pop_back();
        awaitingBlank_ = false;
        refreshPreview();
    } else if (key == sf::Keyboard::Enter && buttons_[0].enabled()) {
        commitPlay();
    }
}



void GameWindow::recall() {
    pending_.clear();
    selectedRack_ = -1;
    awaitingBlank_ = false;
    refreshPreview();
}

void GameWindow::refreshPreview() {
    havePreview_ = false;
    if (pending_.empty()) return;
    if (awaitingBlank_) { message_ = "Which letter should the blank be?"; return; }
    preview_ = game_.previewMove(pending_);
    havePreview_ = true;
}

void GameWindow::turnEnded() {
    pending_.clear();
    selectedRack_ = -1;
    awaitingBlank_ = false;
    havePreview_ = false;
    revealed_ = false;
}

void GameWindow::commitPlay() {
    MoveResult r = game_.playMove(pending_);
    if (!r.ok) { message_ = r.error; return; }
    message_ = game_.isOver() ? "That's the game." : "Good for " + std::to_string(r.total) + ". Pass it along.";
    turnEnded();
}

void GameWindow::doPass() {
    recall();
    game_.passTurn();
    message_ = "Passed.";
    turnEnded();
}

void GameWindow::doExchange() {
    recall();
    std::string msg;
    if (game_.exchangeRack(msg)) { message_ = "Fresh tiles drawn."; turnEnded(); }
    else message_ = msg;
}

void GameWindow::doShuffle() {
    recall();
    game_.shuffleCurrentRack();
}



void GameWindow::drawText(const std::string& s, float x, float y, unsigned size, sf::Color col,
                          bool center, bool bold, float spacing, bool italic) {
    sf::Text t(s, font_, size);
    t.setFillColor(col);
    sf::Uint32 style = sf::Text::Regular;
    if (bold) style |= sf::Text::Bold;
    if (italic) style |= sf::Text::Italic;
    t.setStyle(style);
    if (spacing != 0.f) t.setLetterSpacing(spacing);
    if (center) {
        sf::FloatRect b = t.getLocalBounds();
        t.setPosition(std::floor(x - b.left - b.width / 2), std::floor(y - b.top - b.height / 2));
    } else {
        t.setPosition(x, y);
    }
    window_.draw(t, states_);
}

void GameWindow::drawTextRight(const std::string& s, float rightX, float y, unsigned size, sf::Color col, bool bold) {
    sf::Text t(s, font_, size);
    t.setFillColor(col);
    if (bold) t.setStyle(sf::Text::Bold);
    sf::FloatRect b = t.getLocalBounds();
    t.setPosition(std::floor(rightX - b.left - b.width), y);
    window_.draw(t, states_);
}

void GameWindow::drawRect(float x, float y, float w, float h, sf::Color fill, sf::Color outline, float thick) {
    sf::RectangleShape r({w, h});
    r.setPosition(x, y);
    r.setFillColor(fill);
    r.setOutlineThickness(thick);
    r.setOutlineColor(outline);
    window_.draw(r, states_);
}


void GameWindow::drawRounded(float x, float y, float w, float h, float radius, sf::Color fill,
                             sf::Color outline, float thick) {
    const float r = std::min(radius, std::min(w, h) / 2.f);
    const int seg = 5;
    const float cx[4] = {x + w - r, x + w - r, x + r, x + r};
    const float cy[4] = {y + r, y + h - r, y + h - r, y + r};
    const float a0[4] = {-90.f, 0.f, 90.f, 180.f};
    sf::ConvexShape s;
    s.setPointCount(4 * (seg + 1));
    std::size_t idx = 0;
    for (int k = 0; k < 4; ++k)
        for (int i = 0; i <= seg; ++i) {
            float a = (a0[k] + 90.f * static_cast<float>(i) / seg) * kPi / 180.f;
            s.setPoint(idx++, {cx[k] + r * std::cos(a), cy[k] + r * std::sin(a)});
        }
    s.setFillColor(fill);
    s.setOutlineThickness(thick);
    s.setOutlineColor(outline);
    window_.draw(s, states_);
}


void GameWindow::drawShadow(float x, float y, float w, float h, float radius) {
    for (int i = 0; i < 6; ++i) {
        float g = static_cast<float>(i) * 2.2f;
        drawRounded(x - g, y + 5 - g, w + 2 * g, h + 2 * g, radius + g, sf::Color(0, 0, 0, 14));
    }
}


void GameWindow::drawAging(float x, float y, float w, float h, float radius) {
    for (int i = 0; i < 5; ++i) {
        float g = static_cast<float>(i) * 1.6f;
        drawRounded(x + g, y + g, w - 2 * g, h - 2 * g, std::max(radius - g * 0.8f, 2.f),
                    sf::Color(0, 0, 0, 0), sf::Color(150, 110, 60, 14), -1.6f);
    }
}

void GameWindow::drawStar(float cx, float cy, float outer, float inner, int points, sf::Color col) {
    sf::ConvexShape s;
    s.setPointCount(static_cast<std::size_t>(points) * 2);
    for (int i = 0; i < points * 2; ++i) {
        float a = (-90.f + 180.f * static_cast<float>(i) / points) * kPi / 180.f;
        float r = (i % 2 == 0) ? outer : inner;
        s.setPoint(static_cast<std::size_t>(i), {cx + r * std::cos(a), cy + r * std::sin(a)});
    }
    s.setFillColor(col);
    window_.draw(s, states_);
}

void GameWindow::drawGrain(float x, float y, float w, float h, sf::Uint8 alpha) {
    sf::Sprite sp(grain_, sf::IntRect(0, 0, static_cast<int>(w), static_cast<int>(h)));
    sp.setPosition(x, y);
    sp.setColor(sf::Color(255, 255, 255, alpha));
    window_.draw(sp);
}

std::vector<std::string> GameWindow::wrap(const std::string& s, std::size_t maxChars) {
    std::vector<std::string> lines;
    std::istringstream in(s);
    std::string word, line;
    while (in >> word) {
        if (!line.empty() && line.size() + 1 + word.size() > maxChars) { lines.push_back(line); line.clear(); }
        line += (line.empty() ? "" : " ") + word;
    }
    if (!line.empty()) lines.push_back(line);
    return lines;
}


void GameWindow::drawTile(float x, float y, float size, const Tile& t, bool pending, bool selected,
                          bool faceDown, unsigned seed) {
    unsigned h = seed * 2654435761u;
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
    float jr = (static_cast<int>(h % 201) - 100) / 100.f;
    float jx = (static_cast<int>((h >> 8) % 201) - 100) / 100.f;
    float jy = (static_cast<int>((h >> 16) % 201) - 100) / 100.f;
    int tone = static_cast<int>((h >> 4) % 17) - 8;

    sf::Transform tf;
    if (seed) {
        tf.translate(jx * 0.7f, jy * 0.7f);
        tf.rotate(jr * 1.1f, x + size / 2, y + size / 2);
    }
    states_.transform = tf;

    auto shade = [](sf::Color c, int d) {
        auto cl = [](int v) { return static_cast<sf::Uint8>(std::max(0, std::min(255, v))); };
        return sf::Color(cl(c.r + d), cl(c.g + d), cl(c.b + d / 2), c.a);
    };
    sf::Color face = shade(faceDown ? sf::Color(214, 184, 132) : kWoodFace, tone);
    sf::Color edge = shade(kWoodEdge, tone);

    drawRounded(x + 0.5f, y + 3, size, size, 8, sf::Color(0, 0, 0, 70));
    drawRounded(x, y + 2, size, size, 8, edge);
    drawRounded(x, y, size, size, 8, face,
                (selected || pending) ? sf::Color(150, 50, 40) : sf::Color(0, 0, 0, 0),
                (selected || pending) ? 2.f : 0.f);

    if (!faceDown) {
        drawRect(x + 7, y + 1, size - 14, 1, sf::Color(255, 250, 235, 120));  // top highlight
        if (t.letter() != '?')
            drawText(std::string(1, t.letter()), x + size / 2, y + size / 2 - 2,
                     static_cast<unsigned>(size * 0.56f), t.isBlank() ? kBrick : kInk, true, true);
        if (!t.isBlank())
            drawText(std::to_string(t.points()), x + size * 0.79f, y + size * 0.77f,
                     static_cast<unsigned>(size * 0.23f), sf::Color(100, 74, 44), true);
    }
    states_ = sf::RenderStates::Default;
}

void GameWindow::drawBoard() {
    const Board& b = game_.board();
    const float side = kCell * 15;
    const float px = kBoardX - 12, py = kBoardY - 12, pw = side + 24;

    
    drawShadow(px, py, pw, pw, 16);
    drawRounded(px, py, pw, pw, 16, kPaper);
    drawGrain(px + 6, py + 6, pw - 12, pw - 12, 22);
    drawAging(px, py, pw, pw, 16);
    drawRounded(kBoardX - 7, kBoardY - 7, side + 14, side + 14, 11, sf::Color(0, 0, 0, 0), sf::Color(50, 36, 24, 150), -1.5f);

    for (int r = 0; r < Board::kSize; ++r)
        for (int c = 0; c < Board::kSize; ++c) {
            float x = kBoardX + c * kCell, y = kBoardY + r * kCell;
            Premium p = b.premiumAt(r, c);
            drawRounded(x + 1.5f, y + 1.5f, kCell - 3, kCell - 3, 6, premiumColor(p));
            if (!b.occupied(r, c)) {
                if (r == Board::kCenter && c == Board::kCenter) {
                    drawStar(x + kCell / 2, y + kCell / 2, 15, 6.5f, 8, sf::Color(100, 40, 34));
                } else if (p != Premium::None) {
                    sf::Color tc = premiumDark(p) ? sf::Color(246, 236, 214) : sf::Color(84, 44, 38);
                    if (p == Premium::DoubleLetter) tc = sf::Color(36, 62, 84);
                    drawText(premiumMult(p), x + kCell / 2, y + 15, 15, tc, true, true);
                    drawText(premiumKind(p), x + kCell / 2, y + 29, 8, tc, true, false, 0.8f);
                }
            }
        }

    
    if (selectedRack_ >= 0 && !awaitingBlank_) {
        sf::Vector2i mp = sf::Mouse::getPosition(window_);
        int c = static_cast<int>(std::floor((mp.x - kBoardX) / kCell));
        int r = static_cast<int>(std::floor((mp.y - kBoardY) / kCell));
        if (mp.x >= kBoardX && mp.y >= kBoardY && Board::inBounds(r, c) && !b.occupied(r, c) && findPending(r, c) < 0)
            drawRounded(kBoardX + c * kCell + 1.5f, kBoardY + r * kCell + 1.5f, kCell - 3, kCell - 3, 6,
                        sf::Color(255, 250, 230, 90), sf::Color(150, 50, 40, 210), -2.f);
    }

    for (int r = 0; r < Board::kSize; ++r)
        for (int c = 0; c < Board::kSize; ++c)
            if (b.occupied(r, c))
                drawTile(kBoardX + c * kCell + 2, kBoardY + r * kCell + 1, kCell - 4, b.tileAt(r, c), false, false, false, static_cast<unsigned>(r * 15 + c + 1));
    for (const auto& p : pending_)
        drawTile(kBoardX + p.col * kCell + 2, kBoardY + p.row * kCell + 1, kCell - 4, p.tile, true, false, false, static_cast<unsigned>(p.row * 15 + p.col + 1));

    if (game_.isOver()) {
        drawRounded(px, py, pw, pw, 16, sf::Color(240, 230, 208, 228));
        std::string who;
        for (auto i : game_.winners()) who += (who.empty() ? "" : " & ") + game_.player(i).name();
        drawText("That's the game", kBoardX + side / 2, kBoardY + 255, 46, kInk, true, false, 0.f, true);
        drawRounded(kBoardX + side / 2 - 60, kBoardY + 291, 120, 3, 1.5f, kBrick);
        drawText(game_.winners().size() > 1 ? "Drawn between " + who : who + " takes it", kBoardX + side / 2, kBoardY + 330, 26, kBrick, true, false, 0.f, true);
    }
}

void GameWindow::drawRack() {
    const float trayW = 7 * (kRackTile + kRackGap) - kRackGap;
    drawText(game_.currentPlayer().name() + "'s rack", kRackX - 8, kRackY - 30, 14, kCream, false, false, 0.f, true);

    
    drawShadow(kRackX - 14, kRackY - 12, trayW + 28, kRackTile + 28, 14);
    drawRounded(kRackX - 14, kRackY - 12, trayW + 28, kRackTile + 28, 14, kWalnut);
    drawRounded(kRackX - 7, kRackY - 5, trayW + 14, kRackTile + 14, 10, sf::Color(66, 44, 26));
    drawGrain(kRackX - 9, kRackY - 7, trayW + 18, kRackTile + 18, 26);

    const auto& rack = game_.currentPlayer().rack();
    if (!revealed_) {
        for (std::size_t i = 0; i < rack.size(); ++i) {
            auto rc = rackSlotRect(static_cast<int>(i));
            drawTile(rc.left, rc.top, kRackTile, Tile('A'), false, false, true, 300 + static_cast<unsigned>(i));
        }
        if (!game_.isOver())
            drawText(game_.currentPlayer().isHuman() ? "Your turn, " + game_.currentPlayer().name() + ". Click the rack."
                                                   : game_.currentPlayer().name() + " is thinking...", 548, kRackY + kRackTile / 2, 14, kCream, true, false, 0.f, true);
        return;
    }
    for (std::size_t i = 0; i < rack.size(); ++i) {
        auto rc = rackSlotRect(static_cast<int>(i));
        if (!rackSlotUsed(static_cast<int>(i))) {
            bool sel = static_cast<int>(i) == selectedRack_;
            drawTile(rc.left, rc.top - (sel ? 6.f : 0.f), kRackTile, rack[i], false, sel, false, 300 + static_cast<unsigned>(i));
        }
    }
}

void GameWindow::drawPanel() {
    
    drawShadow(kPanelX, kPanelY, kPanelW, kPanelH, 16);
    drawRounded(kPanelX, kPanelY, kPanelW, kPanelH, 16, kPaper);
    drawGrain(kPanelX + 6, kPanelY + 6, kPanelW - 12, kPanelH - 12, 22);
    drawAging(kPanelX, kPanelY, kPanelW, kPanelH, 16);
    drawRounded(kPanelX + 8, kPanelY + 8, kPanelW - 16, kPanelH - 16, 11, sf::Color(0, 0, 0, 0), sf::Color(50, 36, 24, 150), -1.5f);

    const float x = kPanelX + 25, right = kPanelX + kPanelW - 25;

    
    drawText("Criss-Crosswords", x, 40, 27, kInk, false, false, 0.f, true);
    drawText("a game of letters", x, 74, 13, kInkSoft, false, false, 0.f, true);
    drawRect(x, 96, right - x, 2, kInk);
    drawRect(x, 100, right - x, 1, kInk);

    // ledger of scores
    float y = 114;
    for (std::size_t i = 0; i < game_.playerCount(); ++i) {
        const auto& p = game_.player(i);
        bool cur = (i == game_.currentIndex()) && !game_.isOver();
        if (cur) {  // small ink pointer
            sf::CircleShape tri(5, 3);
            tri.setOrigin(5, 5);
            tri.setRotation(90);
            tri.setPosition(x + 4, y + 14);
            tri.setFillColor(kBrick);
            window_.draw(tri);
        }
        drawText(p.name(), x + 16, y, 19, kInk, false, cur, 0.f, !cur);
        drawTextRight(std::to_string(p.score()), right, y - 1, 21, cur ? kBrick : kInk, true);
        drawRect(x, y + 30, right - x, 1, sf::Color(80, 60, 40, 90));
        y += 36;
    }

    drawText(std::to_string(game_.tilesInBag()) + " tiles left in the bag", x, 266, 13, kInkSoft, false, false, 0.f, true);
    drawText(dictStatus_, x, 285, 10, sf::Color(150, 132, 108), false, false, 0.5f);

    // the move under consideration
    drawRounded(x, 308, right - x, 88, 10, sf::Color(255, 250, 238, 110), sf::Color(80, 60, 40, 120), -1.f);
    float ty = 316;
    if (havePreview_ && preview_.ok) {
        drawText("+" + std::to_string(preview_.total), x + 10, ty - 2, 26, kGreenInk, false, true);
        if (preview_.bingo) drawText("all seven!  +50", right - 112, ty + 9, 13, kBrick, false, false, 0.f, true);
        ty += 34;
        for (const auto& w : preview_.words) {
            if (ty > 372) break;
            drawText(w.text, x + 10, ty, 13, kInk);
            drawTextRight(std::to_string(w.points), right - 10, ty, 13, kInkSoft);
            ty += 17;
        }
    } else {
        bool err = havePreview_ && !preview_.ok;
        std::string msg = err ? preview_.error : message_;
        for (const auto& line : wrap(msg, 27)) {
            if (ty > 372) break;
            drawText(line, x + 10, ty, 14, err ? kBrick : kInk, false, false, 0.f, !err);
            ty += 19;
        }
    }

    // buttons: hairline boxes, one filled
    sf::Vector2i mp = sf::Mouse::getPosition(window_);
    for (const auto& b : buttons_) {
        bool en = b.enabled() && !game_.isOver() && game_.currentPlayer().isHuman();
        bool hover = en && b.rect.contains(static_cast<float>(mp.x), static_cast<float>(mp.y));
        sf::Color fill(0, 0, 0, 0), line = en ? kInk : sf::Color(80, 60, 40, 80), text = en ? kInk : sf::Color(150, 132, 108);
        if (b.primary) {
            fill = !en ? sf::Color(200, 188, 164) : hover ? sf::Color(84, 52, 36) : kInk;
            text = sf::Color(240, 230, 208);
            line = fill;
        } else if (hover) {
            fill = sf::Color(222, 208, 176);
        }
        drawRounded(b.rect.left, b.rect.top, b.rect.width, b.rect.height, 11, fill, line, -1.5f);
        drawText(b.label, b.rect.left + b.rect.width / 2, b.rect.top + b.rect.height / 2, 13, text, true, false, 0.4f);
    }

    // chronicle
    drawText("Moves so far", x, 556, 14, kInkSoft, false, false, 0.f, true);
    drawRect(x, 579, right - x, 1, kInk);
    const auto& log = game_.log();
    std::size_t start = log.size() > 6 ? log.size() - 6 : 0;
    float ly = 586;
    for (std::size_t i = start; i < log.size(); ++i, ly += 19) drawText(log[i], x, ly, 13, kInk, false, false, 0.f, true);
}

void GameWindow::draw() {
    window_.clear(kTableBottom);
    sf::VertexArray bg(sf::Quads, 4);
    bg[0] = sf::Vertex(sf::Vector2f(0, 0), kTableTop);
    bg[1] = sf::Vertex(sf::Vector2f(980, 0), kTableTop);
    bg[2] = sf::Vertex(sf::Vector2f(980, 740), kTableBottom);
    bg[3] = sf::Vertex(sf::Vector2f(0, 740), kTableBottom);
    window_.draw(bg);
    drawGrain(0, 0, 980, 740, 20);
    drawBoard();
    drawRack();
    drawPanel();
    window_.display();
}
