// Khi tai va Doan May Cam: so lieu, cach ban cua nam tru, dan coi, min, tieng vong, ky nang cua quai may.
#include "armstowers.h"
#include "gamedata.h"
#include "mapdata.h"
#include "SoundManager.h"
#include <algorithm>
#include <cmath>
using V = sf::Vector2f;
using C = sf::Color;

namespace {
    constexpr float SHELL_H = 230;                // dinh cau vong cua dan coi
    constexpr float JAM_R = 130;                 // vung nhieu cua Xe Pha Song
    constexpr float MINE_FLY = .4f, MINE_ARMED = .8f, MINE_GAP = 46;
    constexpr float LOCK_R = 440, LOCK_T = 2.f, LOCK_EVERY = 6.f, LOCK_STUN = 4.f; // Phao Dai Xich
    constexpr int MAX_DRONES = 12;

    float len(V v) {
        return std::hypot(v.x, v.y);
    }
} // namespace

// ===================================================================== so lieu
void cgame::setupArms() {
    auto add = [&](const char* id, TowerLevelData d, int count = 0, float splash = 0, float minRange = 0) {
        d.count = count;
        d.splashRadius = splash;
        d.minRange = minRange;
        _towerBlueprints[id].push_back(d);
    };
    // clang-format off: bang so lieu, giu cot
    //                            art      cap  gia  tam  nhip  satthuong toc do
    add("GatlingTower", artTower("gatling", 1,  70, 170,  .10f,   4,    0, "", -18));
    add("GatlingTower", artTower("gatling", 2, 105, 190,  .09f,   6,    0, "", -24));
    add("GatlingTower", artTower("gatling", 3, 160, 215,  .08f,   9,    0, "", -30));
    add("MortarTower",  artTower("mortar",  1, 120, 380, 2.6f,   70,    0, "", -30), 0, 70, 140);
    add("MortarTower",  artTower("mortar",  2, 180, 400, 2.4f,  115,    0, "", -34), 0, 82, 140);
    add("MortarTower",  artTower("mortar",  3, 270, 420, 2.1f,  180,    0, "", -40), 0, 95, 140);
    add("SamTower",     artTower("sam",     1, 130, 230, 2.8f,   34,  430, "assets/new/shot_missile.png", -40), 3);
    add("SamTower",     artTower("sam",     2, 195, 255, 2.7f,   55,  460, "assets/new/shot_missile.png", -48), 4);
    add("SamTower",     artTower("sam",     3, 300, 280, 2.6f,   84,  490, "assets/new/shot_missile.png", -56), 5);
    add("MineTower",    artTower("mine",    1, 100, 150, 4.6f,   90,    0, "", -20), 3, 60);
    add("MineTower",    artTower("mine",    2, 150, 165, 4.2f,  150,    0, "", -24), 4, 64);
    add("MineTower",    artTower("mine",    3, 230, 180, 3.8f,  235,    0, "", -28), 5, 70);
    add("SpeakerTower", artTower("speaker", 1,  90, 130,    0,    0,    0, "", -44));
    add("SpeakerTower", artTower("speaker", 2, 130, 155,    0,    0,    0, "", -54));
    add("SpeakerTower", artTower("speaker", 3, 190, 180,    0,    0,    0, "", -62));

    static const FoeRow T[] = {
        { "trooper",    48, "Lính Máy",        130, 22,  22,  2, 0,  1, EnemyType::PLAIN, 18, "Súng Xoay, Cối", 0x8a9560,
          "Rô bốt bánh xích, giáp mỏng, đi thành tốp. Súng Xoay quét rất nhanh." },
        { "quad",       48, "Máy Bay Con",      80, 34,  18,  0, 0,  1, EnemyType::PLAIN, 30, "Bệ Tên Lửa, Súng Xoay", 0x7d8794,
          "Biết bay: Cối và Mìn không chạm tới. Chuông thổi nó lùi gấp đôi." },
        { "tank",       64, "Xe Tăng",         420, 11,  60, 18, 1,  2, EnemyType::PLAIN, 0, "gõ chuông rồi bắn đuôi xe", 0x6f7a4a,
          "Mũi xe dày 18 giáp, đuôi xe chỉ 1. Gõ chuông là lộ khoang máy phía sau." },
        { "apc",        64, "Xe Chở Quân",     300, 17,  40,  8, 0,  1, EnemyType::CARRIER, 0, "Trạm Mìn, gõ chuông rồi hạ", 0x77806a,
          "Nổ là đổ ra ba Lính Máy. Hạ lúc nó đang đi lùi thì cửa sau kẹt cứng, không ai ra được." },
        { "jammer",     64, "Xe Phá Sóng",     240, 16,  45,  6, 2,  1, EnemyType::JAMMER, 0, "Cối, Mưa Lửa", 0xb0554a,
          "Quái đứng cạnh nó không nghe được chuông, riêng nó thì có. Hạ nó trước, hoặc gõ cho nó quay lại." },
        { "fortress",   96, "Pháo Đài Xích",  1900,  8, 260, 20, 3, 15, EnemyType::FORTRESS, 0, "Trạm Mìn, bắn vào lưng", 0x59603f,
          "Trùm. Ngắm 2 giây rồi bắn liệt trụ có Hòa âm cao nhất. Gõ chuông lúc nó ngắm là hỏng phát bắn." },
        { "mothership", 96, "Tàu Mẹ",         1300,  9, 260,  8, 2, 15, EnemyType::MOTHERSHIP, 0, "Bệ Tên Lửa, Mưa Lửa", 0x6a7488,
          "Trùm bay. Cứ 6 giây thả hai Máy Bay Con. Đang đi lùi thì cửa khoang khép lại." },
    };
    // clang-format on
    auto& E = _availableEnemyTypes;
    for (auto& m : T) {
        E.push_back(makeFoe(m));
        EnemyType& e = E.back();
        e.machine = true;
        e.light = C(255, 150, 130, 200); // den do cua may
        e.lightR = m.frame > 64 ? 170.f : m.frame > 48 ? 110.f : 84.f;
    }
    E[foe::DRONE].flying = E.back().flying = true;
}

