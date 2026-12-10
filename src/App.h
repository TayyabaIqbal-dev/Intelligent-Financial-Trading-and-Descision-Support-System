// =============================================================================
//  App.h  -  Application shell: window, layout, event loop, all panels
//
//  Layout (1280x720, resizable)
//  +---------------------------------------------------------------+
//  |  TOP BAR  title / symbol / live price / clock                  |
//  +-----------+-------------------------------------+-------------+
//  | WATCHLIST |            CANDLESTICK CHART         | ORDER BOOK  |
//  |  (Trie)   |            (Segment Tree)            | (AVL + DLL) |
//  |           |                                     +-------------+
//  |           |                                     | TOP MOVERS  |
//  |           |                                     | (Max-Heap)  |
//  +-----------+-------------------------------------+-------------+
//  |  STATUS BAR                                                    |
//  +---------------------------------------------------------------+
//
//  Phase 2 status: shell + chart run on STUB data. Watchlist and order book
//  are visual placeholders that get wired to the real backend in Phase 3/4.
//  Top Movers already uses the real TopK / MinHeap from modules/Heap.h.
//
//  Keys: mouse wheel = zoom | LEFT/RIGHT = pan | HOME = live view |
//        F12 = save screenshot.png | ESC = quit
//  Owner: Member 1 (GUI)
// =============================================================================
#ifndef APP_H
#define APP_H

#include "GuiChart.h"
#include "GuiStyle.h"
#include "../modules/Heap.h"

#include <cmath>
#include <ctime>
#include <optional>
#include <string>
#include <vector>

class App {
public:
    App()
        : window_(sf::VideoMode({1280, 720}),
                  "Intelligent Financial Trading & Decision Support System",
                  sf::Style::Default, sf::State::Windowed, makeSettings()),
          movers_(5) {
        window_.setFramerateLimit(60);
        window_.setMinimumSize(sf::Vector2u{1000, 600});
    }

    // Take a screenshot `seconds` after start, then quit (handy for the README).
    void autoScreenshot(float seconds, const std::string& path) {
        shotAt_ = seconds;
        shotPath_ = path;
    }

    int run() {
        if (!font_.openFromFile(Theme::FONT_PATH)) return 1;   // font not found

        sf::Clock frameClock;
        while (window_.isOpen()) {
            float dt = frameClock.restart().asSeconds();
            time_ += dt;
            fps_ = fps_ * 0.9f + (dt > 0.f ? 1.f / dt : 0.f) * 0.1f;

            handleEvents();
            market_.update(dt);
            refreshMovers(dt);

            window_.clear(Theme::Bg);
            draw();
            window_.display();

            if (shotAt_ > 0.f && time_ >= shotAt_) {
                saveScreenshot(shotPath_);
                window_.close();
            }
        }
        return 0;
    }

private:
    // ------------------------------ stub data -----------------------------------
    struct WatchItem { const char* sym; double base; double pct; };
    struct GuiMover {
        std::string sym;
        double pct = 0;
        bool operator<(const GuiMover& o) const { return pct < o.pct; }
    };

    sf::RenderWindow window_;
    sf::Font         font_;
    StubMarket       market_;
    GuiChart         chart_;
    TopK<GuiMover>   movers_;          // real Heap.h structure
    GuiMover         topOut_[5];
    std::size_t      topCount_ = 0;
    float            moversAcc_ = 1.f;
    float            time_ = 0.f, fps_ = 60.f;
    float            shotAt_ = 0.f;
    std::string      shotPath_;
    int              selected_ = 0;

    std::vector<WatchItem> watch_ = {
        {"NEXA", 100.0,  0.0}, {"QNTM", 245.30,  1.8}, {"VOLT",  62.15, -2.4},
        {"AURA", 18.72,  3.9}, {"ZENO", 410.00,  0.6}, {"HELX",  96.40, -1.1},
        {"ORBT", 33.05,  5.2}, {"LYRA", 128.90, -3.3}, {"KRYO",  74.60,  2.1},
        {"NOVA", 512.25,  0.9}, {"APEX",  41.80, -0.7}, {"TERA", 205.50,  4.4},
    };

    static sf::ContextSettings makeSettings() {
        sf::ContextSettings s;
        s.antiAliasingLevel = 4;
        return s;
    }

    // -------------------------------- layout ------------------------------------
    static constexpr float kTop = 58.f, kBottom = 26.f, kGap = 10.f;
    static constexpr float kLeftW = 250.f, kRightW = 280.f, kMoversH = 190.f;

