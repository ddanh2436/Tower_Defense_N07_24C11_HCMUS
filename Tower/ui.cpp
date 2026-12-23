#include "ui.h"
#include "TextureManager.h"
#include <cmath>
#include <cstdio>
#include <sstream>

namespace ui {
    Audit audit;

    void hot(sf::FloatRect r) {
        if (audit.on) {
            audit.hots.push_back(r);
        }
    }

    void modal() {
        audit.hots.clear();
        audit.labs.clear();
        audit.boxes.clear();
    }

    std::vector<std::string> auditReport() {
        std::vector<std::string> bad;
        auto box = [](sf::FloatRect r) {
            char b[80];
            std::snprintf(b, sizeof b, " [%d,%d %dx%d]", int(r.left), int(r.top), int(r.width), int(r.height));
            return std::string(b);
        };
        const sf::FloatRect scr(0, 0, 1920, 1080);
        for (size_t i = 0; i < audit.hots.size(); ++i) {
            const auto r = audit.hots[i];
            if (r.width < 64 || r.height < 64) {
                bad.push_back("nut nho hon 64px" + box(r));
            }
            if (r.left < 0 || r.top < 0 || r.left + r.width > 1920 || r.top + r.height > 1080) {
                bad.push_back("nut ra ngoai man" + box(r));
            }
            for (size_t j = i + 1; j < audit.hots.size(); ++j) {
                if (r.intersects(audit.hots[j])) {
                    bad.push_back("hai nut de nhau" + box(r) + box(audit.hots[j]));
                }
            }
        }
        for (size_t i = 0; i < audit.labs.size(); ++i) {
            const auto& l = audit.labs[i];
            const auto b = l.boxed ? l.box : scr;
            const float m =
                std::min(std::min(l.r.left - b.left, l.r.top - b.top),
                         std::min(b.left + b.width - l.r.left - l.r.width, b.top + b.height - l.r.top - l.r.height));
            if (m < 6) {
                bad.push_back("chu sat mep " + std::to_string(int(std::floor(m))) + "px: '" + l.s + "'" + box(l.r) +
                              box(b));
            }
            if (l.cross) {
                bad.push_back("chu vat qua mep khung: '" + l.s + "'" + box(l.r));
            }
            if (l.size < 24) {
                bad.push_back("chu nho hon 24: '" + l.s + "'");
            }
            for (size_t j = i + 1; j < audit.labs.size(); ++j) {
                sf::FloatRect x;
                const auto& o = audit.labs[j];
                if (l.r.intersects(o.r, x) && x.width > 2 && x.height > 2 && l.box == o.box) {
                    bad.push_back("chu de nhau: '" + l.s + "' va '" + o.s + "'");
                }
            }
        }
        return bad;
    }

    // Khung chua = khung nho nhat ve truoc do co chua tam cua chu.
    static void note(const std::string& s, sf::FloatRect r, int size) {
        if (!audit.on || s.empty()) {
            return;
        }
        Audit::Lab l{ s, r, {}, size, false, false };
        const sf::Vector2f c(r.left + r.width / 2, r.top + r.height / 2);
        for (auto& b : audit.boxes) {
            if (b.contains(c) && (!l.boxed || b.width * b.height <= l.box.width * l.box.height)) {
                l.box = b;
                l.boxed = true;
                l.cross = false; // khung truoc no bi no de len
            }
            sf::FloatRect x;
            if (!b.contains(c) && b.intersects(r, x) && x.width > 8 && x.height > 4) {
                l.cross = true;
            }
        }
        audit.labs.push_back(l);
    }

    static sf::String u8(const std::string& s) {
        return sf::String::fromUtf8(s.begin(), s.end());
    }

    sf::Font& font() {
        static sf::Font f;
        static bool ok = f.loadFromFile("assets/VT323-Regular.ttf");
        (void)ok;
        return f;
    }

    void begin(const sf::RenderTarget& t) {
        const auto v = t.getViewport(t.getView());
        font().setSmooth(std::abs(v.width - t.getView().getSize().x) > .5f);
    }

    static sf::Text& shared(const std::string& s, int size) {
        static sf::Text t;
        t.setFont(font());
        t.setCharacterSize(size);
        t.setString(u8(s));
        return t;
    }

