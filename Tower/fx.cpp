#include "fx.h"
#include "ui.h"
#include <algorithm>
#include <cmath>
#include <random>
using V = sf::Vector2f;
using C = sf::Color;
static std::mt19937 rng(12345);

static float rf(float a, float b) {
    return std::uniform_real_distribution<float>(a, b)(rng);
}

static V pol(float a, float r) {
    return { std::cos(a) * r, std::sin(a) * r };
}

static float ang(V d) {
    return std::atan2(d.y, d.x);
}

static C mix(C a, C b, float k) {
    auto m = [k](int x, int y) { return sf::Uint8(x + (y - x) * k); };
    return { m(a.r, b.r), m(a.g, b.g), m(a.b, b.b), m(a.a, b.a) };
}

static C al(C c, float a) {
    c.a = sf::Uint8(c.a * std::max(0.f, std::min(1.f, a)));
    return c;
}

static const float PI2 = 6.2831853f;

// O vuong bam luoi 2px.
static void quad(sf::VertexArray& va, V p, float s, C c) {
    const float h = std::max(1.f, std::round(s / 2)), x = std::round(p.x / 2) * 2, y = std::round(p.y / 2) * 2;
    va.append({ { x - h, y - h }, c });
    va.append({ { x + h, y - h }, c });
    va.append({ { x + h, y + h }, c });
    va.append({ { x - h, y + h }, c });
}

static void thick(sf::VertexArray& va, V a, V b, float w, C c) {
    V d = b - a;
    const float l = std::hypot(d.x, d.y);
    if (l < .01f) {
        return;
    }
    V n(-d.y / l * w / 2, d.x / l * w / 2);
    va.append({ a + n, c });
    va.append({ b + n, c });
    va.append({ b - n, c });
    va.append({ a - n, c });
}

void Fx::drawLight(RT& t, V p, float r, C c, const sf::RenderStates& st) {
    static sf::Texture tx;
    static bool ok = [] {
        sf::Image im;
        im.create(64, 64, C::Transparent);
        for (int y = 0; y < 64; ++y) {
            for (int x = 0; x < 64; ++x) {
                float d = std::hypot(x - 31.5f, y - 31.5f) / 32, k = d >= 1 ? 0 : (1 - d) * (1 - d * .35f);
                k = std::floor(k * 10 + ((x + y) % 2) * .5f) / 10;
                im.setPixel(x, y, C(255, 255, 255, sf::Uint8(255 * std::min(1.f, k))));
            }
        }
        return tx.loadFromImage(im);
    }();
    (void)ok;
    sf::Sprite s(tx);
    s.setOrigin(32, 32);
    s.setScale(r / 32, r / 32);
    s.setPosition(p);
    s.setColor(c);
    t.draw(s, st);
}

void Fx::clear() {
    _ps.clear();
    _rings.clear();
    _beams.clear();
    _decals.clear();
    _flashes.clear();
    _bells.clear();
    meteors.clear();
    _coins.clear();
    _crosses.clear();
    _arrived = 0;
    _shake = flash = 0;
}

void Fx::add(V p, V v, float life, float s0, float s1, C a, C b, float g, float drag, bool gl) {
    if (_ps.size() < (calm ? 160u : 700u)) {
        _ps.push_back({ p, v, life, life, s0, s1, a, b, g, drag, gl });
    }
}

