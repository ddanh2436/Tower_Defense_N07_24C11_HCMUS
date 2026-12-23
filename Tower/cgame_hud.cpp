// HUD trong tran. Ve kieu tuc thi: _hud giu cac vung chan click xuong ban do.
#include "cgame.h"
#include "mapdata.h"
#include "SoundManager.h"
#include <algorithm>
#include <cmath>
using namespace ui;
using C = sf::Color;
using F = sf::FloatRect;
static const char* AIMS[] = { "Đầu", "Cuối", "Khỏe", "Gần" };

void cgame::enemyIcon(sf::RenderTarget& t, int type, float cx, float cy, float box) {
    const EnemyType& e = _availableEnemyTypes[type];
    const int f = e.frameSize.x;
    sprite(t, e.texturePaths.at(WALKING).at(SIDE), { 0, 0, f, f }, cx, cy,
           std::max(1.f, std::floor(box / (f > 64 ? 80 : f > 48 ? 50 : 34))));
}

// Cat sat vien sprite de icon quai o moi co khung deu to bang nhau.
static sf::IntRect tight(const std::string& p, int f) {
    static std::map<std::string, sf::IntRect> memo;
    auto it = memo.find(p);
    if (it != memo.end()) {
        return it->second;
    }
    const sf::Image im = tex(p).copyToImage();
    int a = f, b = f, c = 0, d = 0;
    for (int y = 0; y < f && y < (int)im.getSize().y; ++y) {
        for (int x = 0; x < f && x < (int)im.getSize().x; ++x) {
            if (im.getPixel(x, y).a > 40) {
                a = std::min(a, x);
                b = std::min(b, y);
                c = std::max(c, x);
                d = std::max(d, y);
            }
        }
    }
    return memo[p] = c < a ? sf::IntRect(0, 0, f, f) : sf::IntRect(a, b, c - a + 1, d - b + 1);
}

// Ban sprite da xoa quang dat.
void cgame::towerIcon(sf::RenderTarget& t, const std::string& id, int level, float cx, float cy, float scale, C c) {
    const auto& d = _towerBlueprints.at(id)[level - 1];
    sf::Sprite s(getTexture(d.idle_texturePath + "!"), { 0, d.frameSize.y - 78, 70, 78 });
    s.setOrigin(35, 39);
    s.setScale(scale, scale);
    s.setPosition(std::round(cx), std::round(cy));
    s.setColor(c);
    t.draw(s);
    if (const char* head = towerInfo(id).head) {
        sprite(t, head + std::to_string(level) + ".png", { 0, 0, 72, 72 }, cx + 4 * scale, cy + (8 + d.muzzleY) * scale,
               scale, c, -20);
    }
}

// Bang "Dot N" chay ngang luc bat dau dot.
void cgame::hudBanner(sf::RenderTarget& t) {
    const float k = std::min(1.f, std::min((2.2f - _bannerT) * 5, _bannerT * 3));
    const std::string s = "Đợt " + std::to_string(_currentWave);
    const C a(255, 255, 255, sf::Uint8(255 * k));
    rect(t, { 0, 300, 1920, 112 * k }, C(12, 15, 42, 170));
    rect(t, { 0, 300, 1920, 4 }, C(222, 159, 71, a.a));
    rect(t, { 0, 300 + 112 * k, 1920, 4 }, C(222, 159, 71, a.a));
    if (k > .6f) {
        text(t, s, 960, 356, 96, C(253, 209, 121, a.a), M);
        icon(t, I_BELL, 960 - ui::width(s, 96) / 2 - 60, 356, 3, a);
        icon(t, I_BELL, 960 + ui::width(s, 96) / 2 + 60, 356, 3, a);
    }
}

// Loi bao "Thieu vang", "Khong xay duoc"... canh con tro.
void cgame::hudDeny(sf::RenderTarget& t) {
    const float ww = ui::width(_deny, 44) + 128,
                x = std::max(16.f, std::min(1904 - ww, _denyP.x - ww / 2)) +
                    (_denyT > 1.3f ? std::sin(_denyT * 70) * 8 : 0),
                y = _denyP.y > 850 ? 556.f : std::max(150.f, std::min(820.f, _denyP.y - 40));
    panel(t, { x, y, ww, 80 }, C(94, 30, 40), RED);
    icon(t, _deny.rfind("Thiếu", 0) == 0 && _deny.find("Âm") == std::string::npos ? I_COIN : I_LOCK, x + 48, y + 39,
         1.5f);
    text(t, _deny, x + 82, y + 39, 44, WHITE);
}