    float width(const std::string& s, int size) {
        sf::Text& t = shared(s, size);
        return t.findCharacterPos(t.getString().getSize()).x - t.getPosition().x;
    }

    float text(RT& t, const std::string& s, float x, float yMid, int size, sf::Color c, Align a, bool shadow,
               float outline) {
        const float w = width(s, size), cap = -font().getGlyph('H', size, false).bounds.top;
        sf::Text& q = shared(s, size);
        x -= a == M ? w / 2 : a == R ? w : 0;
        const float px = std::round(x), py = std::round(yMid + cap / 2 - size);
        if (shadow) {
            q.setFillColor(sf::Color(12, 15, 42, c.a));
            q.setPosition(px + 2, py + 2);
            t.draw(q);
        }
        q.setFillColor(c);
        q.setPosition(px, py);
        q.setOutlineColor(sf::Color(12, 15, 42, c.a));
        q.setOutlineThickness(outline);
        t.draw(q);
        q.setOutlineThickness(0);
        if (audit.on && c.a > 100) {
            note(s, q.getGlobalBounds(), size);
        }
        q.setPosition(0, 0);
        return w;
    }

    std::vector<std::string> wrap(const std::string& s, int size, float maxW) {
        std::vector<std::string> out;
        std::stringstream lines(s);
        std::string ln;
        while (std::getline(lines, ln)) {
            std::stringstream ws(ln);
            std::string w, cur;
            const size_t first = out.size();
            while (ws >> w) {
                std::string n = cur.empty() ? w : cur + " " + w;
                if (!cur.empty() && width(n, size) > maxW) {
                    out.push_back(cur);
                    cur = w;
                }
                else {
                    cur = n;
                }
            }
            // Khong de mot tu le o dong cuoi: keo them tu cuoi cua dong tren xuong.
            if (const size_t p = out.empty() ? cur.npos : out.back().rfind(' ');
                out.size() > first && p != cur.npos && cur.find(' ') == cur.npos &&
                width(out.back().substr(p + 1) + " " + cur, size) <= maxW) {
                cur = out.back().substr(p + 1) + " " + cur;
                out.back().resize(p);
            }
            out.push_back(cur);
        }
        return out;
    }

    float para(RT& t, const std::string& s, float x, float y, int size, float maxW, sf::Color c, Align a) {
        for (auto& l : wrap(s, size, maxW)) {
            text(t, l, x, y + size * .5f, size, c, a);
            y += size * 1.08f;
        }
        return y;
    }

    void rect(RT& t, sf::FloatRect r, sf::Color c) {
        if (audit.on && c.a > 200 && r.height >= 36 && r.height <= 130 && r.width >= 50) {
            audit.boxes.push_back(r);
        }
        static sf::RectangleShape s;
        s.setSize({ r.width, r.height });
        s.setPosition(r.left, r.top);
        s.setFillColor(c);
        t.draw(s);
    }

    // Hinh chu nhat goc khia 2 bac, kieu pixel. Quiet: khong de rect() ghi cac manh nay vao so kiem giao dien.
    static void notch(RT& t, sf::FloatRect r, float n, sf::Color c) {
        struct Quiet {
            bool on = audit.on;

            Quiet() { audit.on = false; }

            ~Quiet() { audit.on = on; }
        } quiet;

        rect(t, { r.left + 2 * n, r.top, r.width - 4 * n, r.height }, c);
        rect(t, { r.left + n, r.top + n, n, r.height - 2 * n }, c);
        rect(t, { r.left + r.width - 2 * n, r.top + n, n, r.height - 2 * n }, c);
        rect(t, { r.left, r.top + 2 * n, n, r.height - 4 * n }, c);
        rect(t, { r.left + r.width - n, r.top + 2 * n, n, r.height - 4 * n }, c);
    }

    static sf::FloatRect inset(sf::FloatRect r, float d) {
        return { r.left + d, r.top + d, r.width - 2 * d, r.height - 2 * d };
    }

