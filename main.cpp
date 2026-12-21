#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace Config {
    constexpr unsigned int WINDOW_WIDTH = 800;
    constexpr unsigned int WINDOW_HEIGHT = 600;
    constexpr int MENU_ITEMS = 4;
    constexpr int GRID_COLS = 6;
    constexpr int GRID_ROWS = 7;
    constexpr float BLOCK_GAP = 2.f;
    constexpr float BLOCK_TOP_OFFSET = 50.f;
    constexpr float BLOCK_HEIGHT = 25.f;
    constexpr float BLOCK_WIDTH =
        (static_cast<float>(WINDOW_WIDTH) - (GRID_COLS - 1) * BLOCK_GAP) / GRID_COLS;
    constexpr const char* SAVE_FILE = "zapis.txt";
}

enum class GameStateMode {
    Menu,
    Playing,
    Scores,
    Exiting
};

struct BlockData {
    float x = 0.f;
    float y = 0.f;
    int hp = 1;
};

class paletka {
private:
    sf::RectangleShape shape;
    float x = 0.f;
    float y = 0.f;
    float szerokosc = 100.f;
    float wysokosc = 20.f;
    float predkosc = 8.f;

public:
    paletka(float x, float y, float szerokosc, float wysokosc, float predkosc);

    void setPosition(sf::Vector2f pos);
    void moveLeft();
    void moveRight();
    void clampToBounds(float width);
    void draw(sf::RenderTarget& target) const;

    float getX() const;
    float getY() const;
    float getSzerokosc() const;
    float getWysokosc() const;
};

class Stone : public sf::RectangleShape {
private:
    int m_punktyZycia = 1;
    bool m_jestZniszczony = false;
    static const std::array<sf::Color, 4> m_colorLUT;

public:
    Stone(sf::Vector2f startPos, sf::Vector2f rozmiar, int hp);

    void aktualizujKolor();
    bool isDestroyed() const;
    int getHP() const;
    void drawStone(sf::RenderTarget& target) const;
    void trafienie();
};

class pilka {
private:
    float x = 0.f;
    float y = 0.f;
    float vx = 4.f;
    float vy = -3.f;
    float radius = 8.f;
    sf::CircleShape shape;

public:
    pilka(float x, float y, float vx, float vy, float radius);

    void reset(sf::Vector2f pos, sf::Vector2f vel);
    void move();
    void draw(sf::RenderTarget& target) const;
    void bounceX();
    void bounceY();
    void collideWalls(float width, float height);
    bool collidePaddle(const paletka& p);
    bool collideStone(const Stone& s);

    float getX() const;
    float getY() const;
    float getVx() const;
    float getVy() const;
    float getRadius() const;
};

class GameState {
private:
    sf::Vector2f paddlePosition{};
    sf::Vector2f ballPosition{};
    sf::Vector2f ballVelocity{};
    std::vector<BlockData> blocks;

public:
    GameState() = default;
    GameState(const paletka& p, const pilka& b, const std::vector<Stone>& stones);

    void capture(const paletka& p, const pilka& b, const std::vector<Stone>& stones);
    bool saveToFile(const std::string& filename) const;
    bool loadFromFile(const std::string& filename);
    void apply(paletka& p, pilka& b, std::vector<Stone>& stones, sf::Vector2f blockSize) const;
};

class Menu {
private:
    const sf::Font& m_font;
    std::array<std::string, Config::MENU_ITEMS> m_labels = {
        "Nowa gra",
        "Wczytaj gre",
        "Ostatnie wyniki",
        "Wyjscie"
    };
    std::vector<sf::Text> m_items;
    int m_selectedItem = 0;
    float m_width = 800.f;
    float m_height = 600.f;

    static constexpr sf::Color PINK_NORMAL{255, 105, 180};
    static constexpr sf::Color PINK_SELECTED{255, 210, 235};

    void refreshColors();

public:
    Menu(const sf::Font& font, float width, float height);

    void przesunG();
    void przesunD();
    int getSelectedItem() const;
    void draw(sf::RenderTarget& target) const;
};