// ===================================================================== tru
void cgatlingtower::update(sf::Time dt, std::vector<cenemy>& e, std::vector<cbullet>& b) {
    cballistatower::update(dt, e, b);
    const float s = dt.asSeconds();
    const bool on = _currentState == ATTACKING && stun <= 0;
    spin = std::max(0.f, std::min(1.f, spin + (on ? s / SPIN_UP : -s / SPIN_DOWN)));
    turn += s * spin * 40;
    quiet = std::max(0.f, quiet - s);
}

void cgatlingtower::fireBullet(std::vector<cbullet>&, cenemy* t) {
    const V v = t->bodyCentre() - muzzle(), d = v / std::max(1.f, len(v)), me = getPosition();
    const V tip = muzzle() + d * 38.f;
    recoil = .3f;
    _gameInstance->fx.gunFlash(tip, d);
    _gameInstance->fx.tracer(tip, t->bodyCentre());
    // So sat thuong chi hien moi nua giay mot lan, neu khong chu bay kin man.
    const bool tell = quiet <= 0;
    if (tell) {
        quiet = .5f;
    }
    else {
        _gameInstance->fx.chips(t->bodyCentre(), d);
    }
    _gameInstance->damageEnemy(*t, damage(), &me, false, 1, !tell);
    _gameInstance->soundEvery("assets/new/sfx_gun.wav", 38, .16f);
}

void cmortartower::fireBullet(std::vector<cbullet>&, cenemy* t) {
    const auto& d = _currentLevelData;
    const V to = t->ahead(FLIGHT); // ngam don dau
    _gameInstance->lobShell(muzzle(), to, FLIGHT, damage(), d.splashRadius);
    _gameInstance->fx.launch(muzzle(), { to.x > muzzle().x ? .4f : -.4f, -.92f }, 1);
    _gameInstance->soundEvery("assets/new/sfx_mortar.wav", 60, .05f);
}