void cgame::renderHud(sf::RenderWindow& w) {
    _hud.clear();
    _toastBox = {};
    // Vien do khi quai lot cong: ve duoi HUD de so mang van doc duoc. Che do diu chi con mot vien manh.
    if (_leakT > 0) {
        for (int i = 0; i < (fx.calm ? 1 : 4); ++i) {
            const C c(226, 44, 44, sf::Uint8((fx.calm ? 80 : 40) * std::min(1.f, _leakT / .5f)));
            const float d = 8.f * (i + 1);
            rect(w, { 0, 0, 1920, d }, c);
            rect(w, { 0, 1080 - d, 1920, d }, c);
            rect(w, { 0, d, d, 1080 - 2 * d }, c);
            rect(w, { 1920 - d, d, d, 1080 - 2 * d }, c);
        }
    }
    hudTower(w);
    hudSpells(w);
    hudTowerBar(w);
    hudCallWave(w);
    hudToast(w);
    hudStats(w);
    hudSpeed(w);
    hudWave(w);
    if (_bannerT > 0 && _currentWave > 0) {
        hudBanner(w);
    }
    if (!_instructionsDismissed && _currentWave == 0) {
        mapDef(_currentMapId).rule ? hudBrief(w) : hudHelp(w);
    }
    if (!_eventChoices.empty()) {
        hudEvent(w);
    }
    else if (_instructionsDismissed) {
        hudZone(w);
    }
    if (_denyT > 0) {
        hudDeny(w);
    }
}

// Goc trai: mang, vang, dot.
void cgame::hudStats(sf::RenderTarget& t) {
    const float hs = _heartShake > 0 ? std::sin(_heartShake * 70) * 7 : 0,
                gs = _goldShake > 0 ? std::sin(_goldShake * 70) * 8 : 0;
    const F box(16, 16, 428, _mode == HARD ? 164.f : 136.f); // van trong vung khong xay duoc (canBuildAt)
    _hud.push_back(box);
    panel(t, box, _goldShake > 0 ? C(70, 28, 50) : NAVY, _goldShake > 0 || _leakT > 0 ? RED : GOLD);
    icon(t, I_HEART, 58 + hs, 56, 2);
    const float lr = _maxLives ? float(_lives) / _maxLives : 0;
    const float lw = text(t, std::to_string(_lives), 90 + hs, 56, 48, lr > .5f ? WHITE : lr > .25f ? YELLOW : RED);
    text(t, "/" + std::to_string(_maxLives), 92 + lw + hs, 58, 32, DIM);
    icon(t, I_COIN, Fx::PURSE_X + gs, Fx::PURSE_Y, _goldBump > 0 ? 2.5f : 2.f);
    text(t, std::to_string(_money), 294 + gs, 56, _goldBump > 0 ? 54 : 48, _goldShake > 0 ? RED : YELLOW);
    rect(t, { 36, 88, 388, 2 }, C(108, 129, 161, 90));
    icon(t, I_SKULL, 58, 119, 1.5f);
    const float ww = text(t,
                          "Đợt " + (_currentWave ? std::to_string(_currentWave) : std::string("-")) +
                              (_mode == ENDLESS ? "" : "/" + std::to_string(_totalWaves)),
                          90, 119, 40, CYAN);
    if (_mode == ENDLESS) {
        icon(t, I_INFINITY, 90 + ww + 28, 119, 1.5f);
    }
    if (_mode == HARD) {
        icon(t, I_CROWN, 58, 152, 1);
        text(t, "Thử thách, gọi đợt sớm vàng ×2", 90, 152, 26, YELLOW);
    }
    if (_waveInProgress) {
        int n = _enemiesPerWave - _enemiesSpawnedThisWave;
        for (auto& e : _enemies) {
            n += e.isAlive();
        }
        text(t, "còn " + std::to_string(n), 420, 119, 32, DIM, R);
    }
}

// Tam dung, toc do, xep doc. Chua goc phai tren cho thap chuong cua ban do.
void cgame::hudSpeed(sf::RenderTarget& t) {
    _hud.push_back({ 1648, 16, 72, 150 });
    if (button(t, _in, { 1648, 94, 72, 72 }, "", I_NONE, NORMAL, true, _speedStep > 0)) {
        cycleSpeed();
    }
    icon(t, I_FF, 1684, 119, 1.5f);
    text(t, "x" + std::to_string(_speedStep + 1), 1684, 143, 28, _speedStep ? YELLOW : WHITE, M);
    if (button(t, _in, { 1648, 16, 72, 72 }, "", I_PAUSE)) {
        setPaused(true);
        SoundManager::playSoundEffect("assets/menu_click.ogg");
    }
}

// Hop chu thich mot loai quai duoi bang dot: mau, giap, cach khac che.
void cgame::hudWaveTip(sf::RenderTarget& t, const EnemyType& e, int wave, float centre) {
    const int back = e.armourBack < 0 ? e.armour / 2 : e.armourBack;
    F r(std::max(16.f, std::min(1440.f, centre - 232)), leadBoss() ? 178 : 152, 464,
        166 + 30.f * wrap(e.tip, 28, 412).size());
    // Bang tru dang mo: dung canh no, ben nao gan o quai hon va con cho.
    if (_selected && r.intersects(towerPanel())) {
        const F p = towerPanel();
        const float left = p.left - 12 - r.width, right = p.left + p.width + 12;
        r.left = left < 16 || (right + r.width < 1904 && centre > p.left + p.width / 2) ? right : left;
    }
    panel(t, r);
    float y = r.top + 46;
    text(t, e.name, r.left + 26, y, 44, YELLOW);
    y += 42;
    float q = r.left + 26;
    auto st = [&](int ic, const std::string& s) {
        icon(t, ic, q + 14, y, 1.2f);
        q += 34 + text(t, s, q + 34, y, 32) + 22;
    };
    st(I_HEART, std::to_string(int(e.health * hpScale(wave))));
    st(I_SHIELD, std::to_string(e.armour));
    st(I_DAGGER, std::to_string(back) + " lưng");
    if (e.flying) {
        st(I_WING, "bay");
    }
    para(t, e.tip, r.left + 26, y + 22, 28, 412, CREAM);
    text(t, "Thử: " + e.counter, r.left + 26, r.top + r.height - 30, 30, GREEN);
}