class Game {
private:
    sf::Font m_font;
    sf::RenderWindow m_window;
    sf::Clock m_deltaClock;
    std::optional<Menu> m_menu;
    GameStateMode m_state = GameStateMode::Menu;
    paletka m_paletka;
    pilka m_pilka;
    std::vector<Stone> m_bloki;
    bool m_paused = false;
    int m_score = 0;
    std::optional<sf::Text> m_scoreText;
    std::optional<sf::Text> m_pauseText;
    std::optional<sf::Text> m_bannerText;
    std::optional<sf::Text> m_scoresTitle;
    std::optional<sf::Text> m_scoresValue;
    std::optional<sf::Text> m_scoresHint;
    float m_bannerTimer = 0.f;

    static bool loadFont(sf::Font& font);
    void initTexts();
    void setBanner(const std::string& text, float seconds = 2.f);
    void resetLevel();
    void processEvents();
    void update(sf::Time dt);
    void render();

public:
    Game();
    void run();
};

paletka::paletka(float x, float y, float szerokosc, float wysokosc, float predkosc)
    : x(x), y(y), szerokosc(szerokosc), wysokosc(wysokosc), predkosc(predkosc) {
    shape.setSize({szerokosc, wysokosc});
    shape.setOrigin({szerokosc / 2.f, wysokosc / 2.f});
    shape.setPosition({x, y});
    shape.setFillColor(sf::Color(220, 70, 70));
}

void paletka::setPosition(sf::Vector2f pos) {
    x = pos.x;
    y = pos.y;
    shape.setPosition({x, y});
}

void paletka::moveLeft() {
    x -= predkosc;
    shape.setPosition({x, y});
}

void paletka::moveRight() {
    x += predkosc;
    shape.setPosition({x, y});
}

void paletka::clampToBounds(float width) {
    if (x - szerokosc / 2.f < 0.f) {
        x = szerokosc / 2.f;
    }
    if (x + szerokosc / 2.f > width) {
        x = width - szerokosc / 2.f;
    }
    shape.setPosition({x, y});
}

void paletka::draw(sf::RenderTarget& target) const {
    target.draw(shape);
}

float paletka::getX() const { return x; }
float paletka::getY() const { return y; }
float paletka::getSzerokosc() const { return szerokosc; }
float paletka::getWysokosc() const { return wysokosc; }

const std::array<sf::Color, 4> Stone::m_colorLUT = {
    sf::Color::Transparent,
    sf::Color(220, 75, 75),
    sf::Color(235, 200, 60),
    sf::Color(70, 145, 235)
};

Stone::Stone(sf::Vector2f startPos, sf::Vector2f rozmiar, int hp)
    : m_punktyZycia(hp), m_jestZniszczony(hp <= 0) {
    setPosition(startPos);
    setSize(rozmiar);
    setOutlineThickness(2.f);
    setOutlineColor(sf::Color(15, 15, 22));
    aktualizujKolor();
}

void Stone::aktualizujKolor() {
    if (m_punktyZycia >= 0 && m_punktyZycia < static_cast<int>(m_colorLUT.size())) {
        setFillColor(m_colorLUT[static_cast<size_t>(m_punktyZycia)]);
    }
}

bool Stone::isDestroyed() const { return m_jestZniszczony; }
int Stone::getHP() const { return m_punktyZycia; }

void Stone::drawStone(sf::RenderTarget& target) const {
    if (!m_jestZniszczony) {
        target.draw(*this);
    }
}

void Stone::trafienie() {
    if (m_jestZniszczony) return;
    --m_punktyZycia;
    aktualizujKolor();
    if (m_punktyZycia <= 0) {
        m_jestZniszczony = true;
    }
}

pilka::pilka(float x, float y, float vx, float vy, float radius)
    : x(x), y(y), vx(vx), vy(vy), radius(radius) {
    shape.setRadius(radius);
    shape.setOrigin({radius, radius});
    shape.setPosition({x, y});
    shape.setFillColor(sf::Color::White);
}

void pilka::reset(sf::Vector2f pos, sf::Vector2f vel) {
    x = pos.x;
    y = pos.y;
    vx = vel.x;
    vy = vel.y;
    shape.setPosition({x, y});
}

void pilka::move() {
    x += vx;
    y += vy;
    shape.setPosition({x, y});
}

void pilka::draw(sf::RenderTarget& target) const {
    target.draw(shape);
}

