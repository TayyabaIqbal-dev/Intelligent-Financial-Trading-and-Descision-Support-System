// =============================================================================
//  GuiChart.h  -  Candlestick chart panel + temporary stub market feed
//
//  GuiChart   : draws candles, volume, grid, MA10 / MA30, live price line,
//               crosshair with OHLC read-out. Mouse wheel = zoom, arrows = pan.
//  StubMarket : random-walk candles so the chart works BEFORE the real backend
//               exists. In Phase 4 replace it with Member 2's MarketSim and
//               feed GuiChart the real candles (same GuiCandle fields).
//  Owner: Member 1 (GUI)
// =============================================================================
#ifndef GUI_CHART_H
#define GUI_CHART_H

#include "GuiStyle.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

struct GuiCandle {
    double open = 0, high = 0, low = 0, close = 0, volume = 0;
};

// ------------------------------ stub data feed -------------------------------
class StubMarket {
public:
    explicit StubMarket(unsigned seed = 7, double startPrice = 100.0, int history = 160)
        : rng_(seed) {
        double p = startPrice;
        for (int i = 0; i < history; ++i) {
            GuiCandle c;
            c.open = c.high = c.low = c.close = p;
            for (int s = 0; s < 14; ++s) step(c, 0.30);
            candles_.push_back(c);
            p = c.close;
        }
        sessionOpen_ = candles_.front().open;
        openNewCandle();
    }

    // Call every frame with the frame time in seconds.
    void update(float dt) {
        tickAcc_ += dt;
        candleAcc_ += dt;
        while (tickAcc_ >= 0.10f) { tickAcc_ -= 0.10f; step(candles_.back(), 0.14); }
        if (candleAcc_ >= 2.0f)   { candleAcc_ = 0.f;   openNewCandle(); }
    }

    const std::vector<GuiCandle>& candles() const { return candles_; }
    double price() const { return candles_.back().close; }
    double changePct() const { return (price() - sessionOpen_) / sessionOpen_ * 100.0; }

private:
    std::mt19937 rng_;
    std::normal_distribution<double> gauss_{0.0, 1.0};
    std::uniform_real_distribution<double> uni_{20.0, 120.0};
    std::vector<GuiCandle> candles_;
    double sessionOpen_ = 100.0;
    double trend_ = 0.0;
    float tickAcc_ = 0.f, candleAcc_ = 0.f;

    void step(GuiCandle& c, double vol) {
        trend_ += gauss_(rng_) * 0.012 - trend_ * 0.03;
        c.close += gauss_(rng_) * vol + trend_;
        if (c.close < 5.0) c.close = 5.0;
        c.high = std::max(c.high, c.close);
        c.low  = std::min(c.low,  c.close);
        c.volume += uni_(rng_) * 0.25;
    }

    void openNewCandle() {
        GuiCandle c;
        c.open = c.high = c.low = c.close = candles_.back().close;
        candles_.push_back(c);
        if (candles_.size() > 600) candles_.erase(candles_.begin());
    }
};

// --------------------------------- chart -------------------------------------
class GuiChart {
public:
    // Mouse wheel: direction > 0 zooms in (fewer, wider candles).
    void zoom(int direction) {
        visible_ -= direction * 5;
        visible_ = std::max(15, std::min(200, visible_));
    }
    // Arrow keys: positive moves back in time.
    void pan(int candles) { pan_ = std::max(0, pan_ + candles); }
    void resetView()      { pan_ = 0; visible_ = 70; }
    int  visibleCount() const { return visible_; }

