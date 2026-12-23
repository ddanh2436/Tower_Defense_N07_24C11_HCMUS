// Quai hoang da (map 9, 10) va luat cua cac vung tren duong: ham, vung lun, khe dung nham.
#include "gamedata.h"
#include "mapdata.h"
#include "SoundManager.h"
#include <algorithm>
#include <cmath>
using V = sf::Vector2f;
using C = sf::Color;

namespace {
    constexpr float LAVA_CYCLE = 16, LAVA_WARN = 10, LAVA_BURN = 13; // im, sang dan, phun (giay trong chu ky)
    constexpr float TOAD_PUFF = 6.5f, TOAD_SPIT = 8;                 // Coc Chua: phong co, phun con
    constexpr float SHELL_IN = 9, SHELL_OUT = 12;                    // Rua: rut vao mai, chui ra
    constexpr float FLIPPED = 3;                                     // Rua lat ngua, tinh bang skill am
} // namespace

void cgame::setupWild() {
    // clang-format off: bang so lieu, giu cot
    static const FoeRow T[] = {
        { "croc",     48, "Cá Sấu Rêu",    300, 15,  42, 12,  2,  2, EnemyType::LURKER, 12, "gõ chuông, Pháo", 0x44702d,
          "Vào vũng bùn thì lặn, trụ không bắn được. Gõ chuông là nó nổi lên và mắc kẹt trong bùn." },
        { "leech",    48, "Đỉa Bùn",       150, 19,  22,  2,  2,  1, EnemyType::SPLITTER, 18, "Pháo, Cột Sét", 0x8a4a58,
          "Chết thì tách thành hai Đỉa Con." },
        { "leechlet", 48, "Đỉa Con",        55, 27,   6,  0,  0,  1, EnemyType::PLAIN, 20, "Pháo, Cột Băng", 0xa06068,
          "Nhỏ và nhanh, đi thành cặp. Nổ lan dọn gọn." },
        { "toad",     96, "Cóc Chúa",     1600,  9, 230,  9,  5, 15, EnemyType::SPAWNER, 0, "Nỏ Xuyên, gõ lúc phồng cổ", 0x819447,
          "Trùm. Phồng cổ rồi phun hai Đỉa Con. Gõ chuông lúc nó phồng là nó nuốt ngược." },
        { "lizard",   48, "Thằn Lằn Than", 170, 30,  30,  3,  0,  1, EnemyType::LAVAPROOF, 18, "Cung, Cột Băng", 0xb55945,
          "Chạy nhanh, không sợ dung nham, Mưa Lửa chỉ trúng một nửa. Làm chậm nó." },
        { "crab",     48, "Cua Dung Nham", 340, 12,  45, 14, 14,  2, EnemyType::CRUST, 12, "kéo qua khe lửa, Mưa Lửa", 0xb22d2d,
          "Mai dày cả hai phía. Bị dung nham đốt thì mai nứt 6 giây: giáp còn 2." },
        { "turtle",   96, "Rùa Núi Lửa",  2000,  8, 260,  5, 16, 15, EnemyType::TURTLE, 0, "bắn mặt trước, gõ lúc rút mai", 0x636663,
          "Trùm. Thỉnh thoảng rút vào mai, giáp 18 mọi phía. Gõ đúng lúc đó là nó lật ngửa, mất hết giáp." },
    };
    // clang-format on
    for (auto& r : T) {
        _availableEnemyTypes.push_back(makeFoe(r));
    }
    _availableEnemyTypes[foe::LEECH].child = foe::LEECHLET;
    _availableEnemyTypes[foe::LEECH].childK = 1;
}

// Dong ho khe dung nham chi chay trong dot; het dot giua luc sang hoac phun thi chay not cho tat, khong dung hinh.
// Dot theo nhip 1/4 giay vi sat thuong la so nguyen.
bool cgame::stepLava(float dt) {
    if ((!_waveInProgress && _lavaT < LAVA_WARN) || std::none_of(_map->zones.begin(), _map->zones.end(),
                                         [](const cmap::Zone& z) { return z.kind == cmap::LAVA; })) {
        return false;
    }
    const float was = _lavaT;
    _lavaT = std::fmod(_lavaT + dt, LAVA_CYCLE);
    if (was < LAVA_BURN && _lavaT >= LAVA_BURN) {
        SoundManager::playSoundEffect("assets/new/sfx_boom.wav", 45);
    }
    return _lavaT >= LAVA_BURN && int(_lavaT * 4) != int(was * 4);
}