// Bang dot: dot ke luc nghi, so con lai trong dot; re chuot xem cach khac che.
void cgame::hudWave(sf::RenderTarget& t) {
    const auto v = waveSummary();
    const int wave = _waveInProgress ? _currentWave : _pendingWaveNumber;
    if (v.empty() || wave < 1) {
        return;
    }
    const float head = 214, cell = std::min(132.f, (1172 - head - 24) / v.size()), W = head + cell * v.size() + 24,
                x = std::max(460.f, std::min(1632 - W, 960 - W / 2));
    int hov = -1;
    // Trum dang di: them mot dong mau o day bang. Bang van nam gon trong vung khong xay tru (canBuildAt).
    const cenemy* boss = leadBoss();
    hudPanel(t, { x, 16, W, boss ? 150.f : 124.f });
    if (boss) {
        const std::string hp = std::to_string(int(boss->getHealth()));
        const float l = x + 64 + text(t, boss->getName(), x + 54, 140, 28, CREAM), r = x + W - 26;
        icon(t, I_SKULL, x + 36, 140, 1);
        text(t, hp, r, 140, 28, WHITE, R);
        bar(t, { l, 132, r - ui::width(hp, 28) - 10 - l, 16 }, boss->getHealth() / boss->getMaxHealth(), RED);
    }
    text(t, _waveInProgress ? "ĐANG ĐÁNH" : "SẮP TỚI", x + 26, 50, 28, _waveInProgress ? CREAM : GREEN);
    text(t, "Đợt " + std::to_string(wave), x + 26, 82, 42, YELLOW);
    if (_event != EV_NONE) {
        icon(t, EVENTS[_event].icon, x + 38, 114, 1);
        text(t, EVENTS[_event].name, x + 56, 114, 28, C(255, 170, 200));
    }
    else {
        text(t, _waveInProgress ? "còn lại" : "xem trước", x + 26, 114, 28, DIM);
    }
    for (size_t i = 0; i < v.size(); ++i) {
        const EnemyType& e = _availableEnemyTypes[v[i].first];
        const F c(x + head + cell * i, 28, cell - 8, 98);
        const bool h = c.contains(_in.m);
        if (h) {
            hov = (int)i;
        }
        rect(t, c, h ? C(84, 100, 150) : NAVY2);
        if (h) {
            rect(t, { c.left, c.top + c.height - 4, c.width, 4 }, YELLOW);
        }
        const std::string& p = e.texturePaths.at(WALKING).at(SIDE);
        const auto r = tight(p, e.frameSize.x);
        const float s = std::min(1.6f, std::min((c.width - 62) / r.width, 56.f / r.height));
        sprite(t, p, r, c.left + 6 + (c.width - 62) / 2, 58, s, v[i].second ? C::White : C(80, 84, 110));
        text(t, "×" + std::to_string(v[i].second), c.left + c.width - 10, 58, 36, v[i].second ? WHITE : DIM, R);
        std::vector<int> b;
        if (e.flying) {
            b.push_back(I_WING);
        }
        if (e.kind == EnemyType::HEALER) {
            b.push_back(I_HEAL);
        }
        if (e.kind == EnemyType::SPLITTER || e.kind == EnemyType::CARRIER) {
            b.push_back(I_BLAST);
        }
        if (e.kind == EnemyType::JAMMER) {
            b.push_back(I_JAM);
        }
        if (e.bellProof) {
            b.push_back(I_MUTE);
        }
        if (e.armour >= 7 || e.armourBack >= 7) {
            b.push_back(I_SHIELD);
        }
        if (e.livesCost > 1) {
            b.push_back(I_SKULL);
        }
        for (size_t k = 0; k < b.size(); ++k) {
            icon(t, b[k], c.left + c.width / 2 + (k - (b.size() - 1) / 2.f) * 28, 107, 1);
        }
    }
    if (hov >= 0) {
        hudWaveTip(t, _availableEnemyTypes[v[hov].first], wave, x + head + cell * (hov + .5f));
    }
}

// Trum di xa nhat con song.
const cenemy* cgame::leadBoss() const {
    const cenemy* boss = nullptr;
    for (auto& e : _enemies) {
        if (e.isAlive() && _availableEnemyTypes[e.getTypeIndex()].boss &&
            (!boss || e.travelled() > boss->travelled())) {
            boss = &e;
        }
    }
    return boss;
}

