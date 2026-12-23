#pragma once
// Hieu ung: hat, vong song, tia set, vet chay, rung, den. Khong dung anh ngoai tru dia sang tu sinh.
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <vector>

struct Harness;

class Fx {
public:
    using V = sf::Vector2f;
    using C = sf::Color;
    using RT = sf::RenderTarget;

    enum Weather { CLEAR, LEAVES, SNOW, RAIN, DUST };

    struct Light {
        V p;
        float r;
        C c;
    };

    void update(float dt);
    void clear();
    void ground(RT& t); // duoi chan
    void draw(RT& t);   // tren quai
    void glow(RT& t);   // phat sang, sau lop toi
    void addLights(std::vector<Light>& out) const;
    V shakeOffset() const;

    void shake(float px) {
        if (!calm) {
            _shake = std::max(_shake, px);
        }
    }

    bool calm = false;
    Weather weather = CLEAR;
    float flash = 0;
    C flashColor;
    // ---- cong thuc cho tung su kien
    void arrowTrail(V p, V dir);
    void arrowHit(V p, V dir);
    void muzzle(V p, V dir);
    void shellTrail(V p);
    void explode(V p, float r);
    void iceTrail(V p);
    void iceHit(V p, float r);
    void zap(V a, V b, bool thick);
    void zapHit(V p);
    void boltTrail(V a, V b);
    void splinters(V p, V dir);
    void backHit(V p, V dir);
    void blocked(V p, V dir);
    void bell(V p, float r);
    void hum(V p, float r);
    void meteor(V target, float delay);
    void heal(V p, float r);
    void mend(V p);
    void stomp(V p, float r);
    void build(V p);
    void coins(V p, int n);
    void poof(V p, C c);
    void levelUp(V p);
    void leak(V gate);
    void coin(V from);
    void cross(V p);
    void drawCoins(RT& t);
    // ---- khi tai
    void tracer(V a, V b);                // vet dan sung xoay, tu nong sung toi dich
    void gunFlash(V p, V dir);            // lua dau nong, vo dan vang ra
    void chips(V p, V dir);               // dan nho trung vo thep
    void missileTrail(V p, V dir);        // khoi trang
    void launch(V p, V dir, float s);     // phut khoi: ong coi, ong phong
    void blast(V p, float r);             // no nho, gon hon explode()
    void echo(V p, float r);              // tieng vong cua loa
    void jam(V p, float r);               // song nhieu do
    void streak(V a, V b, C c);           // vet chi duong tu nut ky nang toi cho roi
    void wreck(V p, float s);             // may vo: lua, khoi den, manh thep

    int coinsArrived() {
        const int n = _arrived;
        _arrived = 0;
        return n;
    }

    static constexpr float PURSE_X = 262, PURSE_Y = 56; // o vang tren HUD, noi dong xu bay ve

    struct Meteor {
        V p;
        float t;
    };

    std::vector<Meteor> meteors;
    static void drawLight(RT& t, V p, float r, C c, const sf::RenderStates& st);

    size_t count() const { return _ps.size(); }

    // Vet dan, duoi lua ra hat 60 lan moi giay tran, khong theo tan so man hinh. Moi buoc cap nhat nhieu nhat mot lan.
    static bool tick(float& acc, float dt) {
        acc = std::min(acc + dt, 2 / 60.f);
        if (acc < 1 / 60.f - 1e-4f) {
            return false;
        }
        acc -= 1 / 60.f;
        return true;
    }

private:
    friend struct Harness;

    struct P {
        V p, v;
        float life, max, s0, s1;
        C a, b;
        float g, drag;
        bool glow;
    };

    struct Ring {
        V p;
        float r0, r1, t, max;
        C c;
        float w;
        bool top;
    };

    struct Beam {
        V a, b;
        float t, max;
        C c;
        float w;
        bool jag;
    };

    struct Decal {
        V p;
        float r, t;
        C c;
    };

    struct Flash {
        V p;
        float r, t, max;
        C c;
    };

    struct Bell {
        V p;
        float t;
    };

    struct Coin {
        V from;
        float t;
    };

    struct Cross {
        V p;
        float t;
    };

    std::vector<Coin> _coins;
    std::vector<Cross> _crosses;
    int _arrived = 0;
    std::vector<P> _ps;
    std::vector<Ring> _rings;
    std::vector<Beam> _beams;
    std::vector<Decal> _decals;
    std::vector<Flash> _flashes;
    std::vector<Bell> _bells;
    float _shake = 0, _t = 0, _amb = 0, _puff = 0;
    void add(V p, V v, float life, float s0, float s1, C a, C b, float g = 0, float drag = 0, bool glow = false);

    void ring(V p, float r0, float r1, float d, C c, float w, bool top = true) {
        _rings.push_back({ p, r0, r1, 0, d, c, w, top });
    }

    void light(V p, float r, float d, C c) { _flashes.push_back({ p, r, 0, d, c }); }

    void quads(RT& t, bool glow);
};