void pilka::bounceX() { vx = -vx; }
void pilka::bounceY() { vy = -vy; }

void pilka::collideWalls(float width, float height) {
    (void)height;
    if (x - radius <= 0.f) {
        bounceX();
        x = radius;
        shape.setPosition({x, y});
    }
    if (x + radius >= width) {
        bounceX();
        x = width - radius;
        shape.setPosition({x, y});
    }
    if (y - radius <= 0.f) {
        bounceY();
        y = radius;
        shape.setPosition({x, y});
    }
}

bool pilka::collidePaddle(const paletka& p) {
    const float halfW = p.getSzerokosc() / 2.f;
    const float halfH = p.getWysokosc() / 2.f;

    if (x + radius >= p.getX() - halfW &&
        x - radius <= p.getX() + halfW &&
        y + radius >= p.getY() - halfH &&
        y - radius <= p.getY() + halfH &&
        vy > 0.f) {
        const float offset = (x - p.getX()) / halfW;
        const float clampedOffset = std::clamp(offset, -1.f, 1.f);
        const float speed = std::hypot(vx, vy);
        const float angle = clampedOffset * 1.05f;
        vx = speed * std::sin(angle);
        vy = -std::abs(speed * std::cos(angle));
        y = p.getY() - halfH - radius;
        shape.setPosition({x, y});
        return true;
    }
    return false;
}

bool pilka::collideStone(const Stone& s) {
    if (s.isDestroyed()) return false;

    const sf::Vector2f pos = s.getPosition();
    const sf::Vector2f size = s.getSize();
    const float closestX = std::clamp(x, pos.x, pos.x + size.x);
    const float closestY = std::clamp(y, pos.y, pos.y + size.y);
    const float dx = x - closestX;
    const float dy = y - closestY;

    if ((dx * dx + dy * dy) <= (radius * radius)) {
        const float overlapLeft = (x + radius) - pos.x;
        const float overlapRight = (pos.x + size.x) - (x - radius);
        const float overlapTop = (y + radius) - pos.y;
        const float overlapBottom = (pos.y + size.y) - (y - radius);
        const float minOverlapX = std::min(overlapLeft, overlapRight);
        const float minOverlapY = std::min(overlapTop, overlapBottom);

        if (minOverlapX < minOverlapY) {
            bounceX();
            x += (overlapLeft < overlapRight) ? -minOverlapX : minOverlapX;
        } else {
            bounceY();
            y += (overlapTop < overlapBottom) ? -minOverlapY : minOverlapY;
        }
        shape.setPosition({x, y});
        return true;
    }
    return false;
}

float pilka::getX() const { return x; }
float pilka::getY() const { return y; }
float pilka::getVx() const { return vx; }
float pilka::getVy() const { return vy; }
float pilka::getRadius() const { return radius; }

GameState::GameState(const paletka& p, const pilka& b, const std::vector<Stone>& stones) {
    capture(p, b, stones);
}

void GameState::capture(const paletka& p, const pilka& b, const std::vector<Stone>& stones) {
    paddlePosition = {p.getX(), p.getY()};
    ballPosition = {b.getX(), b.getY()};
    ballVelocity = {b.getVx(), b.getVy()};
    blocks.clear();
    blocks.reserve(stones.size());
    for (const auto& s : stones) {
        if (!s.isDestroyed()) {
            blocks.push_back({s.getPosition().x, s.getPosition().y, s.getHP()});
        }
    }
}

bool GameState::saveToFile(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) return false;

    file << "PADDLE " << paddlePosition.x << " " << paddlePosition.y << "\n";
    file << "BALL " << ballPosition.x << " " << ballPosition.y << " "
         << ballVelocity.x << " " << ballVelocity.y << "\n";
    file << "BLOCKS_COUNT " << blocks.size() << "\n";
    for (const auto& block : blocks) {
        file << block.x << " " << block.y << " " << block.hp << "\n";
    }
    return static_cast<bool>(file);
}