int csamtower::findTarget(std::vector<cenemy>& e) {
    _airOnly = true;
    int id = cbasictower::findTarget(e);
    _airOnly = false;
    return id >= 0 ? id : cbasictower::findTarget(e);
}

void csamtower::fireBullet(std::vector<cbullet>&, cenemy*) {
    left = _currentLevelData.count;
    gap = 0;
}

void csamtower::update(sf::Time dt, std::vector<cenemy>& e, std::vector<cbullet>& b) {
    cbasictower::update(dt, e, b);
    if (left <= 0 || stun > 0 || isBusy() || (gap -= dt.asSeconds()) > 0) {
        return;
    }
    // Chia loat cho nhieu con: bay truoc, roi con di xa nhat.
    std::vector<cenemy*> v;
    for (auto& q : e) {
        if (q.canHit() && len(q.getPosition() - getPosition()) <= range() * 1.15f) {
            v.push_back(&q);
        }
    }
    if (v.empty()) {
        left = 0;
        return;
    }
    std::sort(v.begin(), v.end(), [](cenemy* a, cenemy* c) {
        return a->isFlying() != c->isFlying() ? a->isFlying() : a->travelled() > c->travelled();
    });
    const size_t fly = std::count_if(v.begin(), v.end(), [](cenemy* q) { return q->isFlying(); });
    const int i = _currentLevelData.count - left;
    cenemy* t = v[i % (fly ? fly : v.size())];
    const float side = (t->getPosition().x > getPosition().x ? 1.f : -1.f), a = -1.57f + side * (.35f + .16f * (i % 3));
    const V d(std::cos(a), std::sin(a)), from = muzzle() + V((i % 3 - 1) * 9.f, 0);
    b.emplace_back(_currentLevelData.bulletTexturePath, cpoint(from), d, _currentLevelData.bulletSpeed, damage(),
                   t->getId());
    b.back().kind = cbullet::MISSILE;
    b.back().origin = getPosition();
    _gameInstance->fx.launch(from, -d, .7f);
    _gameInstance->soundEvery("assets/new/sfx_missile.wav", 42, .08f);
    --left;
    gap = .13f;
}

void cminetower::update(sf::Time dt, std::vector<cenemy>& e, std::vector<cbullet>& b) {
    cbasictower::update(dt, e, b);
    if (isBusy() || stun > 0) {
        return;
    }
    if (_gameInstance->minesOf(_id) >= _currentLevelData.count) {
        wait = _currentLevelData.fireRate; // du qua roi: chi tinh gio lam qua moi khi co qua vua no
        return;
    }
    wait = std::max(0.f, wait - dt.asSeconds() * (haste > 0 ? 1.4f : 1.f));
    if (wait <= 0 && _gameInstance->layMine(*this)) {
        wait = _currentLevelData.fireRate;
    }
}

// ===================================================================== dan coi, min, tieng vong
void cgame::soundEvery(const char* path, float volume, float gap) {
    float& last = _lastSound[path];
    if (std::abs(_time - last) >= gap) {
        last = _time;
        SoundManager::playSoundEffect(path, volume);
    }
}

void cgame::lobShell(V from, V to, float s, int dmg, float r) {
    _shells.push_back({ from, to, s, s, r, dmg });
}

int cgame::minesOf(int id) const {
    return (int)std::count_if(_mines.begin(), _mines.end(), [&](const Mine& m) { return m.owner == id; });
}