    void panel(RT& t, sf::FloatRect r, sf::Color fill, sf::Color edge) {
        if (audit.on) {
            audit.boxes.push_back(inset(r, 8)); // long khung, da tru vien 8px
        }
        notch(t, { r.left + 4, r.top + 6, r.width, r.height }, 4, sf::Color(0, 0, 0, 90));
        notch(t, r, 4, INK);
        notch(t, inset(r, 4), 4, edge);
        rect(t, { r.left + 12, r.top + r.height - 8, r.width - 24, 4 },
             sf::Color(edge.r * 2 / 3, edge.g * 2 / 3, edge.b * 2 / 3));
        notch(t, inset(r, 8), 4, fill);
    }

    sf::Texture& tex(const std::string& p, bool smooth) {
        sf::Texture& x = TextureManager::getTexture(p);
        if (smooth != x.isSmooth()) {
            x.setSmooth(smooth);
        }
        return x;
    }

    void sprite(RT& t, const std::string& p, sf::IntRect src, float cx, float cy, float scale, sf::Color c, float rot) {
        sf::Sprite s(tex(p));
        if (src.width) {
            s.setTextureRect(src);
        }
        const auto b = s.getLocalBounds();
        s.setOrigin(b.width / 2, b.height / 2);
        s.setScale(scale, scale);
        s.setRotation(rot);
        s.setPosition(rot ? cx : std::round(cx - b.width * scale / 2) + b.width * scale / 2,
                      rot ? cy : std::round(cy - b.height * scale / 2) + b.height * scale / 2);
        s.setColor(c);
        t.draw(s);
    }

    void icon(RT& t, int i, float cx, float cy, float scale, sf::Color c) {
        if (i >= 0) {
            sprite(t, "assets/new/icons.png", { i * 24, 0, 24, 24 }, cx, cy, scale, c);
        }
    }

    void bar(RT& t, sf::FloatRect r, float k, sf::Color c) {
        k = std::max(0.f, std::min(1.f, k));
        rect(t, r, INK);
        rect(t, inset(r, 3), NAVY2);
        r = inset(r, 3);
        r.width *= k;
        rect(t, r, c);
        r.height = std::max(2.f, r.height / 3);
        rect(t, r, sf::Color(255, 255, 255, 70));
    }

    bool button(RT& t, const In& in, sf::FloatRect r, const std::string& label, int ic, Style st, bool on, bool sel,
                int size) {
        const bool hov = on && r.contains(in.m);
        hot(r);
        sf::Color fill = st == PRIMARY  ? sf::Color(58, 122, 72)
                         : st == DANGER ? sf::Color(150, 48, 52)
                                        : NAVY2,
                  edge = st == PRIMARY  ? sf::Color(166, 206, 90)
                         : st == DANGER ? sf::Color(240, 120, 100)
                                        : sf::Color(108, 129, 161);
        if (!on) {
            fill = sf::Color(40, 42, 60);
            edge = sf::Color(74, 78, 100);
        }
        else if (hov) {
            fill = sf::Color(fill.r + 26, fill.g + 26, fill.b + 26);
            edge = YELLOW;
        }
        if (sel) {
            edge = YELLOW;
        }
        panel(t, r, fill, edge);
        rect(t, { r.left + 16, r.top + 10, r.width - 32, 2 }, sf::Color(255, 255, 255, 40));
        const float isz = ic >= 0 ? 48.f : 0.f, gap = ic >= 0 && !label.empty() ? 12.f : 0.f,
                    room = r.width - 2 * std::max(20.f, r.height * .28f) - isz - gap;
        while (size > 24 && width(label, size) > room) {
            size -= 2;
        }
        const float w = label.empty() ? 0 : width(label, size);
        float x = r.left + (r.width - w - isz - gap) / 2;
        const float y = r.top + r.height / 2 - 1;
        const sf::Color fg = on ? WHITE : sf::Color(130, 134, 156);
        if (ic >= 0) {
            icon(t, ic, x + isz / 2, y, 2, on ? sf::Color::White : sf::Color(120, 120, 140));
            x += isz + gap;
        }
        if (!label.empty()) {
            text(t, label, x, y, size, fg);
        }
        return hov && in.click;
    }

    std::string fmt(const char* f, int v) {
        char b[160];
        std::snprintf(b, sizeof b, f, v);
        return b;
    }
} // namespace ui