void Fx::update(float dt) {
    _t += dt;
    _shake = std::max(0.f, _shake - dt * 26);
    flash = std::max(0.f, flash - dt * 3.5f);
    for (auto& p : _ps) {
        p.life -= dt;
        p.v.y += p.g * dt;
        p.v *= std::max(0.f, 1 - p.drag * dt);
        p.p += p.v * dt;
    }
    auto gone = [](auto& v, auto f) { v.erase(std::remove_if(v.begin(), v.end(), f), v.end()); };
    gone(_ps, [](P& p) { return p.life <= 0; });
    for (auto& r : _rings) {
        r.t += dt;
    }
    gone(_rings, [](Ring& r) { return r.t >= r.max; });
    for (auto& b : _beams) {
        b.t += dt;
    }
    gone(_beams, [](Beam& r) { return r.t >= r.max; });
    for (auto& d : _decals) {
        d.t -= dt;
    }
    gone(_decals, [](Decal& r) { return r.t <= 0; });
    for (auto& f : _flashes) {
        f.t += dt;
    }
    gone(_flashes, [](Flash& r) { return r.t >= r.max; });
    for (auto& b : _bells) {
        b.t += dt;
    }
    gone(_bells, [](Bell& b) { return b.t > .8f; });
    for (auto& c : _coins) {
        c.t += dt * 1.6f;
        if (c.t >= 1) {
            ++_arrived;
        }
    }
    gone(_coins, [](Coin& c) { return c.t >= 1; });
    for (auto& c : _crosses) {
        c.t -= dt;
    }
    gone(_crosses, [](Cross& c) { return c.t <= 0; });
    const bool puff = tick(_puff, dt);
    for (auto& m : meteors) {
        m.t -= dt;
        if (puff && m.t < .4f && m.t > 0) {
            V q = m.p + V(m.t * 620, -m.t * 1500);
            add(q, { rf(20, 80), rf(-140, -40) }, .35f, 14, 4, C(253, 209, 121), C(178, 45, 45, 0), 0, 1, true);
        }
        if (m.t <= 0) {
            explode(m.p, 52);
        }
    }
    gone(meteors, [](Meteor& m) { return m.t <= 0; });
    if (weather != CLEAR) {
        for (_amb += dt *
                     (weather == RAIN   ? 3400
                      : weather == SNOW ? 26
                      : weather == DUST ? 34
                                        : 7) *
                     (calm ? .3f : 1.f);
             _amb >= 1; _amb -= 1) {
            const V p(rf(-100, 2000), rf(-60, weather == RAIN ? 1000 : 900));
            if (weather == RAIN) {
                _beams.push_back({ p, p + V(-14, 58), 0, .1f, C(206, 224, 255, 190), 3, false });
            }
            else if (weather == DUST) { // cat bay ngang sat dat, vet dai chay theo gio
                const float s = rf(300, 520);
                add({ rf(-300, 1700), p.y }, { s, rf(8, 34) }, rf(1.1f, 2.2f), rf(3, 6), 3, C(255, 226, 170, 130),
                    C(236, 190, 130, 0));
                if (rng() % 9 == 0) {
                    add({ rf(-200, 1500), rf(0, 1080) }, { s * .5f, -6 }, rf(1.5f, 2.6f), 22, 46, C(230, 186, 132, 34),
                        C(230, 186, 132, 0));
                }
            }
            else if (weather == SNOW) {
                add(p, { rf(-34, 6), rf(26, 58) }, rf(3, 6), rf(3, 6), 3, C(255, 255, 255, 220), C(220, 235, 255, 0));
            }
            else {
                static const C L[] = { C(201, 65, 60), C(235, 122, 82), C(222, 159, 71), C(143, 42, 58) };
                C c = L[rng() % 4];
                add(p, { rf(-46, -10), rf(18, 44) }, rf(3, 6), 6, 4, c, al(c, 0));
                if (rng() % 3 == 0) {
                    add({ rf(0, 1920), rf(120, 960) }, { rf(-14, 14), rf(-14, 6) }, 2.6f, 4, 2, C(200, 255, 170),
                        C(120, 220, 120, 0), 0, 0, true);
                }
            }
        }
    }
}

V Fx::shakeOffset() const {
    return _shake < .4f ? V() : V(std::round(std::sin(_t * 71) * _shake), std::round(std::cos(_t * 93) * _shake));
}

void Fx::quads(RT& t, bool gl) {
    static sf::VertexArray va(sf::Quads);
    va.clear();
    for (auto& p : _ps) {
        if (p.glow == gl) {
            const float k = 1 - p.life / p.max;
            quad(va, p.p, p.s0 + (p.s1 - p.s0) * k, mix(p.a, p.b, k));
        }
    }
    if (va.getVertexCount()) {
        t.draw(va, gl ? sf::BlendAdd : sf::BlendAlpha);
    }
}

static void dots(sf::VertexArray& va, V p, float r, float w, C c, float ry = 1) {
    const int n = std::max(10, int(PI2 * r / (w * 1.35f)));
    for (int i = 0; i < n; ++i) {
        V q = pol(PI2 * i / n, r);
        q.y *= ry;
        quad(va, p + q, w, c);
    }
}