    Neon::Box leftBox() const {
        sf::Vector2f s(window_.getSize());
        return {kGap, kTop + kGap, kLeftW, s.y - kTop - kBottom - 2 * kGap};
    }
    Neon::Box centerBox() const {
        sf::Vector2f s(window_.getSize());
        return {kGap * 2 + kLeftW, kTop + kGap, s.x - kLeftW - kRightW - 4 * kGap,
                s.y - kTop - kBottom - 2 * kGap};
    }
    Neon::Box bookBox() const {
        sf::Vector2f s(window_.getSize());
        float h = s.y - kTop - kBottom - 2 * kGap;
        return {s.x - kRightW - kGap, kTop + kGap, kRightW, h - kMoversH - kGap};
    }
    Neon::Box moversBox() const {
        sf::Vector2f s(window_.getSize());
        float h = s.y - kTop - kBottom - 2 * kGap;
        return {s.x - kRightW - kGap, kTop + kGap + h - kMoversH, kRightW, kMoversH};
    }

    // -------------------------------- events ------------------------------------
    void handleEvents() {
        while (const std::optional<sf::Event> ev = window_.pollEvent()) {
            if (ev->is<sf::Event::Closed>()) {
                window_.close();
            } else if (const auto* r = ev->getIf<sf::Event::Resized>()) {
                window_.setView(sf::View(sf::FloatRect({0.f, 0.f}, sf::Vector2f(r->size))));
            } else if (const auto* k = ev->getIf<sf::Event::KeyPressed>()) {
                switch (k->code) {
                    case sf::Keyboard::Key::Escape: window_.close(); break;
                    case sf::Keyboard::Key::Left:   chart_.pan(+3);  break;
                    case sf::Keyboard::Key::Right:  chart_.pan(-3);  break;
                    case sf::Keyboard::Key::Home:   chart_.resetView(); break;
                    case sf::Keyboard::Key::F12:    saveScreenshot("screenshot.png"); break;
                    default: break;
                }
            } else if (const auto* w = ev->getIf<sf::Event::MouseWheelScrolled>()) {
                if (centerBox().contains(sf::Vector2f(w->position)))
                    chart_.zoom(w->delta > 0 ? 1 : -1);
            } else if (const auto* m = ev->getIf<sf::Event::MouseButtonPressed>()) {
                Neon::Box l = leftBox();
                sf::Vector2f p(m->position);
                float rowsTop = l.y + 28 + 44;
                if (l.contains(p) && p.y >= rowsTop) {
                    int idx = static_cast<int>((p.y - rowsTop) / 30.f);
                    if (idx >= 0 && idx < static_cast<int>(watch_.size())) selected_ = idx;
                }
            }
        }
    }

    void saveScreenshot(const std::string& path) {
        sf::Texture tex(window_.getSize());
        tex.update(window_);
        (void)tex.copyToImage().saveToFile(path);
    }

    // ------------------------ live values used by panels -------------------------
    double watchPrice(int i) const {
        if (i == 0) return market_.price();
        return watch_[i].base * (1.0 + 0.004 * std::sin(time_ * 0.8 + i * 1.7));
    }
    double watchPct(int i) const {
        if (i == 0) return market_.changePct();
        return watch_[i].pct + 0.9 * std::sin(time_ * 0.8 + i * 1.7);
    }

    // Top gainers from the watchlist, computed with the real Max-style TopK heap.
    void refreshMovers(float dt) {
        moversAcc_ += dt;
        if (moversAcc_ < 0.4f) return;
        moversAcc_ = 0.f;
        movers_.clear();
        for (int i = 0; i < static_cast<int>(watch_.size()); ++i)
            movers_.offer(GuiMover{watch_[i].sym, watchPct(i)});
        topCount_ = movers_.size();
        movers_.toSortedDescending(topOut_);
    }

    // --------------------------------- drawing ----------------------------------
    void draw() {
        sf::Vector2f mouse(sf::Mouse::getPosition(window_));
        drawTopBar();
        drawWatchlist(mouse);
        drawChartPanel(mouse);
        drawOrderBook();
        drawMovers();
        drawStatusBar();
    }