void cgame::kindleLava(V p, float r) {
    for (auto& z : _map->zones) {
        const V q(std::max(z.r.left, std::min(z.r.left + z.r.width, p.x)),
                  std::max(z.r.top, std::min(z.r.top + z.r.height, p.y)));
        if (z.kind == cmap::LAVA && _lavaT < LAVA_BURN && std::hypot(q.x - p.x, q.y - p.y) <= r) {
            _lavaT = LAVA_BURN;
            say({ p.x, p.y - 60 }, "khe phun trào", C(255, 180, 100), 40, I_LAVA);
        }
    }
}

// Mot cho duy nhat dat hidden, drag, armourNow cua quai.
void cgame::zoneAndSkill(cenemy& e, float dt, bool burn) {
    const int kind = e.getKind(), zone = e.isFlying() ? -1 : _map->zoneAt(e.getPosition());
    const bool back = e.isReversed();
    e.hidden = zone == cmap::TUNNEL || (zone == cmap::MUD && kind == EnemyType::LURKER && !back);
    e.drag = zone != cmap::MUD ? 1.f : back ? 0.f : .75f; // di lui trong bun thi ket tai cho
    e.armourNow = -1;
    if (!e.isAlive()) {
        return;
    }
    if (kind == EnemyType::SPAWNER) {
        if (back) {
            if (e.skill >= TOAD_PUFF) {
                e.skill = 0;
                say({ e.getPosition().x, e.barY() - 22 }, "nuốt ngược", ui::GREEN, 40);
            }
        }
        else if ((e.skill += dt) >= TOAD_SPIT) {
            e.skill = 0;
            for (int k = 0; k < 2; ++k) {
                _pendingSpawns.push_back({ foe::LEECHLET, std::max(1.f, e.travelled() + 40 + k * 40), 1.f });
            }
            fx.poof(e.bodyCentre(), C(129, 148, 71, 220));
        }
        else if (e.skill >= TOAD_PUFF) {
            e.drag = 0;
        }
    }
    else if (kind == EnemyType::TURTLE) {
        if (back && e.skill >= SHELL_IN) {
            e.skill = -FLIPPED;
            say({ e.getPosition().x, e.barY() - 22 }, "lật ngửa", ui::YELLOW, 44);
        }
        if ((e.skill += dt) >= SHELL_OUT) {
            e.skill = 0;
        }
        if (e.skill < 0 || e.skill >= SHELL_IN) {
            e.drag = 0;
            e.armourNow = e.skill < 0 ? 0 : 18;
        }
    }
    else if (kind == EnemyType::CRUST && e.skill > 0) { // skill = so giay mai con nut
        e.skill -= dt;
        e.armourNow = 2;
    }
    if (burn && zone == cmap::LAVA && kind != EnemyType::LAVAPROOF) {
        if (kind == EnemyType::CRUST) {
            e.skill = 6;
        }
        const float k = _availableEnemyTypes[e.getTypeIndex()].boss ? .005f : .03f;
        damageEnemy(e, std::max(1, int(e.getMaxHealth() * k)), nullptr, true);
    }
}