void Fx::ground(RT& t) {
    static sf::VertexArray va(sf::Quads);
    va.clear();
    for (auto& d : _decals) {
        std::mt19937 r(unsigned(d.p.x * 7 + d.p.y));
        const float a = std::min(1.f, d.t / 1.5f);
        for (int i = 0; i < int(d.r * 1.5f); ++i) {
            V q = pol(r() % 628 / 100.f, std::sqrt(r() % 1000 / 1000.f) * d.r);
            q.y *= .55f;
            quad(va, d.p + q, 5 + r() % 5, al(d.c, a * .5f));
        }
    }
    for (auto& r : _rings) {
        if (!r.top) {
            const float k = r.t / r.max, e = 1 - (1 - k) * (1 - k);
            dots(va, r.p, r.r0 + (r.r1 - r.r0) * e, r.w, al(r.c, 1 - k), .62f);
        }
    }
    if (va.getVertexCount()) {
        t.draw(va);
    }
}

void Fx::draw(RT& t) {
    quads(t, false);
    static sf::VertexArray va(sf::Quads);
    va.clear();
    for (auto& b : _beams) {
        if (!b.jag) {
            thick(va, b.a, b.b, b.w * (1 - .6f * b.t / b.max), al(b.c, 1 - b.t / b.max));
        }
    }
    if (va.getVertexCount()) {
        t.draw(va);
    }
}

void Fx::glow(RT& t) {
    quads(t, true);
    for (auto& f : _flashes) {
        drawLight(t, f.p, f.r * .55f, al(f.c, .8f * (1 - f.t / f.max)), sf::BlendAdd);
    }
    static sf::VertexArray va(sf::Quads);
    va.clear();
    for (auto& r : _rings) {
        if (r.top) {
            const float k = r.t / r.max, e = 1 - (1 - k) * (1 - k);
            dots(va, r.p, r.r0 + (r.r1 - r.r0) * e, r.w, al(r.c, 1 - k));
        }
    }
    static std::mt19937 jag;
    if (!_beams.empty()) {
        jag.seed(unsigned(_t * 60)); // set gap khuc lai 60 lan moi giay, khong theo tan so man hinh
    }
    std::swap(rng, jag);
    for (auto& b : _beams) {
        // Set: 3 lop.
        if (b.jag) {
            const float k = 1 - b.t / b.max;
            V d = b.b - b.a;
            const float l = std::hypot(d.x, d.y);
            if (l < 1) {
                continue;
            }
            const V n(-d.y / l, d.x / l);
            const int s = std::max(3, int(l / 22));
            V prev = b.a;
            for (int i = 1; i <= s; ++i) {
                V q = b.a + d * (float(i) / s) + (i == s ? V() : n * rf(-15, 15));
                thick(va, prev, q, b.w * 4, C(70, 120, 255, sf::Uint8(70 * k)));
                thick(va, prev, q, b.w * 1.9f, C(120, 180, 255, sf::Uint8(200 * k)));
                thick(va, prev, q, b.w, C(255, 255, 255, sf::Uint8(255 * k)));
                if (rng() % 4 == 0) {
                    V e = q + pol(rf(0, PI2), rf(12, 30));
                    thick(va, q, e, b.w * .7f, C(150, 200, 255, sf::Uint8(190 * k)));
                }
                prev = q;
            }
        }
    }
    std::swap(rng, jag);
    if (va.getVertexCount()) {
        t.draw(va, sf::BlendAdd);
    }
    for (auto& b : _bells) {
        const float k = b.t / .8f;
        ui::icon(t, I_BELL, b.p.x, b.p.y - 14 * k, 2.5f,
                 C(255, 255, 255, sf::Uint8(255 * std::min(1.f, 2.2f * (1 - k)))));
    }
    for (auto& m : meteors) {
        if (m.t < .4f) {
            V q = m.p + V(m.t * 620, -m.t * 1500);
            drawLight(t, q, 60, C(255, 150, 60, 200), sf::BlendAdd);
            ui::icon(t, I_METEOR, q.x, q.y, 3);
        }
    }
    if (flash > 0) {
        ui::rect(t, { 0, 0, 1920, 1080 }, al(flashColor, flash));
    }
}