// Goc trai duoi: thanh Am va ba ky nang.
void cgame::hudSpells(sf::RenderTarget& t) {
    hudPanel(t, { 16, 890, 356, 174 });
    icon(t, I_BELL, 48, 922, 1);
    text(t, "Âm", 66, 922, 32, YELLOW);
    bar(t, { 112, 910, 176, 24 }, _am / 100, _am >= 100 ? YELLOW : GOLD);
    rect(t, { 112 + 173 * .6f, 910, 3, 24 }, INK);
    text(t, std::to_string(int(_am)), 352, 922, 32, WHITE, R);

    struct Sk {
        Cast c;
        int ic;
        const char* key;
        const char* name;
        const char* tip;
    };

    static const Sk S[] = {
        { BELL, I_BELL, "Q", "Hồi Chuông", "Bấm là gõ ngay. Quái trong vòng quay đầu đi ngược 3 giây. Tốn 100 Âm." },
        { HUM, I_HUM, "W", "Ngân Dài", "Trụ trong vòng bắn nhanh hơn 40% trong 6 giây, gỡ tê liệt. Tốn 60 Âm." },
        { FIRE, I_METEOR, "R", "Mưa Lửa", "Sao băng rơi ngay xuống chỗ đông quái nhất, bỏ qua mọi giáp." }
    };
    int tip = -1;
    for (int i = 0; i < 3; ++i) {
        const float shake = _castShake[S[i].c] > 0 ? std::sin(_castShake[S[i].c] * 60) * 6 : 0;
        const float glow = _castGlow[S[i].c];
        const F r(SPELL[i].left + shake, SPELL[i].top, SPELL[i].width, SPELL[i].height);
        const bool on = castReady(S[i].c), hov = SPELL[i].contains(_in.m), pulse = on && std::fmod(_time, 1.2f) < .6f;
        if (hov) {
            tip = i;
        }
        ui::hot(r);
        panel(t, r,
              shake != 0  ? C(94, 30, 40)
              : glow > 0  ? C(150, 112, 44)
              : on && hov ? C(96, 72, 30)
              : on        ? NAVY2
                          : C(34, 36, 56),
              shake != 0 ? RED
              : glow > 0 ? WHITE
              : hov      ? CREAM
              : pulse    ? YELLOW
              : on       ? GOLD
                         : C(74, 78, 100));
        icon(t, S[i].ic, r.left + 54, r.top + 52, 3, on ? C::White : C(110, 112, 130));
        const float k = S[i].c == FIRE ? _fireCd / std::max(1.f, 25.f - progress().val(UP_FIRE)) : 0;
        if (k > 0) {
            const float h = 80 * std::min(1.f, k);
            rect(t, { r.left + 10, r.top + 90 - h, 80, h }, C(12, 15, 42, 170));
            text(t, std::to_string(int(_fireCd) + 1), r.left + 52, r.top + 52, 48, WHITE, M);
        }
        text(t, S[i].key, r.left + 18, r.top + 28, 32, YELLOW);
        if (hov && _in.click) {
            quickCast(S[i].c, false);
        }
    }
    if (tip >= 0) {
        const float h = 84 + 32.f * wrap(S[tip].tip, 30, 424).size(), y = 878 - h;
        panel(t, { 16, y, 470, h });
        text(t, S[tip].name, 40, y + 40, 40, YELLOW);
        para(t, S[tip].tip, 40, y + 66, 30, 424, CREAM);
    }
}

