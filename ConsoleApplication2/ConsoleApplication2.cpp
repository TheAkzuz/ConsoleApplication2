#include <SFML/Graphics.hpp>
#include <vector>
#include <string>

// ===== Настройки =====
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;

const float BORDER_THICKNESS = 5.f;
const sf::Color BORDER_COLOR = sf::Color::Red;
const sf::Color BACKGROUND_COLOR = sf::Color(135, 206, 250);

const sf::Vector2f PLATFORM_SIZE = { 120.f, 20.f };
const sf::Color PLATFORM_COLOR = sf::Color(255, 105, 180);
const float PLATFORM_SPEED = 200.f;

const sf::Vector2f BLOCK_SIZE = { 40.f, 40.f };
const sf::Color BLOCK_FILL_COLOR = sf::Color::Blue;
const sf::Color BLOCK_OUTLINE_COLOR = sf::Color::Black;
const float BLOCK_OUTLINE_THICKNESS = 2.f;
const float BLOCK_FALL_SPEED = 300.f;

const int MAX_BLOCKS_COUNT = 5; // лимит кубиков для очистки

// ===== Структура кубика =====
struct Block {
    sf::RectangleShape shape;
    bool isFalling;

    Block(sf::Vector2f pos) : isFalling(true) {
        shape.setSize(BLOCK_SIZE);
        shape.setFillColor(BLOCK_FILL_COLOR);
        shape.setOutlineColor(BLOCK_OUTLINE_COLOR);
        shape.setOutlineThickness(BLOCK_OUTLINE_THICKNESS);
        shape.setPosition(pos);
    }
};