void Fx::addLights(std::vector<Light>& o) const {
    for (auto& f : _flashes) {
        o.push_back({ f.p, f.r * 1.7f, al(f.c, 1 - f.t / f.max) });
    }
    for (auto& b : _beams) {
        if (b.jag) {
            o.push_back({ (b.a + b.b) / 2.f, 170, C(120, 170, 255, sf::Uint8(200 * (1 - b.t / b.max))) });
        }
    }
    for (auto& r : _rings) {
        if (r.top) {
            o.push_back({ r.p, r.r1 * 1.25f, al(r.c, .8f * (1 - r.t / r.max)) });
        }
    }
}

// ------------------------------------------------------------------ cong thuc
void Fx::arrowTrail(V p, V d) {
    _beams.push_back({ p - d * 26.f, p, 0, .10f, C(241, 246, 240, 150), 3, false });
}

void Fx::arrowHit(V p, V d) {
    for (int i = 0; i < 5; ++i) {
        add(p, pol(ang(d) + 3.14f + rf(-.9f, .9f), rf(60, 170)), rf(.15f, .3f), 5, 2, C(254, 225, 184),
            C(165, 120, 85, 0), 300);
    }
}

void Fx::muzzle(V p, V d) {
    light(p, 110, .14f, C(255, 190, 90));
    for (int i = 0; i < 7; ++i) {
        add(p + d * rf(0, 12), pol(ang(d) + rf(-.5f, .5f), rf(90, 240)), .16f, 11, 4, C(255, 240, 180),
            C(240, 120, 40, 0), 0, 3, true);
    }
    for (int i = 0; i < 6; ++i) {
        add(p, pol(ang(d) + rf(-.7f, .7f), rf(20, 90)) + V(0, -18), rf(.4f, .75f), 8, 18, C(188, 195, 208, 200),
            C(99, 102, 99, 0), 0, 2);
    }
}

void Fx::shellTrail(V p) {
    add(p, { rf(-12, 12), rf(-22, 0) }, .4f, 9, 14, C(135, 133, 124, 170), C(99, 102, 99, 0));
    add(p, { rf(-10, 10), rf(-10, 10) }, .18f, 8, 3, C(253, 180, 90), C(200, 60, 40, 0), 0, 0, true);
}

void Fx::explode(V p, float r) {
    light(p, r * 1.8f, .18f, C(235, 150, 60));
    ring(p, r * .3f, r * 1.05f, .32f, C(255, 214, 130), 7);
    ring(p, r * .4f, r * 1.25f, .5f, C(120, 90, 80, 170), 8, false);
    shake(r / 11);
    _decals.push_back({ p, r * .62f, 6, C(40, 28, 30) });
    for (int i = 0; i < 16; ++i) {
        add(p + pol(rf(0, PI2), rf(0, r * .3f)), pol(rf(0, PI2), rf(40, r * 4)), rf(.18f, .38f), 16, 5,
            C(255, 236, 170), C(214, 60, 40, 0), 0, 4, true);
    }
    for (int i = 0; i < 11; ++i) {
        add(p + pol(rf(0, PI2), rf(0, r * .5f)), pol(rf(0, PI2), rf(10, 60)) + V(0, -34), rf(.5f, .95f), 12, 26,
            C(99, 90, 92, 200), C(61, 51, 51, 0), 0, 1.6f);
    }
    for (int i = 0; i < 9; ++i) {
        add(p, pol(rf(-3.0f, -.14f), rf(120, 330)), rf(.4f, .7f), 7, 4, C(115, 76, 68), C(61, 51, 51, 60), 780);
    }
}

void Fx::iceTrail(V p) {
    add(p + pol(rf(0, PI2), 5), { rf(-14, 14), rf(6, 34) }, .42f, 6, 2, C(241, 251, 255, 230), C(90, 160, 220, 0), 0, 0,
        rng() % 2);
}