// Giua duoi: 5 o tru, chu thich khi re chuot, chu giai mui ten khi dang dat.
void cgame::hudTowerBar(sf::RenderTarget& t) {
    const auto O = towerOrder(_kit);
    const float W = 5 * 116 + 28, x0 = 960 - W / 2;
    hudPanel(t, { x0, 908, W, 156 });
    int ht = -1;
    for (int i = 0; i < 5; ++i) {
        const int cost = towerCost(O[i]);
        const bool can = _money >= cost, sel = _placing == O[i];
        const F r(x0 + 16 + i * 116, 924, 108, 124);
        const bool hov = r.contains(_in.m);
        if (hov) {
            ht = i;
        }
        ui::hot(r);
        panel(t, r,
              sel   ? C(96, 72, 30)
              : hov ? C(56, 66, 116)
                    : NAVY2,
              sel   ? YELLOW
              : can ? C(108, 129, 161)
                    : C(74, 78, 100));
        const C col = can ? C::White : C(120, 120, 135);
        // Vach day dan theo so vang dang co.
        if (!can) {
            rect(t, { r.left + 12, r.top + 108, 84, 5 }, INK);
            rect(t, { r.left + 12, r.top + 108, 84.f * _money / cost, 5 }, GOLD);
        }
        towerIcon(t, O[i], 1, r.left + 58, r.top + 46, 1, col);
        text(t, std::to_string(i + 1), r.left + 18, r.top + 27, 28, YELLOW);
        const std::string c = std::to_string(cost);
        const float w = ui::width(c, 36);
        icon(t, I_COIN, r.left + 54 - w / 2 - 4, r.top + 98, 1);
        text(t, c, r.left + 54 - w / 2 + 14, r.top + 98, 36, can ? YELLOW : RED);
        if (hov && _in.click) {
            selectTowerToBuild(O[i]);
        }
    }
    if (ht >= 0) {
        const auto& d = _towerBlueprints.at(O[ht])[0];
        const F r(x0, 650, W, 246);
        panel(t, r);
        text(t, towerName(O[ht]), r.left + 28, r.top + 44, 48, YELLOW);
        para(t, towerInfo(O[ht]).role, r.left + 28, r.top + 74, 32, W - 56, CREAM);
        char b[64];
        std::snprintf(b, sizeof b, "%.2fs", d.fireRate);
        const bool horn = O[ht] == "SpeakerTower", mine = O[ht] == "MineTower";
        const std::string v[] = { horn ? "+1 mỗi con" : std::to_string(d.damage), std::to_string(int(d.range)), b };
        const char* n[] = { horn ? "Thêm Âm" : "Sát thương", horn ? "Tầm vọng" : "Tầm", mine ? "Nhịp rải" : "Nhịp bắn" };
        const int ic[] = { horn ? I_ECHO : I_DAGGER, I_TARGET, I_CLOCK };
        for (int k = 0; k < (horn ? 2 : 3); ++k) {
            const float x = r.left + 28 + k * 196;
            icon(t, ic[k], x + 18, r.top + 176, 1.5f);
            text(t, n[k], x + 44, r.top + 160, 26, DIM);
            text(t, v[k], x + 44, r.top + 190, 36, WHITE);
        }
    }
    else if (!_placing.empty()) {
        // Nam o nua man hinh khong co con tro, de khong che mui ten huong quai quanh cho dang dat.
        const float top = _in.m.y < 540 ? 834.f : 168.f, y = top + 31;
        panel(t, { 460, top, 1000, 64 });
        chevron(t, { 504, y }, { 1, 0 }, 24, C(255, 205, 70));
        text(t, "trúng lưng", 530, y, 32, CREAM);
        chevron(t, { 716, y }, { 1, 0 }, 24, C(120, 170, 240));
        text(t, "gặp giáp trước", 742, y, 32, CREAM);
        text(t, "Shift: đặt tiếp   Esc: hủy", 1430, y, 30, DIM, R);
    }
}

// Goc phai duoi: goi dot ke, kem vang thuong neu goi som.
void cgame::hudCallWave(sf::RenderTarget& t) {
    if (_waveInProgress || isGameOver()) {
        return;
    }
    const F r(1572, 960, 332, 104);
    _hud.push_back(r);
    ui::hot(r);
    const bool hov = r.contains(_in.m);
    const float pulse = .5f + .5f * std::sin(_time * 4);
    panel(t, r, hov ? C(78, 146, 90) : C(58, 122, 72), hov ? YELLOW : C(166, sf::Uint8(206 + 30 * pulse), 90));
    icon(t, I_PLAY, r.left + 52, r.top + 50, 2);
    text(t, _currentWave ? "Gọi đợt " + std::to_string(_currentWave + 1) : std::string("Bắt đầu"), r.left + 90,
         r.top + 40, 44, WHITE);
    const int b = callBonus();
    if (_inIntermission) {
        text(t, "sau " + std::to_string(int(_intermissionTimer.asSeconds()) + 1) + " giây", r.left + 90, r.top + 74, 30,
             CREAM);
        if (b) {
            text(t, "+" + std::to_string(b), r.left + 308, r.top + 74, 32, YELLOW, R);
        }
    }
    else {
        text(t, "phím N", r.left + 90, r.top + 74, 30, CREAM);
    }
    if (hov && _in.click) {
        requestNextWave();
    }
}

F cgame::towerPanel() const {
    const float W = 460, H = 496;
    const sf::Vector2f p = _selected->getPosition();
    float x = p.x + 64;
    if (x + W > 1904) {
        x = p.x - 64 - W;
    }
    return { x, std::max(232.f, std::min(884.f - H, p.y - H / 2)), W, H };
}