// Chon cho tren duong, trong tam, xa cac qua min khac nhat; bang nhau thi gan tram nhat.
bool cgame::layMine(const cbasictower& t) {
    const auto& path = _map->getEnemyPath();
    const V me = t.getPosition();
    V best;
    float score = -1;
    int k = 0;
    for (size_t i = 1; i < path.size(); ++i) {
        const V a = path[i - 1].toVector2f(), b = path[i].toVector2f(), d = (b - a) / std::max(1.f, len(b - a));
        for (float s = 0; s < len(b - a); s += 24, ++k) {
            const V p = a + d * s + V(-d.y, d.x) * (k % 2 ? 20.f : -20.f);
            if (len(p - me) > t.range() || p.x < 30 || p.x > 1890 || _map->zoneAt(p) == cmap::TUNNEL) {
                continue;
            }
            float near = 140;
            for (auto& m : _mines) {
                near = std::min(near, len(m.p - p));
            }
            const float v = near - len(p - me) * .05f;
            if (near >= MINE_GAP && v > score) {
                score = v;
                best = p;
            }
        }
    }
    if (score < 0) {
        return false;
    }
    _mines.push_back({ best, me + V(0, -24), t.getId(), 0 });
    return true;
}

void cgame::refillMines() {
    for (auto& t : _towers) {
        for (int n = t->getCurrentLevelData().count; t->getTypeId() == "MineTower" && n > 0 && layMine(*t); --n) {
            _mines.back().t = MINE_ARMED;
        }
    }
}

void cgame::stepArms(float dt) {
    for (auto& s : _shells) {
        const float k = 1 - s.t / s.max;
        fx.shellTrail(s.from + (s.to - s.from) * k - V(0, std::sin(k * 3.14159f) * SHELL_H));
        if ((s.t -= dt) <= 0) {
            fx.explode(s.to, s.r);
            applySplashDamage(s.to, s.r, s.dmg, -1, false, false);
            soundEvery("assets/new/sfx_boom.wav", 45, .09f);
        }
    }
    _shells.erase(std::remove_if(_shells.begin(), _shells.end(), [](const Shell& s) { return s.t <= 0; }),
                  _shells.end());
    for (auto& q : _echoes) {
        if ((q.t -= dt) <= 0) {
            fx.echo(q.p, q.r);
            soundEvery("assets/new/sfx_echo.wav", 60, .1f);
            ringBell(q.p, q.r, false);
        }
    }
    _echoes.erase(std::remove_if(_echoes.begin(), _echoes.end(), [](const Echo& q) { return q.t <= 0; }),
                  _echoes.end());
    for (size_t i = 0; i < _mines.size();) {
        Mine& m = _mines[i];
        m.t += dt;
        const auto own = std::find_if(_towers.begin(), _towers.end(),
                                      [&](auto& t) { return t->getId() == m.owner && !t->isSold(); });
        const bool hit = own != _towers.end() && m.t >= MINE_ARMED &&
                         std::any_of(_enemies.begin(), _enemies.end(), [&](const cenemy& e) {
                             return e.canHit() && !e.isFlying() && len(e.getPosition() - m.p) <= 44;
                         });
        if (!hit && own != _towers.end()) {
            ++i;
            continue;
        }
        const V p = m.p;
        _mines.erase(_mines.begin() + i);
        if (!hit) {
            continue; // tram da ban: min go theo
        }
        const float r = (*own)->getCurrentLevelData().splashRadius;
        fx.explode(p, r);
        soundEvery("assets/new/sfx_boom.wav", 55, .06f);
        for (auto& e : _enemies) {
            if (e.canHit() && !e.isFlying() && len(e.getPosition() - p) <= r) {
                // Min no duoi gam: an vao phia giap mong hon.
                const float side = e.armourAt(cenemy::FRONT) <= e.armourAt(cenemy::BACK) ? 20.f : -20.f;
                const V from = e.getPosition() + e.heading() * side;
                damageEnemy(e, (*own)->damage(), &from);
            }
        }
    }
}