    void draw(sf::RenderTarget& t, const sf::Font& f, Neon::Box area,
              const std::vector<GuiCandle>& c, sf::Vector2f mouse, float time) {
        const int n = static_cast<int>(c.size());
        if (n < 2) return;

        const float axisW = 66.f, timeH = 20.f;
        Neon::Box plot{area.x + 10, area.y + 8, area.w - axisW - 20, area.h - timeH - 16};
        const float volH   = plot.h * 0.16f;
        const float priceH = plot.h - volH - 8.f;

        const int vis = std::min(visible_, n);
        pan_ = std::min(pan_, n - vis);
        const int end   = n - pan_;
        const int start = end - vis;
        const float slot = plot.w / static_cast<float>(vis);

        // ---- price range of the visible window --------------------------------
        double lo = c[start].low, hi = c[start].high, maxVol = 1.0;
        for (int i = start; i < end; ++i) {
            lo = std::min(lo, c[i].low);
            hi = std::max(hi, c[i].high);
            maxVol = std::max(maxVol, c[i].volume);
        }
        double pad = (hi - lo) * 0.08;
        if (pad <= 0.0) pad = 1.0;
        lo -= pad; hi += pad;
        auto yOf = [&](double p) { return plot.y + static_cast<float>((hi - p) / (hi - lo)) * priceH; };
        auto xOf = [&](int i)    { return plot.x + (i - start) * slot + slot * 0.5f; };

        // ---- horizontal grid + price labels -----------------------------------
        const double step = niceStep((hi - lo) / 6.0);
        for (double p = std::ceil(lo / step) * step; p < hi; p += step) {
            float y = yOf(p);
            Neon::line(t, {plot.x, y}, {plot.x + plot.w, y}, Neon::Grid);
            Neon::text(t, f, Neon::fmt("%.2f", p), 11, {plot.x + plot.w + 8, y - 7}, Neon::TextMain);
        }
        // ---- vertical grid + bar index labels ---------------------------------
        const int labelEvery = std::max(1, vis / 6);
        for (int i = start; i < end; ++i) {
            if (i % labelEvery != 0) continue;
            float x = xOf(i);
            Neon::line(t, {x, plot.y}, {x, plot.y + plot.h}, Neon::withAlpha(Neon::Grid, 120));
            Neon::text(t, f, "#" + std::to_string(i), 10, {x - 10, plot.y + plot.h + 5}, Theme::Dim);
        }

        // ---- volume bars -------------------------------------------------------
        const float baseY = plot.y + plot.h;
        for (int i = start; i < end; ++i) {
            bool up = c[i].close >= c[i].open;
            float h = static_cast<float>(c[i].volume / maxVol) * volH;
            Neon::rect(t, {xOf(i) - slot * 0.35f, baseY - h}, {slot * 0.7f, h},
                       Neon::withAlpha(up ? Neon::Green : Neon::Red, 70));
        }

        // ---- candles (with soft neon glow) ------------------------------------
        for (int i = start; i < end; ++i) {
            const GuiCandle& k = c[i];
            bool up = k.close >= k.open;
            sf::Color col = up ? Neon::Green : Neon::Red;
            float x    = xOf(i);
            float bodyW = std::max(2.f, slot * 0.68f);
            float yT = yOf(std::max(k.open, k.close));
            float yB = yOf(std::min(k.open, k.close));
            float bodyH = std::max(1.5f, yB - yT);

            Neon::rect(t, {x - 0.8f, yOf(k.high)}, {1.6f, yOf(k.low) - yOf(k.high)}, col);       // wick
            Neon::rect(t, {x - bodyW * 0.5f - 2, yT - 2}, {bodyW + 4, bodyH + 4},                 // glow
                       Neon::withAlpha(col, 38));
            Neon::rect(t, {x - bodyW * 0.5f, yT}, {bodyW, bodyH}, col);                           // body
        }

        // ---- moving averages (later fed by the Segment Tree) -------------------
        drawMA(t, c, start, end, 10, Theme::Cyan,    xOf, yOf);
        drawMA(t, c, start, end, 30, Theme::Magenta, xOf, yOf);

        // ---- live price line + tag --------------------------------------------
        const double last = c.back().close;
        if (pan_ == 0 || (n - 1) < end) {
            sf::Color pc = (c.back().close >= c.back().open) ? Neon::Green : Neon::Red;
            float y = yOf(last);
            for (float x = plot.x; x < plot.x + plot.w; x += 9.f)
                Neon::line(t, {x, y}, {std::min(x + 4.f, plot.x + plot.w), y}, Neon::withAlpha(pc, 160));
            priceTag(t, f, plot, axisW, y, last, pc);
        }

        // ---- crosshair + read-out ---------------------------------------------
        int hoverIdx = -1;
        if (plot.contains(mouse)) {
            hoverIdx = std::max(start, std::min(end - 1, start + static_cast<int>((mouse.x - plot.x) / slot)));
            float cx = xOf(hoverIdx);
            sf::Color ch = Neon::withAlpha(Neon::TextMain, 90);
            Neon::line(t, {cx, plot.y}, {cx, plot.y + plot.h}, ch);
            Neon::line(t, {plot.x, mouse.y}, {plot.x + plot.w, mouse.y}, ch);
            if (mouse.y <= plot.y + priceH) {
                double mp = hi - (mouse.y - plot.y) / priceH * (hi - lo);
                priceTag(t, f, plot, axisW, mouse.y, mp, Neon::Gold);
            }
        }
        const GuiCandle& info = c[hoverIdx >= 0 ? hoverIdx : n - 1];
        double chg = (info.close - info.open) / info.open * 100.0;
        sf::Color ic = chg >= 0 ? Neon::Green : Neon::Red;
        std::string s = "O " + Neon::fmt("%.2f", info.open) + "   H " + Neon::fmt("%.2f", info.high) +
                        "   L " + Neon::fmt("%.2f", info.low) + "   C " + Neon::fmt("%.2f", info.close) +
                        "   V " + Neon::fmt("%.0f", info.volume) + "   " +
                        (chg >= 0 ? "+" : "") + Neon::fmt("%.2f", chg) + "%";
        Neon::text(t, f, s, 12, {plot.x + 8, plot.y + 4}, ic);
        Neon::text(t, f, "MA10", 11, {plot.x + 8, plot.y + 22}, Theme::Cyan);
        Neon::text(t, f, "MA30", 11, {plot.x + 52, plot.y + 22}, Theme::Magenta);
        Neon::text(t, f, "(Segment Tree)", 11, {plot.x + 96, plot.y + 22}, Theme::Dim);

        // pulsing dot on the newest candle when the view is live
        if (pan_ == 0) {
            float pulse = (std::sin(time * 6.f) + 1.f) * 0.5f;
            sf::CircleShape dot(3.f + 2.f * pulse);
            dot.setOrigin({dot.getRadius(), dot.getRadius()});
            dot.setPosition({xOf(n - 1), yOf(last)});
            dot.setFillColor(Neon::withAlpha(Neon::Gold, static_cast<std::uint8_t>(120 + 100 * pulse)));
            t.draw(dot);
        }
    }

private:
    int visible_ = 70;
    int pan_ = 0;