// Bang cua tru dang chon: chi so, cach nham, nang cap, ban.
void cgame::hudTower(sf::RenderTarget& t) {
    if (!_selected) {
        return;
    }
    cbasictower& q = *_selected;
    const TowerLevelData& d = q.getCurrentLevelData();
    const TowerLevelData* n = getTowerNextLevelData(q.getTypeId(), q.getLevel());
    const F r = towerPanel();
    const float W = r.width, x = r.left, y = r.top;
    hudPanel(t, r);
    text(t, towerName(q.getTypeId()), x + 28, y + 46, 48, YELLOW);
    for (int i = 0; i < 3; ++i) {
        icon(t, i < q.getLevel() ? I_STAR : I_STAR0, x + W - 116 + i * 38, y + 44, 1.5f);
    }
    auto row = [&](int i, int ic, const char* nm, std::string a, std::string b, C c = WHITE) {
        const float Y = y + 92 + i * 40;
        icon(t, ic, x + 44, Y, 1.5f);
        text(t, nm, x + 72, Y, 32, DIM);
        if (n && !b.empty() && a != b && !q.isBusy()) {
            const float bw = ui::width(b, 36);
            text(t, b, x + W - 28, Y, 36, GREEN, R);
            icon(t, I_ARROW, x + W - 28 - bw - 22, Y, 1);
            text(t, a, x + W - 28 - bw - 44, Y, 36, c, R);
        }
        else {
            text(t, a, x + W - 28, Y, 36, c, R);
        }
    };
    auto f1 = [](float v) {
        char b[16];
        std::snprintf(b, sizeof b, "%.2fs", v);
        return std::string(b);
    };
    const int hp = int((q.harm - 1) * 100 + .5f);
    const std::string id = q.getTypeId();
    const bool horn = id == "SpeakerTower", mine = id == "MineTower";
    row(1, I_TARGET, horn ? "Tầm vọng" : mine ? "Tầm rải" : "Tầm", std::to_string(int(q.range())),
        n ? std::to_string(int(n->range * q.rangeK)) : "");
    if (horn) {
        row(0, I_ECHO, "Vọng chuông", "quay đầu 3s", "");
        row(2, I_BELL, "Âm khi hạ quái", "+" + std::to_string(q.getLevel()), n ? "+" + std::to_string(n->level) : "");
    }
    else {
        row(0, I_DAGGER, "Sát thương", std::to_string(q.damage()),
            n ? std::to_string(int(n->damage * q.harm + .5f)) : "");
        row(2, I_CLOCK, id == "GatlingTower" ? "Nhịp nóng" : mine ? "Nhịp rải" : "Nhịp bắn", f1(d.fireRate),
            n ? f1(n->fireRate) : "");
    }
    if (horn) {
        row(3, I_JAM, "Xe Phá Sóng", "vẫn chặn được", "", DIM);
    }
    else if (d.slowK > 0) {
        row(3, I_SNOW, "Làm chậm", std::to_string(int(d.slowK * 100 + .5f)) + "%",
            n ? std::to_string(int(n->slowK * 100 + .5f)) + "%" : "");
    }
    else if (d.count) {
        const bool z = id == "TeslaTower", s = id == "SamTower";
        row(3, z ? I_BOLT : s ? I_WING : mine ? I_MINE : I_PIERCE,
            z      ? "Số lần nhảy"
            : s    ? "Tên lửa mỗi loạt"
            : mine ? "Số mìn trên đường"
                   : "Xuyên",
            std::to_string(d.count),
            n ? std::to_string(n->count) : "");
    }
    else if (d.splashRadius > 0) {
        row(3, I_BLAST, "Vùng nổ", std::to_string(int(d.splashRadius)), n ? std::to_string(int(n->splashRadius)) : "");
    }
    else {
        row(3, I_DAGGER, "Đánh lưng", "+" + std::to_string(progress().val(UP_BACK)) + "%", "");
    }
    row(4, I_NOTE, "Hòa âm", hp ? "+" + std::to_string(hp) + "%" : "chưa có", "", hp ? C(150, 240, 200) : DIM);
    const bool passive = towerInfo(id).passive;
    if (passive) { // khong nham ban nen khong co nut chon muc tieu
        para(t, towerInfo(id).role, x + 28, y + 280, 30, W - 56, CREAM);
    }
    else {
        text(t, "Nhắm con nào trước", x + 28, y + 290, 28, DIM);
    }
    for (int i = 0; i < (passive ? 0 : 4); ++i) {
        if (button(t, _in, { x + 20 + i * 106.f, y + 308, 102, 70 }, AIMS[i], I_NONE, NORMAL, true, q.aim == i, 34)) {
            q.aim = i;
            SoundManager::playSoundEffect("assets/menu_click.ogg");
        }
    }
    const bool busy = q.isBusy(), rich = n && _money >= n->cost;
    const F u(x + 20, y + 386, 236, 92), s(x + 264, y + 386, W - 284, 92);
    const C up = rich ? YELLOW : RED;
    const bool cu = button(t, _in, u, busy || !n ? (busy ? "Đang xây" : "Cấp tối đa") : "", I_NONE,
                           rich ? PRIMARY : NORMAL, n && !busy, false, 34);
    if (n && !busy) {
        text(t, "Nâng cấp (U)", u.left + 118, u.top + 33, 34, WHITE, M);
        const std::string c =
            rich ? std::to_string(n->cost) : std::to_string(n->cost) + ", thiếu " + std::to_string(n->cost - _money);
        const float w = ui::width(c, 30);
        icon(t, I_COIN, u.left + 118 - w / 2 - 4, u.top + 63, 1);
        text(t, c, u.left + 118 - w / 2 + 12, u.top + 63, 30, up);
    }
    const bool arm = _sellArm > 0;
    const bool cs = button(t, _in, s, "", I_NONE, DANGER, !busy, arm);
    text(t, arm ? "Chắc chưa?" : "Bán (X)", s.left + s.width / 2, s.top + 33, 34, busy ? DIM : arm ? YELLOW : WHITE, M);
    text(t, "+" + std::to_string(q.getSellValue()) + " vàng", s.left + s.width / 2, s.top + 63, 30, busy ? DIM : CREAM,
         M);
    if (cu) {
        upgradeSelected();
    }
    else if (cs) {
        sellSelected();
    }
}