// Ten lua mat muc tieu thi doi sang con gan nhat, uu tien quai bay.
void cgame::retarget(cbullet& b) {
    const cenemy* best = nullptr;
    float d0 = 0;
    for (auto& e : _enemies) {
        if (!e.canHit()) {
            continue;
        }
        if (e.getId() == b.getTargetId()) {
            return;
        }
        const float d = len(e.getPosition() - b.getPosition()) + (e.isFlying() ? 0 : 200);
        if (d < 620 && (!best || d < d0)) {
            best = &e;
            d0 = d;
        }
    }
    if (best) {
        b.setTarget(best->getId());
    }
    else {
        fx.blast(b.getPosition(), 24); // het muc tieu: tu huy
        b.setActive(false);
    }
}

// ===================================================================== quai may
bool cgame::jammed(const cenemy& e) const {
    return e.getKind() != EnemyType::JAMMER && std::any_of(_enemies.begin(), _enemies.end(), [&](const cenemy& q) {
        return q.getKind() == EnemyType::JAMMER && q.isAlive() && !q.isReversed() &&
               len(q.getPosition() - e.getPosition()) <= JAM_R;
    });
}

void cgame::machineSkill(cenemy& e, float dt) {
    if (!e.isAlive()) {
        return;
    }
    const V b = e.bodyCentre();
    if (e.getKind() == EnemyType::JAMMER && !e.isReversed() && (e.skill += dt) > 1.1f) {
        e.skill = 0;
        fx.jam(e.getPosition(), JAM_R);
    }
    else if (e.getKind() == EnemyType::MOTHERSHIP && !e.isReversed() && (e.skill += dt) > 6) {
        e.skill = 0;
        int n = 0;
        for (auto& q : _enemies) {
            n += q.isAlive() && q.getTypeIndex() == foe::DRONE;
        }
        if (n < MAX_DRONES) {
            for (int i = 0; i < 2; ++i) {
                _pendingSpawns.push_back({ foe::DRONE, std::max(1.f, e.travelled() + 30 + i * 44), .9f });
            }
            fx.poof(b + V(0, 20), C(188, 200, 216, 200));
            soundEvery("assets/new/sfx_missile.wav", 40, .2f);
        }
    }
    else if (e.getKind() == EnemyType::FORTRESS) {
        auto find = [&]() -> cbasictower* {
            for (auto& t : _towers) {
                if (t->getId() == e.aimTower && !t->isSold()) {
                    return t.get();
                }
            }
            return nullptr;
        };
        if (e.aimT > 0) {
            cbasictower* t = find();
            if (e.isReversed() || !t) {
                if (t) {
                    say({ b.x, e.barY() - 22 }, "mất mục tiêu", ui::GREEN, 40, I_TARGET);
                }
                e.aimT = 0;
            }
            else if ((e.aimT -= dt) <= 0) {
                t->stun = LOCK_STUN;
                fx.tracer(b, t->muzzle());
                fx.explode(t->getPosition(), 64);
                fx.launch(b, (t->muzzle() - b) / std::max(1.f, len(t->muzzle() - b)), 1.6f);
                SoundManager::playSoundEffect("assets/new/sfx_boom.wav", 80);
            }
        }
        else if (!e.isReversed() && !e.hidden && (e.skill += dt) > LOCK_EVERY) {
            float best = 0;
            e.aimTower = -1;
            for (auto& t : _towers) {
                const float d = len(t->getPosition() - e.getPosition());
                if (d <= LOCK_R && !t->isBusy() && t->stun <= 0 && t->harm * 1000 - d * .1f > best) {
                    best = t->harm * 1000 - d * .1f;
                    e.aimTower = t->getId();
                }
            }
            if (e.aimTower >= 0) {
                e.skill = 0;
                e.aimT = LOCK_T;
                SoundManager::playSoundEffect("assets/new/sfx_lock.wav", 60);
            }
        }
    }
}

