#include <SFML/Graphics.hpp>
#include <cmath>
#include <cstdint>
#include "Theme.h"

int main() {
    sf::RenderWindow window(sf::VideoMode({1280, 720}),
        "Intelligent Financial Trading & Decision Support System");
    window.setFramerateLimit(60);

    sf::Font font;
    if (!font.openFromFile(Theme::FONT_PATH)) return 1;   // font not found

    sf::Text title(font, "INTELLIGENT TRADING TERMINAL", 32);
    title.setFillColor(Theme::Cyan);
    title.setPosition({40.f, 40.f});

    sf::Text sub(font, "Doubly Linked List | AVL | Heap | Segment Tree | Trie", 16);
    sub.setFillColor(Theme::Dim);
    sub.setPosition({42.f, 90.f});

    sf::RectangleShape bar({400.f, 4.f});
    bar.setPosition({40.f, 125.f});

    sf::Clock clock;
    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();
        }

        float t = clock.getElapsedTime().asSeconds();
        float pulse = (std::sin(t * 3.f) + 1.f) / 2.f;   // goes between 0 and 1
        bar.setFillColor(sf::Color(
            (std::uint8_t)(Theme::Cyan.r + (Theme::Magenta.r - Theme::Cyan.r) * pulse),
            (std::uint8_t)(Theme::Cyan.g + (Theme::Magenta.g - Theme::Cyan.g) * pulse),
            (std::uint8_t)(Theme::Cyan.b + (Theme::Magenta.b - Theme::Cyan.b) * pulse)));

        window.clear(Theme::Bg);
        window.draw(title);
        window.draw(sub);
        window.draw(bar);
        window.display();
    }
    return 0;
}