void cgame::hudToast(sf::RenderTarget& t) {
    if (_toast < 0 || _toastT <= 0 || !_eventChoices.empty()) {
        return;
    }
    const EnemyType& e = _availableEnemyTypes[_toast];
    const auto ls = wrap(e.tip, 30, 400);
    const float H = 214 + ls.size() * 33.f,
                x = 1456 + std::max(0.f, (_toastT - 6.7f) * 1600) + std::max(0.f, (.3f - _toastT) * 1600), y = 232;
    if (x < 1920) {
        _toastBox = { x, y, 448, H };
        panel(t, _toastBox);
        panel(t, { x + 20, y + 20, 116, 116 }, C(70, 92, 70), C(108, 129, 161));
        enemyIcon(t, _toast, x + 78, y + 76, 100);
        text(t, "Quái mới gặp", x + 154, y + 40, 30, DIM);
        text(t, e.name, x + 154, y + 82, 44, YELLOW);
        text(t, std::to_string(e.armour), x + 188, y + 124, 32, WHITE);
        icon(t, I_SHIELD, x + 168, y + 124, 1.2f);
        text(t, "lưng " + std::to_string(e.armourBack < 0 ? e.armour / 2 : e.armourBack), x + 236, y + 124, 32, CREAM);
        const float yy = para(t, e.tip, x + 24, y + 152, 30, 400, CREAM);
        text(t, "Thử: " + e.counter, x + 24, yy + 20, 30, GREEN);
    }
}

void cgame::hudEvent(sf::RenderTarget& t) {
    ui::modal();
    rect(t, { 0, 0, 1920, 1080 }, C(8, 10, 30, 190));
    text(t, "Sự kiện cho đợt " + std::to_string(_currentWave + 1), 960, 190, 80, YELLOW, M);
    text(t, "Chọn một thẻ. Thẻ chỉ có tác dụng trong đợt kế.", 960, 252, 36, CREAM, M);
    int pick = -2;
    for (int i = 0; i < (int)_eventChoices.size(); ++i) {
        const EventInfo& e = EVENTS[_eventChoices[i]];
        const F r(960 - 480 + i * 500.f, 310 - (F(480 + i * 500.f, 310, 460, 470).contains(_in.m) ? 10 : 0), 460, 470);
        const bool hov = r.contains(_in.m);
        ui::hot(r);
        panel(t, r, hov ? C(56, 44, 92) : C(38, 32, 70), hov ? YELLOW : GOLD);
        panel(t, { r.left + 150, r.top + 34, 160, 160 }, INK, GOLD);
        icon(t, e.icon, r.left + 230, r.top + 113, 5);
        text(t, e.name, r.left + 230, r.top + 236, 60, YELLOW, M);
        rect(t, { r.left + 28, r.top + 276, 404, 2 }, C(222, 159, 71, 120));
        icon(t, I_UP, r.left + 50, r.top + 316, 1.5f);
        para(t, _mode == HARD && _eventChoices[i] == EV_MARKET ? "Nhận 3 mạng, tối đa 5" : e.good, r.left + 80,
             r.top + 298, 34, 352, GREEN);
        icon(t, I_SKULL, r.left + 50, r.top + 384, 1.5f);
        para(t, e.bad, r.left + 80, r.top + 366, 34, 352, C(255, 150, 130));
        text(t, "phím " + std::to_string(i + 1), r.left + 230, r.top + 440, 28, DIM, M);
        if (hov && _in.click) {
            pick = i;
        }
    }
    if (button(t, _in, { 820, 820, 280, 76 }, "Bỏ qua", I_NONE)) {
        pick = -1;
    }
    if (pick > -2) {
        chooseEvent(pick);
    }
}