void cgame::onMachineKilled(cenemy& e) {
    if (!_availableEnemyTypes[e.getTypeIndex()].machine) {
        return;
    }
    const V b = e.bodyCentre();
    fx.wreck(b, e.hitRadius() / 22);
    soundEvery("assets/new/sfx_blast.wav", 50, .07f);
    if (e.getKind() != EnemyType::CARRIER) {
        return;
    }
    if (e.isReversed()) {
        say(b + V(0, -70), "kẹt cửa sau", ui::GREEN, 32, I_LOCK);
        return;
    }
    for (int k = -1; k < 2; ++k) {
        _pendingSpawns.push_back({ foe::TROOPER, std::max(1.f, e.travelled() + k * 34), .8f });
    }
}

// ===================================================================== ve
void cgame::renderArms(sf::RenderTarget& t, bool ground) {
    auto arc = [](V a, V b, float k, float h) { return a + (b - a) * k - V(0, std::sin(k * 3.14159f) * h); };
    for (auto& m : _mines) {
        const bool fly = m.t < MINE_FLY;
        if (fly == ground) {
            continue;
        }
        const V p = fly ? arc(m.from, m.p, m.t / MINE_FLY, 60) : m.p;
        const bool lit = m.t >= MINE_ARMED && std::fmod(_time + m.p.x * .01f, 1.f) < .3f;
        ui::sprite(t, "assets/new/mine.png", { lit ? 32 : 0, 0, 32, 24 }, p.x, p.y, 1);
    }
    for (auto& s : _shells) {
        const float k = 1 - s.t / s.max;
        const V g = s.from + V(0, 40) + (s.to - s.from - V(0, 40)) * k;
        if (ground) {
            ui::sprite(t, "assets/new/shot_shell.png", { 0, 0, 16, 16 }, g.x, g.y, 1, C(12, 15, 42, 110));
            // Vong diem roi thu nho dan: nguoi choi thay truoc cho no.
            const float r = s.r * (1.25f - .45f * k);
            for (int i = 0; i < 14; ++i) {
                const float a = 6.28318f * i / 14 + _time * 2;
                ui::rect(t, { s.to.x + std::cos(a) * r - 3, s.to.y + std::sin(a) * r * .62f - 3, 6, 6 },
                         C(255, 120, 80, sf::Uint8(90 + 120 * k)));
            }
        }
        else {
            const V p = arc(s.from, s.to, k, SHELL_H), q = arc(s.from, s.to, std::min(1.f, k + .02f), SHELL_H);
            ui::sprite(t, "assets/new/shot_shell.png", { 0, 0, 16, 16 }, p.x, p.y, 1, C::White,
                       std::atan2(q.y - p.y, q.x - p.x) * 57.2958f);
        }
    }
}

// Tia ngam cua Phao Dai Xich va vong khoa quanh tru no nham.
void cgame::overlayArms(sf::RenderTarget& t) {
    for (auto& e : _enemies) {
        if (e.aimT <= 0 || !e.isAlive()) {
            continue;
        }
        for (auto& q : _towers) {
            if (q->getId() != e.aimTower) {
                continue;
            }
            const V a = e.bodyCentre(), b = q->getPosition() + V(0, -20), d = b - a;
            const float l = std::max(1.f, len(d)), k = e.aimT / LOCK_T, r = 34 + 46 * k;
            for (float s = std::fmod(_time * 160, 20.f); s < l; s += 20) {
                ui::rect(t, { a.x + d.x * s / l - 3, a.y + d.y * s / l - 3, 7, 7 }, C(255, 70, 60, 220));
            }
            for (int i = 0; i < 4; ++i) {
                const float sx = i % 2 ? 1.f : -1.f, sy = i / 2 ? 1.f : -1.f;
                ui::rect(t, { b.x + sx * r - (sx > 0 ? 22 : 0), b.y + sy * r - 3, 22, 6 }, ui::RED);
                ui::rect(t, { b.x + sx * r - 3, b.y + sy * r - (sy > 0 ? 22 : 0), 6, 22 }, ui::RED);
            }
        }
    }
}