void Fx::iceHit(V p, float r) {
    light(p, 80, .2f, C(130, 210, 255));
    ring(p + V(0, 14), 8, std::max(34.f, r), .4f, C(164, 226, 244), 5, false);
    _decals.push_back({ p + V(0, 16), std::max(24.f, r * .7f), 1.6f, C(200, 240, 255) });
    for (int i = 0; i < 10; ++i) {
        add(p, pol(PI2 * i / 10 + rf(-.2f, .2f), rf(90, 200)), rf(.22f, .42f), 8, 3, C(241, 251, 255),
            C(58, 95, 168, 0), 260, 2);
    }
    for (int i = 0; i < 5; ++i) {
        add(p + V(rf(-18, 18), rf(-6, 14)), { rf(-8, 8), rf(-26, -8) }, .7f, 10, 18, C(200, 236, 255, 120),
            C(200, 236, 255, 0));
    }
}

void Fx::zap(V a, V b, bool th) {
    _beams.push_back({ a, b, 0, .2f, C::White, th ? 4.f : 3.f, true });
}

void Fx::zapHit(V p) {
    light(p, 44, .14f, C(100, 150, 230));
    for (int i = 0; i < 5; ++i) {
        add(p, pol(rf(0, PI2), rf(80, 230)), rf(.14f, .32f), 5, 2, C(255, 255, 255), C(90, 140, 255, 0), 200, 1, true);
    }
}

void Fx::boltTrail(V a, V b) {
    _beams.push_back({ a, b, 0, .22f, C(254, 225, 184, 170), 5, false });
    _beams.push_back({ a, b, 0, .12f, C(255, 255, 255, 220), 2, false });
}

void Fx::splinters(V p, V d) {
    for (int i = 0; i < 8; ++i) {
        add(p, pol(ang(d) + rf(-.6f, .6f), rf(120, 340)), rf(.2f, .42f), 6, 3,
            rng() % 2 ? C(165, 120, 85) : C(181, 89, 69), C(61, 51, 51, 0), 520);
    }
}

void Fx::backHit(V p, V d) {
    for (int i = 0; i < 7; ++i) {
        add(p, pol(ang(d) + rf(-.7f, .7f), rf(110, 280)), rf(.2f, .4f), 6, 3, C(255, 236, 150), C(222, 130, 50, 0), 240,
            0, true);
    }
}

void Fx::blocked(V p, V d) {
    for (int i = 0; i < 4; ++i) {
        add(p, pol(ang(d) + 3.14f + rf(-.8f, .8f), rf(80, 200)), .2f, 5, 2, C(213, 214, 219), C(108, 129, 161, 0), 300);
    }
    ring(p, 6, 20, .16f, C(188, 195, 208, 210), 3);
}

void Fx::bell(V p, float r) {
    _bells.push_back({ V(p.x, std::max(190.f, p.y - r)), 0 });
    light(p, r * 1.3f, .55f, C(255, 205, 110));
    shake(4);
    for (int i = 0; i < 3; ++i) {
        _rings.push_back({ p, 10 + i * 6.f, r, 0.f, .55f + i * .2f, C(255, 214 - i * 20, 120), 8.f - i * 2, true });
    }
    for (int i = 0; i < 40; ++i) {
        V q = pol(PI2 * i / 40, 1);
        add(p + q * 20.f, q * r * rf(1.5f, 2.f), .6f, 7, 3, C(255, 240, 180), C(222, 159, 71, 0), 0, 1.4f, true);
    }
}

void Fx::hum(V p, float r) {
    light(p, r, .5f, C(120, 255, 190));
    ring(p, 14, r, .6f, C(140, 240, 180), 7);
    ring(p, 6, r * .8f, .8f, C(197, 207, 77), 4);
}

void Fx::meteor(V t, float d) {
    meteors.push_back({ t, d });
}

void Fx::heal(V p, float r) {
    ring(p, 10, r, .6f, C(166, 230, 90, 200), 5);
}

void Fx::mend(V p) {
    for (int i = 0; i < 3; ++i) {
        add(p + V(rf(-18, 18), rf(-10, 16)), { 0, rf(-60, -30) }, .6f, 7, 3, C(197, 255, 120), C(68, 160, 60, 0), 0, 0,
            true);
    }
}