void cgame::hudHelp(sf::RenderTarget& t) {
    ui::modal();
    rect(t, { 0, 0, 1920, 1080 }, C(8, 10, 30, 120));
    const F r(430, 190, 1060, 640);
    panel(t, r, C(24, 28, 58, 246));
    text(t, "Cách chơi", 960, 250, 72, YELLOW, M);

    struct Rw {
        int ic;
        const char* h;
        const char* s;
    };

    static const Rw W[] = {
        { I_ANVIL, "Đặt trụ",
          "Chọn trụ ở thanh dưới (phím 1-5) rồi bấm ô xanh. Hòa âm: mỗi loại trụ khác đứng gần cho +30% sát thương. "
          "Trụ cùng loại thì đắt dần." },
        { I_DAGGER, "Bắn vào lưng",
          "Nhiều quái chỉ có giáp phía trước. Khi rê trụ, mũi tên vàng là đoạn đường bắn trúng lưng." },
        { I_BELL, "Hồi Chuông (Q)",
          "Hạ quái để tích Âm. Đủ 100 thì gõ chuông: quái quay đầu, phơi lưng ra cho trụ phía trước." },
        { I_FF, "Nhịp trận", "Q, W, R bấm là dùng ngay: R gọi Mưa Lửa, W cho trụ bắn nhanh. N gọi đợt sớm lấy vàng, Space đổi tốc độ." }
    };
    for (int i = 0; i < 4; ++i) {
        const float y = 306 + i * 112;
        panel(t, { 470, y, 88, 88 }, INK, GOLD);
        icon(t, W[i].ic, 514, y + 43, 2.5f);
        text(t, W[i].h, 582, y + 16, 40, CREAM);
        para(t, W[i].s, 582, y + 36, 30, 870, DIM);
    }
    if (_mode == HARD) {
        panel(t, { 430, 836, 1060, 66 }, C(24, 28, 58, 246), YELLOW);
        icon(t, I_CROWN, 476, 868, 1.5f);
        text(t, "Thử thách: quái trâu hơn, tối đa 5 mạng, gọi đợt sớm được vàng gấp đôi.", 506, 868, 32, CREAM);
    }
    if (std::fmod(_time, 1.2f) < .8f) {
        text(t, "Bấm chuột để đóng", 960, 786, 36, GREEN, M);
    }
}

// The mo man cua map co luat rieng: luat, bo tru cua man va cach dung ky nang.
void cgame::hudBrief(sf::RenderTarget& t) {
    const MapDef& m = mapDef(_currentMapId);
    ui::modal();
    rect(t, { 0, 0, 1920, 1080 }, C(8, 10, 30, 130));
    // Bo tru moi thi gioi thieu tru; bo tru cu thi gioi thieu quai la cua man, hinh to nen the cao hon.
    const bool arms = m.kit == KIT_ARMS;
    const float up = arms ? 0.f : 20.f, tall = arms ? 0.f : 46.f, down = arms ? 0.f : 14.f;
    const F r(300, 176 - up, 1320, 712 + up + down);
    panel(t, r, C(24, 28, 58, 248));
    text(t, m.rule, 960, 232 - up, 72, YELLOW, M);
    panel(t, { 340, 284 - up, 100, 100 }, INK, GOLD);
    icon(t, m.ruleIcon, 390, 334 - up, 3);
    para(t, m.ruleTip, 468, 296 - up, 36, 1110, CREAM);
    text(t, arms ? "Bộ trụ của màn này: khí tài" : "Quái chỉ có ở đây", 340, 424 - up, 32, DIM);
    const auto O = towerOrder(m.kit);
    std::vector<int> Q;
    unlockMapEnemies(_currentMapId, Q);
    Q.erase(Q.begin(), std::find_if(Q.begin(), Q.end(), [](int i) { return i >= foe::TROOPER; }));
    const int n = int(arms ? O.size() : Q.size());
    const float cw = std::min(300.f, (1240 - (n - 1) * 10.f) / n), x0 = 960 - (n * (cw + 10) - 10) / 2;
    for (int i = 0; i < n; ++i) {
        const F c(x0 + i * (cw + 10), 450 - up, cw, 300 + tall);
        panel(t, c, NAVY2, C(108, 129, 161));
        const float cx = c.left + cw / 2;
        if (arms) {
            towerIcon(t, O[i], 1, cx, c.top + 66, 1.3f);
            text(t, std::to_string(i + 1), c.left + 18, c.top + 28, 32, YELLOW);
        }
        else {
            const EnemyType& e = _availableEnemyTypes[Q[i]];
            const std::string& p = e.texturePaths.at(WALKING).at(SIDE);
            sprite(t, p, tight(p, e.frameSize.x), cx, c.top + 88, e.frameSize.x > 64 ? 2.f : 4.f);
        }
        text(t, arms ? towerName(O[i]) : _availableEnemyTypes[Q[i]].name.c_str(), cx, c.top + 134 + tall, 36, YELLOW, M);
        para(t, arms ? towerInfo(O[i]).role : _availableEnemyTypes[Q[i]].tip.c_str(), cx, c.top + 162 + tall, 26, cw - 28,
             CREAM, M);
    }
    icon(t, I_BELL, 364, 790 + down, 1.5f);
    text(t, "Q, W, R bấm là dùng ngay: tại con trỏ, hoặc tự tìm chỗ đông nhất.", 394, 790 + down, 34, CREAM);
    if (_mode == HARD) {
        icon(t, I_CROWN, 364, 832 + down, 1.5f);
        text(t, "Thử thách: quái trâu hơn, tối đa 5 mạng.", 394, 832 + down, 32, YELLOW);
    }
    if (std::fmod(_time, 1.2f) < .8f) {
        text(t, "Bấm chuột để đóng", 1580, (_mode == HARD ? 832 : 844) + down, 36, GREEN, R);
    }
}