    void drawTopBar() {
        sf::Vector2f s(window_.getSize());
        Neon::rect(window_, {0, 0}, {s.x, kTop}, Neon::PanelHdr);
        Neon::gradientH(window_, {0, kTop - 3, s.x, 3}, Theme::Cyan, Theme::Magenta);

        Neon::text(window_, font_, "INTELLIGENT TRADING TERMINAL", 22, {16, 8}, Theme::Cyan);
        Neon::text(window_, font_, "Doubly Linked List | AVL | Heap | Segment Tree | Trie", 12,
                   {18, 36}, Theme::Dim);

        // right side: symbol, price, change, clock
        double price = market_.price(), pct = market_.changePct();
        sf::Color pc = pct >= 0 ? Neon::Green : Neon::Red;
        float rx = s.x - 16;
        std::time_t now = std::time(nullptr);
        char clk[16];
        std::strftime(clk, sizeof clk, "%H:%M:%S", std::localtime(&now));
        Neon::text(window_, font_, clk, 14, {rx, 10}, Neon::TextMain, true);

        float pulse = (std::sin(time_ * 4.f) + 1.f) * 0.5f;
        sf::CircleShape dot(4.f);
        dot.setPosition({rx - 140.f, 14.f});
        dot.setFillColor(Neon::withAlpha(Neon::Green, static_cast<std::uint8_t>(80 + 175 * pulse)));
        window_.draw(dot);
        Neon::text(window_, font_, "LIVE", 12, {rx - 128.f, 11}, Neon::Green);

        Neon::text(window_, font_, Neon::fmt("%.2f", price), 22, {rx - 170.f, 8}, pc, true);
        Neon::text(window_, font_, std::string(pct >= 0 ? "+" : "") + Neon::fmt("%.2f", pct) + "%",
                   13, {rx - 170.f, 34}, pc, true);
        Neon::text(window_, font_, watch_[selected_].sym, 22, {rx - 300.f, 8}, Neon::TextMain, true);
        Neon::text(window_, font_, "SIMULATED MARKET", 11, {rx - 300.f, 36}, Theme::Dim, true);
    }

    void drawWatchlist(sf::Vector2f mouse) {
        Neon::Box in = Neon::panel(window_, font_, leftBox(), "WATCHLIST", "Trie");

        // search box (Trie auto-complete arrives in Phase 3)
        Neon::rect(window_, {in.x + 10, in.y + 8}, {in.w - 20, 28}, Theme::Bg, Neon::Border, 1.f);
        Neon::text(window_, font_, "> search symbol...", 12, {in.x + 18, in.y + 15}, Theme::Dim);

        float y = in.y + 44;
        for (int i = 0; i < static_cast<int>(watch_.size()); ++i, y += 30.f) {
            if (y + 30 > in.bottom() - 4) break;
            Neon::Box row{in.x + 6, y, in.w - 12, 28};
            bool hover = row.contains(mouse);
            if (i == selected_) {
                Neon::rect(window_, {row.x, row.y}, {row.w, row.h}, Neon::withAlpha(Theme::Cyan, 28));
                Neon::rect(window_, {row.x, row.y}, {3, row.h}, Theme::Cyan);
            } else if (hover) {
                Neon::rect(window_, {row.x, row.y}, {row.w, row.h}, Neon::withAlpha(Neon::TextMain, 14));
            }
            double pct = watchPct(i);
            sf::Color c = pct >= 0 ? Neon::Green : Neon::Red;
            Neon::text(window_, font_, watch_[i].sym, 13, {row.x + 12, row.y + 6}, Neon::TextMain);
            Neon::text(window_, font_, Neon::fmt("%.2f", watchPrice(i)), 13, {row.x + 140, row.y + 6},
                       Neon::TextMain, true);
            Neon::text(window_, font_, std::string(pct >= 0 ? "+" : "") + Neon::fmt("%.1f", pct) + "%",
                       12, {row.x + row.w - 8, row.y + 7}, c, true);
        }
    }

    void drawChartPanel(sf::Vector2f mouse) {
        Neon::Box in = Neon::panel(window_, font_, centerBox(),
                             std::string(watch_[selected_].sym) + "   CANDLESTICK  |  wheel: zoom   arrows: pan   Home: live",
                             "Segment Tree");
        chart_.draw(window_, font_, in, market_.candles(), mouse, time_);
    }