bool GameState::loadFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) return false;

    std::string label;
    sf::Vector2f loadedPaddle{};
    sf::Vector2f loadedBallPos{};
    sf::Vector2f loadedBallVel{};

    if (!(file >> label >> loadedPaddle.x >> loadedPaddle.y) || label != "PADDLE") return false;
    if (!(file >> label >> loadedBallPos.x >> loadedBallPos.y >> loadedBallVel.x >> loadedBallVel.y) || label != "BALL") return false;

    int blocksCount = 0;
    if (!(file >> label >> blocksCount) || label != "BLOCKS_COUNT" || blocksCount < 0) return false;

    std::vector<BlockData> loadedBlocks;
    loadedBlocks.reserve(static_cast<size_t>(blocksCount));
    for (int i = 0; i < blocksCount; ++i) {
        BlockData data{};
        if (!(file >> data.x >> data.y >> data.hp)) return false;
        loadedBlocks.push_back(data);
    }

    paddlePosition = loadedPaddle;
    ballPosition = loadedBallPos;
    ballVelocity = loadedBallVel;
    blocks = std::move(loadedBlocks);
    return true;
}

void GameState::apply(paletka& p, pilka& b, std::vector<Stone>& stones, sf::Vector2f blockSize) const {
    p.setPosition(paddlePosition);
    b.reset(ballPosition, ballVelocity);
    stones.clear();
    stones.reserve(blocks.size());
    for (const auto& data : blocks) {
        stones.emplace_back(sf::Vector2f{data.x, data.y}, blockSize, data.hp);
    }
}

void Menu::refreshColors() {
    for (size_t i = 0; i < m_items.size(); ++i) {
        const bool selected = (static_cast<int>(i) == m_selectedItem);
        m_items[i].setFillColor(selected ? PINK_SELECTED : PINK_NORMAL);
        m_items[i].setStyle(selected ? sf::Text::Bold : sf::Text::Regular);
    }
}

Menu::Menu(const sf::Font& font, float width, float height)
    : m_font(font), m_width(width), m_height(height) {
    m_items.reserve(Config::MENU_ITEMS);
    for (int i = 0; i < Config::MENU_ITEMS; ++i) {
        sf::Text t(m_font);
        t.setString(m_labels[static_cast<size_t>(i)]);
        t.setCharacterSize(34);
        const sf::FloatRect bounds = t.getLocalBounds();
        const float x = (m_width - bounds.size.x) / 2.f;
        const float y = m_height / static_cast<float>(Config::MENU_ITEMS + 1) * static_cast<float>(i + 1);
        t.setPosition({x, y});
        m_items.push_back(t);
    }
    refreshColors();
}

void Menu::przesunG() {
    m_selectedItem = (m_selectedItem - 1 + Config::MENU_ITEMS) % Config::MENU_ITEMS;
    refreshColors();
}

void Menu::przesunD() {
    m_selectedItem = (m_selectedItem + 1) % Config::MENU_ITEMS;
    refreshColors();
}

int Menu::getSelectedItem() const { return m_selectedItem; }

void Menu::draw(sf::RenderTarget& target) const {
    for (const auto& item : m_items) {
        target.draw(item);
    }
}

bool Game::loadFont(sf::Font& font) {
    const std::array<const char*, 3> candidates = {
        "arial.ttf",
        "arial",
        "C:/Windows/Fonts/arial.ttf"
    };
    for (const char* path : candidates) {
        if (font.openFromFile(path)) {
            return true;
        }
    }
    return false;
}

void Game::initTexts() {
    const float w = static_cast<float>(Config::WINDOW_WIDTH);

    m_scoreText.emplace(m_font, "PKT: 0", 24);
    m_scoreText->setFillColor(sf::Color::White);
    m_scoreText->setPosition({w - 170.f, 12.f});

    m_pauseText.emplace(m_font, "PAUZA", 54);
    m_pauseText->setFillColor(sf::Color::Yellow);
    m_pauseText->setStyle(sf::Text::Bold);
    const sf::FloatRect pauseBounds = m_pauseText->getLocalBounds();
    m_pauseText->setPosition({(w - pauseBounds.size.x) / 2.f, 260.f});

    m_bannerText.emplace(m_font, "", 24);
    m_bannerText->setFillColor(sf::Color::Green);
    m_bannerText->setPosition({20.f, 12.f});

    m_scoresTitle.emplace(m_font, "Ostatni wynik", 42);
    m_scoresTitle->setFillColor(sf::Color(255, 105, 180));
    const sf::FloatRect titleBounds = m_scoresTitle->getLocalBounds();
    m_scoresTitle->setPosition({(w - titleBounds.size.x) / 2.f, 150.f});

    m_scoresValue.emplace(m_font, "PKT: 0", 36);
    m_scoresValue->setFillColor(sf::Color::White);
    const sf::FloatRect valBounds = m_scoresValue->getLocalBounds();
    m_scoresValue->setPosition({(w - valBounds.size.x) / 2.f, 250.f});

    m_scoresHint.emplace(m_font, "ESC - powrot do menu", 24);
    m_scoresHint->setFillColor(sf::Color(180, 180, 200));
    const sf::FloatRect hintBounds = m_scoresHint->getLocalBounds();
    m_scoresHint->setPosition({(w - hintBounds.size.x) / 2.f, 380.f});
}