int main() {
    sf::RenderWindow window(sf::VideoMode({ WINDOW_WIDTH, WINDOW_HEIGHT }), "Falling Blocks SFML 3.0");

    // Рамка
    sf::RectangleShape topBorder({ (float)WINDOW_WIDTH, BORDER_THICKNESS });
    topBorder.setFillColor(BORDER_COLOR);
    sf::RectangleShape bottomBorder({ (float)WINDOW_WIDTH, BORDER_THICKNESS });
    bottomBorder.setFillColor(BORDER_COLOR);
    bottomBorder.setPosition(sf::Vector2f(0.f, WINDOW_HEIGHT - BORDER_THICKNESS));
    sf::RectangleShape leftBorder({ BORDER_THICKNESS, (float)WINDOW_HEIGHT });
    leftBorder.setFillColor(BORDER_COLOR);
    sf::RectangleShape rightBorder({ BORDER_THICKNESS, (float)WINDOW_HEIGHT });
    rightBorder.setFillColor(BORDER_COLOR);
    rightBorder.setPosition(sf::Vector2f(WINDOW_WIDTH - BORDER_THICKNESS, 0.f));

    // Платформа
    sf::RectangleShape platform(PLATFORM_SIZE);
    platform.setFillColor(PLATFORM_COLOR);
    platform.setPosition(sf::Vector2f(WINDOW_WIDTH / 2.f - PLATFORM_SIZE.x / 2.f, WINDOW_HEIGHT / 2.f));
    float platformDir = 1.f;

    std::vector<Block> blocks;
    bool firstBlockDropped = false;
    bool canSpawnBlock = true;
    int score = 0;

    // ===== Шрифт и текст (SFML 3.0) =====
    sf::Font font("arial.ttf"); // загружаете arial.ttf в ту же папку
    sf::Text scoreText(font);   // конструктор теперь требует font
    scoreText.setCharacterSize(24);
    scoreText.setFillColor(sf::Color::Black);
    scoreText.setPosition(sf::Vector2f(WINDOW_WIDTH - 150.f, 10.f));
    scoreText.setString("Score: 0");

    sf::Clock clock;

    while (window.isOpen()) {
        float deltaTime = clock.restart().asSeconds();

        // ===== События =====
        while (true) {
            auto optEvent = window.pollEvent();
            if (!optEvent) break;
            const sf::Event& event = *optEvent;
            if (event.is<sf::Event::Closed>()) window.close();

            if (event.is<sf::Event::KeyPressed>()) {
                auto kp = event.getIf<sf::Event::KeyPressed>();
                if (kp->code == sf::Keyboard::Key::Space && canSpawnBlock) {
                    sf::Vector2f pos = {
                        platform.getPosition().x + PLATFORM_SIZE.x / 2.f - BLOCK_SIZE.x / 2.f,
                        platform.getPosition().y - BLOCK_SIZE.y - 5.f
                    };
                    blocks.emplace_back(pos);
                    canSpawnBlock = false;
                    score += 1; // очко за кубик
                    if (!firstBlockDropped) {
                        blocks[0].isFalling = true;
                        firstBlockDropped = true;
                    }
                }
            }
            if (event.is<sf::Event::KeyReleased>()) {
                auto kr = event.getIf<sf::Event::KeyReleased>();
                if (kr->code == sf::Keyboard::Key::Space) canSpawnBlock = true;
            }
        }

        // ===== Движение платформы =====
        platform.move(sf::Vector2f(platformDir * PLATFORM_SPEED * deltaTime, 0.f));
        if (platform.getPosition().x <= BORDER_THICKNESS) platformDir = 1.f;
        if (platform.getPosition().x + PLATFORM_SIZE.x >= WINDOW_WIDTH - BORDER_THICKNESS) platformDir = -1.f;

        // ===== Падение кубиков =====
        for (auto& block : blocks) {
            if (!block.isFalling) continue;
            block.shape.move(sf::Vector2f(0.f, BLOCK_FALL_SPEED * deltaTime));

            for (auto& other : blocks) {
                if (&block == &other) continue;
                if (!other.isFalling) {
                    auto inter = block.shape.getGlobalBounds().findIntersection(other.shape.getGlobalBounds());
                    if (inter) {
                        block.isFalling = false;
                        block.shape.setPosition(sf::Vector2f(block.shape.getPosition().x, other.shape.getPosition().y - BLOCK_SIZE.y));
                        break;
                    }
                }
            }

            if (block.shape.getPosition().y + BLOCK_SIZE.y >= WINDOW_HEIGHT - BORDER_THICKNESS) {
                block.isFalling = false;
                block.shape.setPosition(sf::Vector2f(block.shape.getPosition().x, WINDOW_HEIGHT - BORDER_THICKNESS - BLOCK_SIZE.y));
            }
        }

        // ===== Проверка поражения =====
        bool fail = false;
        for (auto& block : blocks) {
            if (block.isFalling) continue;
            bool supported = false;
            for (auto& other : blocks) {
                if (&block == &other) continue;
                if (!other.isFalling) {
                    auto inter = block.shape.getGlobalBounds().findIntersection(other.shape.getGlobalBounds());
                    if (inter) supported = true;
                }
            }
            if (!supported && &block != &blocks[0]) fail = true;
        }
        if (fail) {
            blocks.clear();
            firstBlockDropped = false;
            canSpawnBlock = true;
            score = 0;
        }

        // ===== Удаление кубиков при лимите =====
        if (blocks.size() >= MAX_BLOCKS_COUNT) {
            size_t removeCount = blocks.size() - 1;
            score += (int)removeCount;
            std::vector<Block> newBlocks;
            newBlocks.push_back(blocks[0]);
            blocks = std::move(newBlocks);
        }

        // ===== Обновление текста счёта =====
        scoreText.setString("Score: " + std::to_string(score));

        // ===== Рендер =====
        window.clear(BACKGROUND_COLOR);
        window.draw(topBorder);
        window.draw(bottomBorder);
        window.draw(leftBorder);
        window.draw(rightBorder);
        window.draw(platform);
        for (auto& block : blocks) window.draw(block.shape);
        window.draw(scoreText);
        window.display();
    }

    return 0;
}