void Fx::stomp(V p, float r) {
    shake(9);
    ring(p, 20, r, .5f, C(165, 120, 85), 12, false);
    ring(p, 14, r * .9f, .6f, C(129, 148, 71), 8, false);
    for (int i = 0; i < 26; ++i) {
        V q = pol(PI2 * i / 26, 1);
        q.y *= .6f;
        add(p + q * 30.f, q * r * rf(1.2f, 2.2f) + V(0, -60), rf(.4f, .8f), 12, 6,
            rng() % 2 ? C(115, 76, 68) : C(135, 133, 124), C(61, 51, 51, 0), 260, 2);
    }
}

void Fx::build(V p) {
    for (int i = 0; i < 16; ++i) {
        add(p + V(rf(-30, 30), rf(8, 24)), { rf(-90, 90), rf(-70, -8) }, rf(.35f, .7f), 10, 20, C(235, 200, 160, 190),
            C(181, 130, 100, 0), 0, 3);
    }
}

void Fx::coins(V p, int n) {
    for (int i = 0; i < n; ++i) {
        add(p, { rf(-70, 70), rf(-230, -130) }, rf(.45f, .7f), 7, 5, C(253, 209, 121), C(222, 159, 71, 40), 620);
    }
}

void Fx::poof(V p, C c) {
    for (int i = 0; i < 9; ++i) {
        add(p, pol(rf(0, PI2), rf(20, 110)), rf(.3f, .6f), 9, 4, c, al(c, 0), -40, 3);
    }
}

void Fx::levelUp(V p) {
    light(p, 110, .4f, C(255, 230, 140));
    for (int i = 0; i < 22; ++i) {
        add(p + V(rf(-28, 28), rf(-10, 26)), { 0, rf(-190, -70) }, rf(.4f, .8f), 6, 2, C(255, 244, 190),
            C(222, 159, 71, 0), 0, 0, true);
    }
}

void Fx::leak(V g) {
    shake(7);
    ring(g, 10, 120, .6f, C(240, 92, 84), 10);
    for (int i = 0; i < 26; ++i) {
        add(g, pol(rf(0, PI2), rf(90, 300)), rf(.3f, .6f), 10, 4, C(240, 92, 84), C(120, 20, 30, 0), 120, 2);
    }
}

// ------------------------------------------------------------------ khi tai
void Fx::tracer(V a, V b) {
    const V d = b - a;
    const float l = std::max(1.f, std::hypot(d.x, d.y)), s = rf(.05f, .35f);
    // Vien dan sang la mot doan ngan o giua duong bay, khong phai mot tia laser noi hai dau.
    _beams.push_back({ a + d * s, a + d * std::min(1.f, s + 90 / l + .2f), 0, .07f, C(255, 214, 120, 235), 4, false });
    _beams.push_back({ a, b, 0, .05f, C(255, 240, 200, 70), 2, false });
}

void Fx::gunFlash(V p, V d) {
    light(p, 70, .06f, C(255, 200, 110));
    add(p + d * 4.f, d * 40.f, .06f, 14, 8, C(255, 240, 180), C(255, 160, 60, 0), 0, 0, true);
    if (rng() % 3 == 0) {
        add(p - d * 22.f, V(-d.y, d.x) * rf(40, 90) + V(0, -90), .45f, 5, 4, C(222, 159, 71), C(165, 120, 85, 60), 620);
    }
}

void Fx::chips(V p, V d) {
    for (int i = 0; i < 2; ++i) {
        add(p + V(rf(-9, 9), rf(-9, 9)), pol(ang(d) + 3.14f + rf(-.8f, .8f), rf(90, 220)), rf(.1f, .2f), 5, 2,
            C(255, 236, 170), C(235, 122, 60, 0), 260, 0, true);
    }
}

void Fx::missileTrail(V p, V d) {
    add(p - d * 12.f, d * -30.f + V(rf(-10, 10), rf(-10, 10)), rf(.45f, .8f), 7, 15, C(226, 230, 236, 170),
        C(150, 156, 170, 0), 0, 2);
    add(p - d * 12.f, d * -60.f, .1f, 9, 4, C(255, 220, 130), C(240, 110, 40, 0), 0, 0, true);
}