    // Visual placeholder: gets replaced by the real AVL/DLL book in Phase 4.
    void drawOrderBook() {
        Neon::Box in = Neon::panel(window_, font_, bookBox(), "ORDER BOOK", "AVL + DLL");
        const float rowH = 20.f;
        Neon::text(window_, font_, "PRICE", 10, {in.x + 12, in.y + 6}, Theme::Dim);
        Neon::text(window_, font_, "SIZE", 10, {in.x + in.w * 0.62f, in.y + 6}, Theme::Dim, true);
        Neon::text(window_, font_, "TOTAL", 10, {in.x + in.w - 10, in.y + 6}, Theme::Dim, true);

        int rows = static_cast<int>((in.h - 24 - 28) / (2 * rowH));
        rows = std::max(2, std::min(rows, 9));
        const double tick = 0.05;
        double bestBid = std::floor(market_.price() / tick) * tick;
        double bestAsk = bestBid + 2 * tick;

        auto sizeAt = [&](int k, int side) {
            return 40.0 + 160.0 * (0.5 + 0.5 * std::sin(k * 1.31 + side * 2.0 + time_ * 0.9));
        };
        double cumAsk[12], cumBid[12], run = 0;
        for (int k = 0; k < rows; ++k) { run += sizeAt(k, 0); cumAsk[k] = run; }
        run = 0;
        for (int k = 0; k < rows; ++k) { run += sizeAt(k, 1); cumBid[k] = run; }
        double maxCum = std::max(cumAsk[rows - 1], cumBid[rows - 1]);

        float y = in.y + 22;
        for (int k = rows - 1; k >= 0; --k, y += rowH) {          // asks: highest on top
            float bw = static_cast<float>(cumAsk[k] / maxCum) * (in.w - 12);
            Neon::rect(window_, {in.x + in.w - 6 - bw, y}, {bw, rowH - 2}, Neon::withAlpha(Neon::Red, 38));
            Neon::text(window_, font_, Neon::fmt("%.2f", bestAsk + k * tick), 12, {in.x + 12, y + 3}, Neon::Red);
            Neon::text(window_, font_, Neon::fmt("%.0f", sizeAt(k, 0)), 12, {in.x + in.w * 0.62f, y + 3}, Neon::TextMain, true);
            Neon::text(window_, font_, Neon::fmt("%.0f", cumAsk[k]), 12, {in.x + in.w - 10, y + 3}, Theme::Dim, true);
        }
        // spread row
        Neon::rect(window_, {in.x + 6, y}, {in.w - 12, 24}, Neon::withAlpha(Theme::Cyan, 26));
        Neon::text(window_, font_, Neon::fmt("%.2f", market_.price()), 14, {in.x + 12, y + 4}, Theme::Cyan);
        Neon::text(window_, font_, "SPREAD " + Neon::fmt("%.2f", bestAsk - bestBid), 11,
                   {in.x + in.w - 10, y + 6}, Theme::Dim, true);
        y += 28;
        for (int k = 0; k < rows; ++k, y += rowH) {               // bids: best on top
            float bw = static_cast<float>(cumBid[k] / maxCum) * (in.w - 12);
            Neon::rect(window_, {in.x + in.w - 6 - bw, y}, {bw, rowH - 2}, Neon::withAlpha(Neon::Green, 38));
            Neon::text(window_, font_, Neon::fmt("%.2f", bestBid - k * tick), 12, {in.x + 12, y + 3}, Neon::Green);
            Neon::text(window_, font_, Neon::fmt("%.0f", sizeAt(k, 1)), 12, {in.x + in.w * 0.62f, y + 3}, Neon::TextMain, true);
            Neon::text(window_, font_, Neon::fmt("%.0f", cumBid[k]), 12, {in.x + in.w - 10, y + 3}, Theme::Dim, true);
        }
    }

    // Uses the REAL TopK (MinHeap of size k) from modules/Heap.h.
    void drawMovers() {
        Neon::Box in = Neon::panel(window_, font_, moversBox(), "TOP MOVERS", "Max-Heap / TopK");
        float y = in.y + 6;
        for (std::size_t i = 0; i < topCount_; ++i, y += 24.f) {
            sf::Color c = topOut_[i].pct >= 0 ? Neon::Green : Neon::Red;
            Neon::text(window_, font_, std::to_string(i + 1), 12, {in.x + 12, y + 2}, Theme::Dim);
            Neon::text(window_, font_, topOut_[i].sym, 13, {in.x + 36, y + 2}, Neon::TextMain);
            float bw = static_cast<float>(std::min(1.0, std::abs(topOut_[i].pct) / 8.0)) * 90.f;
            Neon::rect(window_, {in.x + 130, y + 5}, {bw, 8}, Neon::withAlpha(c, 150));
            Neon::text(window_, font_, std::string(topOut_[i].pct >= 0 ? "+" : "") +
                       Neon::fmt("%.2f", topOut_[i].pct) + "%", 12, {in.x + in.w - 10, y + 2}, c, true);
        }
        Neon::text(window_, font_,
                   "heap ops: " + std::to_string(movers_.heap().comparisons()) + " cmp / " +
                   std::to_string(movers_.heap().swaps()) + " swaps",
                   10, {in.x + 12, in.bottom() - 18}, Theme::Dim);
    }

    void drawStatusBar() {
        sf::Vector2f s(window_.getSize());
        Neon::rect(window_, {0, s.y - kBottom}, {s.x, kBottom}, Neon::PanelHdr);
        Neon::line(window_, {0, s.y - kBottom}, {s.x, s.y - kBottom}, Neon::Border);
        Neon::text(window_, font_, "PHASE 2  |  GUI shell + candlestick chart on stub data", 11,
                   {12, s.y - kBottom + 6}, Theme::Dim);
        Neon::text(window_, font_,
                   "FPS " + Neon::fmt("%.0f", fps_) + "   |   candles " +
                   std::to_string(market_.candles().size()) + "   |   view " +
                   std::to_string(chart_.visibleCount()) + "   |   F12 screenshot   ESC quit",
                   11, {s.x - 12, s.y - kBottom + 6}, Theme::Dim, true);
    }
};

#endif  // APP_H