    static double niceStep(double raw) {
        if (raw <= 0.0) return 1.0;
        double e = std::pow(10.0, std::floor(std::log10(raw)));
        double m = raw / e;
        double nm = m < 1.5 ? 1.0 : m < 3.0 ? 2.0 : m < 7.0 ? 5.0 : 10.0;
        return nm * e;
    }

    static void priceTag(sf::RenderTarget& t, const sf::Font& f, Neon::Box plot, float axisW,
                         float y, double price, sf::Color col) {
        Neon::rect(t, {plot.x + plot.w + 3, y - 9}, {axisW + 4, 18}, col);
        Neon::text(t, f, Neon::fmt("%.2f", price), 11, {plot.x + plot.w + 8, y - 7}, Theme::Bg);
    }

    template <typename XF, typename YF>
    static void drawMA(sf::RenderTarget& t, const std::vector<GuiCandle>& c, int start, int end,
                       int period, sf::Color col, XF xOf, YF yOf) {
        sf::VertexArray va(sf::PrimitiveType::LineStrip);
        sf::VertexArray va2(sf::PrimitiveType::LineStrip);   // 1px offset = thicker line
        for (int i = std::max(start, period - 1); i < end; ++i) {
            double s = 0;
            for (int k = i - period + 1; k <= i; ++k) s += c[k].close;
            float x = xOf(i), y = yOf(s / period);
            va.append(sf::Vertex{{x, y}, col});
            va2.append(sf::Vertex{{x, y + 1.f}, Neon::withAlpha(col, 140)});
        }
        t.draw(va);
        t.draw(va2);
    }
};

#endif  // GUI_CHART_H