void Fx::launch(V p, V d, float s) {
    light(p, 90 * s, .12f, C(255, 200, 110));
    for (int i = 0; i < 5; ++i) {
        add(p, pol(ang(d) + rf(-.3f, .3f), rf(80, 220) * s), .14f, 11 * s, 4, C(255, 240, 180), C(240, 120, 40, 0), 0, 3,
            true);
    }
    for (int i = 0; i < 8; ++i) {
        add(p, pol(ang(d) + rf(-.9f, .9f), rf(30, 110) * s), rf(.5f, .95f), 9 * s, 22 * s, C(214, 210, 200, 170),
            C(150, 146, 140, 0), 0, 2.4f);
    }
}

void Fx::blast(V p, float r) {
    light(p, r * 1.7f, .14f, C(255, 180, 90));
    ring(p, r * .25f, r, .22f, C(255, 226, 160), 5);
    for (int i = 0; i < 8; ++i) {
        add(p, pol(rf(0, PI2), rf(40, r * 5)), rf(.14f, .28f), 12, 4, C(255, 236, 170), C(224, 80, 40, 0), 0, 4, true);
    }
    for (int i = 0; i < 5; ++i) {
        add(p, pol(rf(0, PI2), rf(10, 50)) + V(0, -24), rf(.4f, .7f), 9, 19, C(92, 86, 92, 180), C(61, 51, 51, 0), 0, 2);
    }
}

void Fx::echo(V p, float r) {
    light(p, r, .35f, C(255, 205, 110));
    for (int i = 0; i < 3; ++i) {
        _rings.push_back({ p, 14 + i * 5.f, r, 0.f, .4f + i * .14f, C(255, 226, 140), 6.f - i, true });
    }
}

void Fx::jam(V p, float r) {
    ring(p, 18, r, .9f, C(255, 84, 74, 120), 4);
}

void Fx::streak(V a, V b, C c) {
    const V d = b - a;
    _beams.push_back({ a, b, 0, .28f, al(c, .55f), 7, false });
    for (int i = 0; i < 14; ++i) {
        add(a + d * (i / 14.f), V(rf(-20, 20), rf(-20, 20)), .2f + i * .02f, 8, 3, c, al(c, 0), 0, 0, true);
    }
}

void Fx::wreck(V p, float s) {
    blast(p, 34 * s);
    for (int i = 0; i < 9; ++i) {
        add(p, pol(rf(-3.0f, -.14f), rf(120, 300)), rf(.45f, .8f), 8, 5, rng() % 2 ? C(72, 82, 66) : C(108, 116, 128),
            C(40, 40, 50, 80), 760);
    }
    for (int i = 0; i < 7; ++i) {
        add(p + V(rf(-16, 16), rf(-8, 8)) * s, { rf(-14, 14), rf(-70, -30) }, rf(.8f, 1.5f), 12 * s, 26 * s,
            C(44, 40, 48, 190), C(44, 40, 48, 0), 0, 1);
    }
    _decals.push_back({ p + V(0, 18), 26 * s, 6, C(28, 24, 30) });
}

void Fx::coin(V p) {
    if (_coins.size() < 24) {
        _coins.push_back({ p, 0 });
    }
}

void Fx::cross(V p) {
    _crosses.push_back({ p, .6f });
}

// Toa do HUD, khong rung theo man.
void Fx::drawCoins(RT& t) {
    for (auto& c : _coins) {
        const float k = c.t * c.t;
        ui::icon(t, I_COIN, c.from.x + (PURSE_X - c.from.x) * k,
                 c.from.y + (PURSE_Y - c.from.y) * k - std::sin(c.t * 3.1416f) * 80, 1.5f);
    }
    static sf::VertexArray va(sf::Quads);
    va.clear();
    for (auto& c : _crosses) {
        for (int s : { -1, 1 }) {
            const float a = std::min(1.f, c.t * 3);
            thick(va, c.p + V(-22, -22.f * s), c.p + V(22, 22.f * s), 14, C(12, 15, 42, sf::Uint8(255 * a)));
            thick(va, c.p + V(-20, -20.f * s), c.p + V(20, 20.f * s), 8, C(240, 92, 84, sf::Uint8(255 * a)));
        }
    }
    if (va.getVertexCount()) {
        t.draw(va);
    }
}