void Game::setBanner(const std::string& text, float seconds) {
    if (m_bannerText) {
        m_bannerText->setString(text);
    }
    m_bannerTimer = seconds;
}

void Game::resetLevel() {
    const float w = static_cast<float>(Config::WINDOW_WIDTH);
    const float h = static_cast<float>(Config::WINDOW_HEIGHT);
    m_paletka = paletka(w / 2.f, h - 40.f, 110.f, 20.f, 8.f);
    m_pilka = pilka(w / 2.f, h - 160.f, 4.f, -3.f, 8.f);
    m_bloki.clear();
    m_bloki.reserve(Config::GRID_ROWS * Config::GRID_COLS);
    m_paused = false;
    m_score = 0;

    for (int y = 0; y < Config::GRID_ROWS; ++y) {
        for (int x = 0; x < Config::GRID_COLS; ++x) {
            const float posX = x * (Config::BLOCK_WIDTH + Config::BLOCK_GAP);
            const float posY = y * (Config::BLOCK_HEIGHT + Config::BLOCK_GAP) + Config::BLOCK_TOP_OFFSET;
            const int hp = (y < 1) ? 3 : (y < 3) ? 2 : 1;
            m_bloki.emplace_back(
                sf::Vector2f{posX, posY},
                sf::Vector2f{Config::BLOCK_WIDTH, Config::BLOCK_HEIGHT},
                hp
            );
        }
    }
}

void Game::processEvents() {
    while (const auto event = m_window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            m_window.close();
        }

        const auto* keyPressed = event->getIf<sf::Event::KeyPressed>();
        if (!keyPressed) continue;

        if (m_state == GameStateMode::Menu && m_menu) {
            if (keyPressed->scancode == sf::Keyboard::Scancode::Up) {
                m_menu->przesunG();
            } else if (keyPressed->scancode == sf::Keyboard::Scancode::Down) {
                m_menu->przesunD();
            } else if (keyPressed->scancode == sf::Keyboard::Scancode::Enter) {
                switch (m_menu->getSelectedItem()) {
                    case 0:
                        resetLevel();
                        m_state = GameStateMode::Playing;
                        break;
                    case 1: {
                        GameState loaded;
                        if (loaded.loadFromFile(Config::SAVE_FILE)) {
                            loaded.apply(
                                m_paletka,
                                m_pilka,
                                m_bloki,
                                {Config::BLOCK_WIDTH, Config::BLOCK_HEIGHT}
                            );
                            m_paused = false;
                            m_state = GameStateMode::Playing;
                            setBanner("Wczytano gre");
                        } else {
                            setBanner("Brak zapisu");
                        }
                        break;
                    }
                    case 2:
                        if (m_scoresValue) {
                            m_scoresValue->setString("PKT: " + std::to_string(m_score));
                            const sf::FloatRect bounds = m_scoresValue->getLocalBounds();
                            m_scoresValue->setPosition({
                                (static_cast<float>(Config::WINDOW_WIDTH) - bounds.size.x) / 2.f,
                                250.f
                            });
                        }
                        m_state = GameStateMode::Scores;
                        break;
                    case 3:
                        m_state = GameStateMode::Exiting;
                        break;
                    default:
                        break;
                }
            }
        } else if (m_state == GameStateMode::Playing) {
            if (keyPressed->scancode == sf::Keyboard::Scancode::Escape) {
                m_state = GameStateMode::Menu;
            } else if (keyPressed->scancode == sf::Keyboard::Scancode::P) {
                m_paused = !m_paused;
            } else if (keyPressed->scancode == sf::Keyboard::Scancode::F5) {
                GameState snap(m_paletka, m_pilka, m_bloki);
                if (snap.saveToFile(Config::SAVE_FILE)) {
                    setBanner("Zapisano gre");
                }
            }
        } else if (m_state == GameStateMode::Scores) {
            if (keyPressed->scancode == sf::Keyboard::Scancode::Escape ||
                keyPressed->scancode == sf::Keyboard::Scancode::Enter) {
                m_state = GameStateMode::Menu;
            }
        }
    }
}

