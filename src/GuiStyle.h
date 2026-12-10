// =============================================================================
//  GuiStyle.h  -  "Neon Terminal" drawing helpers shared by every Gui* panel
//
//  Uses the base colours from Theme.h (Bg, Cyan, Magenta, Dim, FONT_PATH) and
//  adds the extra palette + small drawing helpers the panels need.
//  Header-only, so your existing single-file build command keeps working.
//  Owner: Member 1 (GUI)
// =============================================================================
#ifndef GUI_STYLE_H
#define GUI_STYLE_H

#include <SFML/Graphics.hpp>

#include <cstdint>
#include <cstdio>
#include <string>

#include "Theme.h"

namespace Neon {

// ------------------------------ extra palette --------------------------------
inline const sf::Color PanelBg (12, 16, 30);
inline const sf::Color PanelHdr(18, 24, 44);
inline const sf::Color Border  (38, 52, 88);
inline const sf::Color Grid    (26, 36, 62);
inline const sf::Color TextMain(214, 224, 245);
inline const sf::Color Green   (0, 230, 150);
inline const sf::Color Red     (255, 70, 110);
inline const sf::Color Gold    (255, 200, 60);

inline sf::Color withAlpha(sf::Color c, std::uint8_t a) { c.a = a; return c; }

// Linear blend between two colours, t in [0,1].
inline sf::Color mix(sf::Color a, sf::Color b, float t) {
    auto L = [t](std::uint8_t x, std::uint8_t y) {
        return static_cast<std::uint8_t>(x + (y - x) * t);
    };
    return sf::Color(L(a.r, b.r), L(a.g, b.g), L(a.b, b.b), L(a.a, b.a));
}

// ------------------------------- layout box ----------------------------------
struct Box {
    float x = 0, y = 0, w = 0, h = 0;
    float right()  const { return x + w; }
    float bottom() const { return y + h; }
    bool contains(sf::Vector2f p) const {
        return p.x >= x && p.x < x + w && p.y >= y && p.y < y + h;
    }
};

// ------------------------------ small helpers --------------------------------
inline std::string fmt(const char* f, double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, f, v);
    return buf;
}

// Draws text; with alignRight the position is the RIGHT edge of the text.
inline void text(sf::RenderTarget& t, const sf::Font& f, const std::string& s,
                 unsigned size, sf::Vector2f pos, sf::Color c, bool alignRight = false) {
    sf::Text tx(f, s, size);
    tx.setFillColor(c);
    if (alignRight) {
        sf::FloatRect b = tx.getLocalBounds();
        pos.x -= b.position.x + b.size.x;
    }
    tx.setPosition(pos);
    t.draw(tx);
}

inline void rect(sf::RenderTarget& t, sf::Vector2f pos, sf::Vector2f size, sf::Color fill,
                 sf::Color outline = sf::Color::Transparent, float outlineThickness = 0.f) {
    sf::RectangleShape r(size);
    r.setPosition(pos);
    r.setFillColor(fill);
    if (outlineThickness > 0.f) {
        r.setOutlineColor(outline);
        r.setOutlineThickness(-outlineThickness);   // draw inside the box
    }
    t.draw(r);
}

inline void line(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, sf::Color c) {
    sf::Vertex v[2] = {sf::Vertex{a, c}, sf::Vertex{b, c}};
    t.draw(v, 2, sf::PrimitiveType::Lines);
}

// Horizontal gradient strip (used for the neon accent line under the top bar).
inline void gradientH(sf::RenderTarget& t, Box b, sf::Color left, sf::Color right) {
    sf::Vertex v[4] = {
        sf::Vertex{{b.x,       b.y},       left},
        sf::Vertex{{b.x + b.w, b.y},       right},
        sf::Vertex{{b.x,       b.y + b.h}, left},
        sf::Vertex{{b.x + b.w, b.y + b.h}, right},
    };
    t.draw(v, 4, sf::PrimitiveType::TriangleStrip);
}

// A framed panel with a title bar and a magenta "data structure" tag on the
// right.  Returns the usable content area below the title bar.
inline Box panel(sf::RenderTarget& t, const sf::Font& f, Box b,
                 const std::string& title, const std::string& tag) {
    rect(t, {b.x, b.y}, {b.w, b.h}, PanelBg, Border, 1.f);
    rect(t, {b.x + 1, b.y + 1}, {b.w - 2, 26}, PanelHdr);
    rect(t, {b.x + 1, b.y + 1}, {3, 26}, Theme::Cyan);
    text(t, f, title, 13, {b.x + 12, b.y + 6}, Theme::Cyan);
    if (!tag.empty())
        text(t, f, "[" + tag + "]", 11, {b.x + b.w - 10, b.y + 8}, Theme::Magenta, true);
    return Box{b.x, b.y + 28, b.w, b.h - 28};
}

}  // namespace Neon

#endif  // GUI_STYLE_H