// ===================================================================== ve
// Ve tren nen, duoi chan quai: bot khi bun; khe lua sang dan, roi vien do va lua phun.
void cgame::renderZones(sf::RenderTarget& t) {
    const bool warn = _lavaT >= LAVA_WARN && _lavaT < LAVA_BURN, hot = _lavaT >= LAVA_BURN;
    int k = 0;
    for (auto& z : _map->zones) {
        const V c(z.r.left + z.r.width / 2, z.r.top + z.r.height / 2);
        ++k;
        if (z.kind == cmap::MUD) {
            for (int i = 0; i < 9; ++i) {
                const float a = std::fmod(_time * .4f + i * .29f + k * .37f, 1.f), r = 3 + a * 8;
                const V p = c + V(std::sin(i * 2.4f + k) * z.r.width * .4f, std::cos(i * 4.1f + k) * z.r.height * .42f);
                sf::CircleShape b(r, 8);
                b.setOrigin(r, r);
                b.setPosition(p);
                b.setFillColor(C::Transparent);
                b.setOutlineThickness(2);
                b.setOutlineColor(C(222, 206, 150, sf::Uint8(200 * (1 - a))));
                t.draw(b);
            }
        }
        if (z.kind != cmap::LAVA) {
            continue;
        }
        const float pulse = .5f + .5f * std::sin(_time * (warn ? 14 : 3)),
                    glow = hot ? 1 : warn ? .35f + .5f * pulse : .12f + .08f * pulse;
        const int n = std::max(1, int(z.r.height / 110));
        for (int i = 0; i < n; ++i) {
            Fx::drawLight(t, { c.x, z.r.top + (i + .5f) * z.r.height / n }, hot ? 150.f : 110.f,
                          C(255, 120, 30, sf::Uint8(150 * glow)), sf::BlendAdd);
        }
        if (warn || hot) { // vien dut quang doan duong se chay
            const C col = hot ? C(255, 226, 130) : C(255, 140, 60, sf::Uint8(110 + 145 * pulse));
            for (float x = 0; x < z.r.width; x += 24) {
                ui::rect(t, { z.r.left + x, z.r.top - 3, 14, 6 }, col);
                ui::rect(t, { z.r.left + x, z.r.top + z.r.height - 3, 14, 6 }, col);
            }
            for (float y = 0; y < z.r.height; y += 24) {
                ui::rect(t, { z.r.left - 3, z.r.top + y, 6, 14 }, col);
                ui::rect(t, { z.r.left + z.r.width - 3, z.r.top + y, 6, 14 }, col);
            }
        }
        for (int i = 0; hot && i < 34; ++i) {
            const float a = std::fmod(_time * 1.7f + i * .173f, 1.f), s = 16 * (1 - a) + 3;
            const V p = c + V(std::sin(i * 12.9f) * z.r.width * .42f, std::cos(i * 7.3f) * z.r.height * .48f - a * 56);
            ui::rect(t, { p.x - s / 2, p.y - s / 2, s, s },
                     a < .35f ? C(255, 238, 160) : a < .7f ? C(235, 130, 50) : C(178, 45, 45, 200));
        }
    }
}

// Re chuot vao vung: nhac lai luat, o nua man hinh khong co con tro. Vuong chu dang bay thi sang nua kia, vuong ca hai
// thi an. Da hien thi dung yen: chu moi tu ne _zoneBox (xem say), chi nhan ra chieu moi day duoc o di.
void cgame::hudZone(sf::RenderTarget& t) {
    const MapDef& d = mapDef(_currentMapId);
    const sf::FloatRect was = _zoneBox;
    _zoneBox = {};
    if (!d.rule || !_placing.empty() || _selected || _map->zoneAt(_in.m) < 0 || overHud(_in.m)) {
        return;
    }
    const float h = 96 + 32.f * ui::wrap(d.ruleTip, 30, 672).size();
    const bool low = was.width ? was.top > 182 : _in.m.y < 540;
    for (bool side : { low, !low }) {
        const sf::FloatRect r(560, side ? 880 - h : 182, 800, h);
        if (!r.contains(_in.m) && std::none_of(_floats.begin(), _floats.end(),
                                               [&](const FloatingText& f) { return f.path().intersects(r); })) {
            _zoneBox = r;
            break;
        }
    }
    if (!_zoneBox.width) {
        return;
    }
    const float y = _zoneBox.top;
    ui::panel(t, _zoneBox);
    ui::icon(t, d.ruleIcon, 608, y + 46, 2);
    ui::text(t, d.rule, 648, y + 46, 40, ui::YELLOW);
    ui::para(t, d.ruleTip, 648, y + 72, 30, 672, ui::CREAM);
}