void Game::update(sf::Time dt) {
    if (m_bannerTimer > 0.f) {
        m_bannerTimer = std::max(0.f, m_bannerTimer - dt.asSeconds());
        if (m_bannerTimer == 0.f && m_bannerText) {
            m_bannerText->setString("");
        }
    }

    if (m_state != GameStateMode::Playing || m_paused) {
        return;
    }

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {
        m_paletka.moveLeft();
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {
        m_paletka.moveRight();
    }

    const float w = static_cast<float>(Config::WINDOW_WIDTH);
    const float h = static_cast<float>(Config::WINDOW_HEIGHT);
    m_paletka.clampToBounds(w);
    m_pilka.move();
    m_pilka.collideWalls(w, h);
    m_pilka.collidePaddle(m_paletka);

    for (size_t i = 0; i < m_bloki.size();) {
        if (m_pilka.collideStone(m_bloki[i])) {
            m_bloki[i].trafienie();
            m_score += 10;
            if (m_bloki[i].isDestroyed()) {
                m_bloki.erase(m_bloki.begin() + static_cast<std::ptrdiff_t>(i));
                m_score += 40;
            }
            break;
        }
        ++i;
    }

    if (m_scoreText) {
        m_scoreText->setString("PKT: " + std::to_string(m_score));
    }

    if (m_bloki.empty()) {
        resetLevel();
        setBanner("Wygrana!");
        m_state = GameStateMode::Menu;
        return;
    }

    if (m_pilka.getY() - m_pilka.getRadius() > h) {
        setBanner("Koniec gry");
        m_state = GameStateMode::Menu;
    }
}

void Game::render() {
    m_window.clear(sf::Color(20, 20, 30));

    if (m_state == GameStateMode::Menu) {
        if (m_menu) m_menu->draw(m_window);
    } else if (m_state == GameStateMode::Playing) {
        m_paletka.draw(m_window);
        m_pilka.draw(m_window);
        for (const auto& block : m_bloki) {
            block.drawStone(m_window);
        }
        if (m_scoreText) {
            m_window.draw(*m_scoreText);
        }
        if (m_paused && m_pauseText) {
            m_window.draw(*m_pauseText);
        }
    } else if (m_state == GameStateMode::Scores) {
        if (m_scoresTitle) m_window.draw(*m_scoresTitle);
        if (m_scoresValue) m_window.draw(*m_scoresValue);
        if (m_scoresHint) m_window.draw(*m_scoresHint);
    }

    if (m_bannerText && m_bannerTimer > 0.f) {
        m_window.draw(*m_bannerText);
    }

    m_window.display();
}

Game::Game()
    : m_font(),
      m_window(
          sf::VideoMode({Config::WINDOW_WIDTH, Config::WINDOW_HEIGHT}),
          "Arkanoid"
      ),
      m_paletka(400.f, 560.f, 110.f, 20.f, 8.f),
      m_pilka(400.f, 440.f, 4.f, -3.f, 8.f) {
    if (!loadFont(m_font)) {
        std::cerr << "Nie udalo sie zaladowac czcionki arial.ttf\n";
    }
    m_menu.emplace(
        m_font,
        static_cast<float>(Config::WINDOW_WIDTH),
        static_cast<float>(Config::WINDOW_HEIGHT)
    );
    initTexts();
    m_window.setFramerateLimit(60);
    resetLevel();
}

void Game::run() {
    while (m_window.isOpen()) {
        if (m_state == GameStateMode::Exiting) {
            m_window.close();
            break;
        }
        const sf::Time dt = m_deltaClock.restart();
        processEvents();
        update(dt);
        render();
    }
}

int main() {
    Game game;
    game.run();
    return 0;
}