#include "cgame.h"
#include "GameView.h"
#include "SoundManager.h"
#include "TextureManager.h"
#include "cnewtowers.h"
#include "mapdata.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <set>
#include <filesystem>
#include <sstream>
using V = sf::Vector2f;
using C = sf::Color;
static int nextTowerId = 0;

static float len(V v) {
    return std::hypot(v.x, v.y);
}

cgame::cgame() : _rng(std::random_device{}()) {
    setupEnemyTypes();
    setupTowerTypes();
    setupNewTypes();
    setupArms();
    setupWild();
    for (auto& b : _towerBlueprints) {
        for (auto& d : b.second) {
            _towerPaths.insert({ d.build_texturePath, d.attack_texturePath, d.idle_texturePath });
        }
    }
}

cgame::~cgame() {
    delete _map;
}

void cgame::loadMap(const std::string& mapId, const std::string& file) {
    _currentMapId = mapId;
    delete _map;
    _map = nullptr;
    resetGame();
    _map = new cmap(file, mapId);
    _groundReady = false;
    const std::string& w = _map->weather;
    fx.weather = w == "rain" ? Fx::RAIN : w == "leaves" ? Fx::LEAVES : w == "snow" ? Fx::SNOW : w == "dust" ? Fx::DUST : Fx::CLEAR;
}

void cgame::resetGame() {
    resetGameStats();
}

void cgame::capLives() {
    _maxLives = std::max(_maxLives, _lives);
    if (_mode == HARD) {
        _maxLives = std::min(_maxLives, HARD_LIVES);
        _lives = std::min(_lives, _maxLives);
    }
}

void cgame::resetGameStats() {
    const Progress& pr = progress();
    _maxLives = _lives = 15 + pr.val(UP_LIVES);
    capLives();
    _money = mapDef(_currentMapId).gold + pr.val(UP_GOLD);
    _kit = mapDef(_currentMapId).kit;
    _am = 50.f + pr.val(UP_AM);
    fx.calm = pr.reduceFx;
    _currentWave = _enemiesPerWave = _enemiesSpawnedThisWave = _enemiesDefeated = _speedStep = _eventDoneWave = 0;
    _totalWaves = totalWavesForCurrentMap();
    _currentWaveEnemyTypeIndex = -1;
    _spawnInterval = sf::seconds(1.2f);
    _timeSinceLastSpawn = _intermissionTimer = _levelTime = sf::Time::Zero;
    _instructionsDismissed = _isGameOver = _levelWon = _waveInProgress = _inIntermission = _isPaused = _levelIsActive =
        _settled = false;
    _fireCd = _bolt = _leakT = _denyT = _bannerT = _goldShake = _heartShake = _goldBump = _sellArm = 0;
    _leaks.clear();
    _bellsUsed = 0;
    _lavaT = 0;
    for (int i = 0; i < 4; ++i) {
        _castShake[i] = _castGlow[i] = 0;
    }
    _event = EV_NONE;
    _eventChoices.clear();
    _placing.clear();
    _selected = nullptr;
    _toast = -1;
    _toastT = 0;
    _zoneBox = {};
    _enemies.clear();
    _towers.clear();
    _bullets.clear();
    _floats.clear();
    _pendingSpawns.clear();
    _strikes.clear();
    _shells.clear();
    _mines.clear();
    _echoes.clear();
    _spawnQueue.clear();
    _pendingWaveQueue.clear();
    _pendingWaveNumber = -1;
    nextTowerId = 0;
    fx.clear();
}

const TowerLevelData* cgame::getTowerNextLevelData(const std::string& t, int lv) const {
    auto it = _towerBlueprints.find(t);
    return it != _towerBlueprints.end() && size_t(lv) < it->second.size() ? &it->second[lv] : nullptr;
}

// Sprite tru ve san mot quang dat cam (hop voi co o map cu). Quang do duoc doi theo dat cua map moi, va xoa han khi ve
// len HUD.
static void repaintHalo(sf::Image& im, C to) {
    const int W = im.getSize().x, H = im.getSize().y;
    const C soil(0xeb, 0x96, 0x61), dark(0xd9, 0x81, 0x4f), gone(1, 2, 3, 0);
    std::vector<sf::Vector2i> st;
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            if (!im.getPixel(x, y).a || !x || !y || x == W - 1 || y == H - 1) {
                st.push_back({ x, y });
            }
        }
    }
    std::vector<char> seen(W * H, 0);
    for (auto& p : st) {
        seen[p.y * W + p.x] = 1;
    }
    while (!st.empty()) {
        const auto p = st.back();
        st.pop_back();
        const C c = im.getPixel(p.x, p.y);
        const bool a = c == soil, b = c == dark;
        if (a || b) {
            im.setPixel(p.x, p.y, !to.a ? gone : a ? to : C(to.r * 5 / 6, to.g * 5 / 6, to.b * 5 / 6));
        }
        else if (c.a) {
            continue;
        }
        for (int k = 0; k < 8; ++k) {
            static const int dx[] = { 1, -1, 0, 0, 1, 1, -1, -1 }, dy[] = { 0, 0, 1, -1, 1, -1, 1, -1 };
            const int x = p.x + dx[k], y = p.y + dy[k];
            if (x < 0 || y < 0 || x >= W || y >= H || seen[y * W + x]) {
                continue;
            }
            const C q = im.getPixel(x, y);
            if (q == soil || q == dark) {
                seen[y * W + x] = 1;
                st.push_back({ x, y });
            }
        }
    }
}

sf::Texture& cgame::getTexture(const std::string& p) {
    const bool ui = p.back() == '!', tower = ui || _towerPaths.count(p);
    const C soil = _map ? _map->soil : C::Transparent;
    const std::string file = ui ? p.substr(0, p.size() - 1) : p,
                      key = tower && !ui && soil.a ? p + "@" + _currentMapId : p;
    if (key == file) {
        return TextureManager::getTexture(p);
    }
    // Anh tru da doi quang dat: chung kho voi TextureManager, ca chuong trinh chi doc dia va day len GPU mot lan.
    auto& store = TextureManager::s_Textures;
    auto it = store.find(key);
    if (it != store.end()) {
        return it->second;
    }
    sf::Texture& t = store[key];
    sf::Image im;
    if (!TextureManager::loadImage(im, file)) {
        t.setRepeated(true); // khung cat vuot ra ngoai anh thay the van co hinh
    }
    else {
        repaintHalo(im, ui ? C(0, 0, 0, 0) : soil);
    }
    t.loadFromImage(im);
    return t;
}

long cgame::calculateScore() const {
    return std::max(0L, _enemiesDefeated * 100L - long(_levelTime.asSeconds()));
}

int cgame::settle() {
    if (_settled || !isGameOver()) {
        return 0;
    }
    _settled = true;
    Progress& p = progress();
    if (_mode == ENDLESS) {
        int& b = p.best[_currentMapId];
        b = std::max(b, _currentWave);
        p.shards += _currentWave * 2;
        p.save();
        return _currentWave * 2;
    }
    if (!_levelWon) {
        return 0;
    }
    return _mode == HARD ? p.rewardHard(_currentMapId) : p.reward(_currentMapId, stars());
}

int cgame::towerCost(const std::string& t) const {
    int n = 0;
    for (auto& q : _towers) {
        n += q->getTypeId() == t && !q->isPendingRemoval();
    }
    return int(std::lround(_towerBlueprints.at(t)[0].cost * (1 + COST_STEP * n)));
}

std::string cgame::hint() const {
    int type = -1, lost = 0;
    for (auto& [t, n] : _leaks) {
        if (n * _availableEnemyTypes[t].livesCost > lost) {
            lost = n * _availableEnemyTypes[t].livesCost;
            type = t;
        }
    }
    if (type >= 0) {
        const EnemyType& e = _availableEnemyTypes[type];
        return std::to_string(_leaks.at(type)) + " " + e.name + " lọt cổng. Thử: " + e.counter;
    }
    if (!_levelWon) {
        return "Hết mạng rồi. Đặt nhiều loại trụ gần nhau để có Hòa âm, giữ chuông cho lúc quái sát cổng.";
    }
    return std::string("Không con nào lọt") + (_bellsUsed ? "." : ", mà chưa cần gõ chuông lần nào.") +
           (_mode == CAMPAIGN && stars() == 3 ? " Đã mở Thử thách ở màn này."
                                              : " Thử chế độ Vô tận xem đi được bao xa.");
}

// Hoa am: moi loai tru KHAC dung trong HARM_R cong them HARM_K sat thuong (toi da 4 loai).
int cgame::harmony(V p, const std::string& type, std::vector<const cbasictower*>* links) const {
    std::map<std::string, const cbasictower*> near;
    for (auto& q : _towers) {
        if (q->isPendingRemoval() || q->getCurrentState() == cbasictower::SELLING || q->getTypeId() == type) {
            continue;
        }
        const float d = len(q->getPosition() - p);
        if (d > HARM_R) {
            continue;
        }
        auto& n = near[q->getTypeId()];
        if (!n || d < len(n->getPosition() - p)) {
            n = q.get();
        }
    }
    if (links) {
        for (auto& n : near) {
            links->push_back(n.second);
        }
    }
    return (int)near.size();
}

void cgame::refreshHarmony() {
    for (auto& t : _towers) {
        t->harm = 1 + HARM_K * harmony(t->getPosition(), t->getTypeId());
    }
}

// Con lai theo loai: trong dot thi con song + chua ra, luc nghi thi dot ke.
std::vector<std::pair<int, int>> cgame::waveSummary() const {
    std::vector<std::pair<int, int>> v;
    auto add = [&](int t, int n) {
        if (t < 0 || t >= (int)_availableEnemyTypes.size()) {
            return;
        }
        auto it = std::find_if(v.begin(), v.end(), [t](auto& p) { return p.first == t; });
        if (it == v.end()) {
            v.push_back({ t, n });
        }
        else {
            it->second += n;
        }
    };
    if (!_waveInProgress) {
        for (int t : _pendingWaveQueue) {
            add(t, 1);
        }
        return v;
    }
    for (int i = 0; i < (int)_spawnQueue.size(); ++i) {
        add(_spawnQueue[i], i >= _enemiesSpawnedThisWave);
    }
    for (auto& e : _enemies) {
        if (e.isAlive()) {
            add(e.getTypeIndex(), 1);
        }
    }
    return v;
}

float cgame::gateDanger() const {
    if (!_map || _map->getEnemyPath().empty()) {
        return 0;
    }
    const V g = _map->getEnemyPath().back().toVector2f();
    float k = 0;
    for (auto& e : _enemies) {
        if (e.isAlive()) {
            k = std::max(k, 1 - len(e.getPosition() - g) / 360);
        }
    }
    return k;
}

// ===================================================================== dot
void cgame::ensurePendingWave() {
    const int next = _currentWave + 1;
    if (_pendingWaveNumber == next && !_pendingWaveQueue.empty()) {
        return;
    }
    if (next > totalWavesForCurrentMap()) {
        _pendingWaveQueue.clear();
        _pendingWaveNumber = -1;
        return;
    }
    _pendingWaveQueue = makeWaveComposition(next);
    _pendingWaveNumber = next;
    // Chot nhanh duong TRUOC dot de nguoi choi thay mui ten. Dot 1 di duoi, dot 2 di tren, de nguoi choi biet co hai
    // nhanh luc quai con yeu.
    if (_map && _enemies.empty()) {
        const int coin = _rng() & 1;
        _map->forceBranch = next == 1 ? 0 : next == 2 ? 1 : coin;
        _map->calculateEnemyPath(_currentMapId);
    }
}

void cgame::buildWaveComposition() {
    _spawnQueue = _pendingWaveNumber == _currentWave && !_pendingWaveQueue.empty() ? _pendingWaveQueue
                                                                                   : makeWaveComposition(_currentWave);
    _pendingWaveQueue.clear();
    _pendingWaveNumber = -1;
    _enemiesPerWave = (int)_spawnQueue.size();
    _currentWaveEnemyTypeIndex = _spawnQueue.empty() ? -1 : _spawnQueue.front();
}

void cgame::startNextWave() {
    if (_waveInProgress || isGameOver()) {
        return;
    }
    ensurePendingWave();
    _bullets.clear();
    if (_currentWave == 0) {
        _levelIsActive = true;
        _instructionsDismissed = true;
    }
    _totalWaves = totalWavesForCurrentMap();
    _currentWave++;
    buildWaveComposition();
    _spawnInterval = sf::seconds(std::max(.45f, 1.3f - _currentWave * .06f));
    _enemiesSpawnedThisWave = 0;
    _waveInProgress = true;
    _inIntermission = false;
    _timeSinceLastSpawn = _spawnInterval;
    _bannerT = 2.2f;
    _enemies.reserve(_enemies.size() + _enemiesPerWave + 16);
    for (auto& t : _towers) {
        t->rangeK = _event == EV_FOG ? .85f : 1.f;
    }
}

void cgame::requestNextWave() {
    if (isGameOver() || _waveInProgress || !_eventChoices.empty()) {
        return;
    }
    const int b = callBonus();
    _money += b;
    if (b > 0) {
        say({ 1700, 940 }, "+" + std::to_string(b), ui::YELLOW, 48, I_COIN);
        for (int i = 0; i < 4; ++i) {
            fx.coin({ 1620 + i * 50.f, 980 });
        }
    }
    _inIntermission = false;
    _intermissionTimer = sf::Time::Zero;
    startNextWave();
}

void cgame::addEnemy(int type, float hpK, float at) {
    EnemyType t = _availableEnemyTypes.at(type);
    const int w = std::max(1, _currentWave);
    t.health = std::max(1, int(t.health * hpScale(w) * hpK));
    t.speed *= (1.f + std::min(w - 1, 15) * .04f) * (_event == EV_RED ? 1.2f : 1.f);
    t.moneyValue = hpK < 1 ? t.moneyValue / 3 : t.moneyValue + w;
    if (_event == EV_FOG) {
        t.moneyValue = t.moneyValue * 5 / 4;
    }
    _enemies.emplace_back(this, t, type, t.flying ? _map->getAirPath() : _map->getEnemyPath());
    if (at > 0) {
        _enemies.back().setTravelled(at);
    }
    if (progress().seen.insert(type).second) {
        progress().save();
        _toast = type;
        _toastT = 7;
    }
}

void cgame::spawnEnemy() {
    if (!_map || size_t(_enemiesSpawnedThisWave) >= _spawnQueue.size() || _map->getEnemyPath().empty()) {
        return;
    }
    const int t = _spawnQueue[_enemiesSpawnedThisWave++];
    if (t >= 0 && size_t(t) < _availableEnemyTypes.size()) {
        addEnemy(t, 1, 0);
    }
    if (size_t(_enemiesSpawnedThisWave) < _spawnQueue.size()) {
        _spawnInterval = sf::seconds(spawnGaps()[_enemiesSpawnedThisWave]);
    }
}

std::vector<float> cgame::spawnGaps() const {
    const size_t n = _spawnQueue.size();
    const float hurry = (1.f + std::min(std::max(1, _currentWave) - 1, 15) * .04f) * (_event == EV_RED ? 1.2f : 1.f);
    std::vector<float> pace, base(n, 0);
    std::vector<int> frame, tank; // canh khung; tank = cac xe trong hang doi, ca hai trum may
    float sum = 0;
    for (size_t k = 0; k < n; ++k) {
        const int i = _spawnQueue[k];
        const EnemyType& e = _availableEnemyTypes[size_t(i) < _availableEnemyTypes.size() ? i : 0];
        pace.push_back(e.speed * hurry * 2.f);
        frame.push_back(e.frameSize.x);
        if (e.machine && e.frameSize.x > 48) {
            tank.push_back((int)k);
        }
        if (!k) {
            continue;
        }
        // Con cham thi gian ra, khoi dinh cuc.
        float gap = frame[k - 1] > 64 ? 90.f : 54.f;
        // Quai cua ban do moi: du cho cho ca con nay lan con ke, khung to thi cach xa.
        if (std::max(_spawnQueue[k - 1], i) >= foe::TROOPER) {
            auto half = [](int f) { return f > 64 ? 85.f : f > 48 ? 60.f : 24.f; };
            gap = half(frame[k - 1]) + half(frame[k]);
        }
        base[k] = std::max(std::max(.45f, 1.3f - _currentWave * .06f), gap / pace[k - 1]);
        sum += base[k];
    }
    // Xe nhanh ra sau xe cham (du co linh xen giua) khong duoc duoi kip khi xe truoc chua di het 'clear' px dau duong.
    // Ca dot chi duoc dai them duoi 30%, nen lay quang lon nhat con vua; van qua thi bot deu phan gian them.
    std::vector<float> gaps = base, at(n, 0);
    for (float clear = 480; tank.size() > 1 && clear > 100; clear -= 30) {
        size_t v = 0; // so xe dung truoc con thu k
        for (size_t k = 1; k < n; ++k) {
            at[k] = at[k - 1] + base[k];
            while (v < tank.size() && tank[v] < (int)k) {
                ++v;
            }
            for (size_t j = 0; v < tank.size() && tank[v] == (int)k && j < v; ++j) {
                const int a = tank[j];
                const bool flyA = _availableEnemyTypes[_spawnQueue[a]].flying,
                           flyK = _availableEnemyTypes[_spawnQueue[k]].flying;
                if (flyA == flyK) {
                    const float room = frame[a] + frame[k] + 4.f, // hinh ve gap doi: nua be ngang = canh khung
                        far = std::max(room, clear);
                    at[k] = std::max(at[k], at[a] + std::max(room / pace[a], far / pace[a] - (far - room) / pace[k]));
                }
            }
            gaps[k] = std::max(base[k], at[k] - at[k - 1]);
        }
        if (at[n - 1] <= sum * 1.29f) {
            return gaps;
        }
    }
    for (size_t k = 1; k < n && at[n - 1] > sum * 1.29f; ++k) {
        gaps[k] = base[k] + (gaps[k] - base[k]) * .29f * sum / (at[n - 1] - sum);
    }
    return gaps;
}

// ===================================================================== su kien
void cgame::offerEvent() {
    if (_eventDoneWave >= _currentWave || (_currentWave + 1) % 3 != 0 || _currentWave + 1 > totalWavesForCurrentMap()) {
        return;
    }
    _eventDoneWave = _currentWave;
    std::vector<int> v;
    for (int i = 0; i < EV_COUNT; ++i) {
        v.push_back(i);
    }
    std::shuffle(v.begin(), v.end(), _rng);
    _eventChoices.assign(v.begin(), v.begin() + 2);
    _placing.clear();
}

void cgame::chooseEvent(int k) {
    if (_eventChoices.empty()) {
        return;
    }
    const int e = k >= 0 && k < (int)_eventChoices.size() ? _eventChoices[k] : EV_NONE;
    if (e == EV_MARKET) {
        if (_money < 150) {
            lackGold(150);
            return;
        }
        if (_mode == HARD && _lives >= HARD_LIVES) {
            deny("Thử thách: đã đủ " + std::to_string(HARD_LIVES) + " mạng");
            return;
        }
        _money -= 150;
        const int had = _lives;
        _lives += 3;
        capLives();
        say({ 200, 200 }, "+" + std::to_string(_lives - had), ui::RED, 48, I_HEART);
    }
    else {
        _event = e;
    }
    _eventChoices.clear();
}

void cgame::gainAm(float v) {
    if (_event == EV_RED) {
        v *= 2;
    }
    _am = std::min(100.f, _am + v);
}

// ===================================================================== sat thuong
void cgame::say(V p, const std::string& s, C c, int size, int icon, int gold) {
    FloatingText f{ s, p, c, .95f, size, icon, s, 1, gold };
    const bool cast = icon == I_BELL || icon == I_HUM || icon == I_METEOR;
    f.rank = icon == I_SHIELD ? 0 : cast || s.rfind("lưng ", 0) == 0 ? 2 : 1;
    // Cung luc, sat nhau, cung noi dung thi gop lai: "miễn ×4", "172 ×5"; tien thuong thi cong don.
    // Nhan "chặn", "giáp" chi giu cai moi nhat: ca hang tru ban vao giap thi mot nhan la du.
    const bool shield = icon == I_SHIELD;
    const auto old = std::find_if(_floats.begin(), _floats.end(), [&](const FloatingText& q) {
        return len(q.p - p) < 150 && (shield ? q.icon == I_SHIELD : q.t > .6f) &&
               (shield || (gold ? q.gold > 0 : !q.gold && q.base == s));
    });
    if (old != _floats.end() && shield) {
        f.p = old->p;
    }
    else if (old != _floats.end()) {
        f.n += old->n;
        f.gold += old->gold;
        f.p = old->p;
        f.t = old->t;
        f.s = gold ? "+" + std::to_string(f.gold) : s + " ×" + std::to_string(f.n);
    }
    else if (_floats.size() >= 40 && f.rank < 2) {
        return;
    }
    f.w = ui::width(f.s, size) + (icon >= 0 ? 36 : 8);
    // Moi chu bay len cung mot toc do, nen luc sinh ra khong de nhau thi mai khong de nhau.
    static const std::vector<V> TRY = [] {
        std::vector<V> v;
        for (int y = -8; y <= 8; ++y) {
            for (int x = -4; x <= 4; ++x) {
                v.push_back({ x * 44.f, y * 17.f });
            }
        }
        std::stable_sort(v.begin(), v.end(), [](V a, V b) { return len(a) < len(b); });
        return v;
    }();
    const V at = f.p;
    const float rise = f.rise();
    // Luot 0 tranh moi chu; luot sau lay cho cua bac thap hon. Bac 2 bo qua luot 0 de dung sat cho xay ra, va con ba
    // luot cuoi tim xa dan ra ca man vi khong duoc phep bo.
    for (int pass = f.rank == 2; pass <= (f.rank == 2 ? 5 : f.rank); ++pass) {
        auto yields = [&](const FloatingText& q) { return q.rank < std::min(pass, 2); };
        for (const V& d : TRY) {
            const V to = at + d * (pass > 2 ? (pass - 2) * 3.f : 1.f);
            f.p.x = std::max(f.w / 2 + 12, std::min(1908 - f.w / 2, to.x));
            f.p.y = std::max(size * .65f + 8 + rise, std::min(1060.f - size / 2, to.y));
            const sf::FloatRect b = f.box(), path = f.path();
            auto hit = [&](const sf::FloatRect& h) { return h.intersects(path); };
            // Nhan ra chieu khong ne o nhac luat: hudZone tu nhuong cho.
            bool ok = !hit(_toastBox) && (cast || !hit(_zoneBox)) && std::none_of(_hud.begin(), _hud.end(), hit);
            for (auto q = _floats.begin(); ok && q != _floats.end(); ++q) {
                ok = q == old || yields(*q) || !q->box().intersects(b);
            }
            if (ok) {
                if (old != _floats.end()) {
                    _floats.erase(old);
                }
                _floats.erase(std::remove_if(_floats.begin(), _floats.end(),
                                             [&](const FloatingText& q) { return yields(q) && q.box().intersects(b); }),
                              _floats.end());
                _floats.push_back(f);
                return;
            }
        }
    }
}

void cgame::flashScreen(C c) {
    if (_time - _flashAt < .4f) {
        return;
    }
    _flashAt = _time;
    fx.flashColor = C(c.r, c.g, c.b, fx.calm ? c.a / 3 : c.a);
    fx.flash = 1;
}

void cgame::lackGold(int cost) {
    _goldShake = .5f;
    deny("Thiếu " + std::to_string(cost - _money) + " vàng");
}

bool cgame::damageEnemy(cenemy& e, int dmg, const V* from, bool ignoreArmour, float armourK, bool quiet) {
    if (!e.canHit()) {
        return false;
    }
    const auto z = from ? e.zoneFrom(*from) : cenemy::SIDE_ZONE;
    const int ar = int(e.armourAt(z) * armourK);
    const V b = e.bodyCentre(), head(b.x, e.barY() - 22);
    V d = from ? b - *from : V(0, -1);
    d /= std::max(1.f, len(d));
    if (z == cenemy::BACK) {
        dmg += dmg * progress().val(UP_BACK) / 100;
    }
    const int eff = ignoreArmour ? dmg : std::max(1, dmg - ar);
    if (quiet) { // dan lien thanh: chi hien so o vien trung cuoi loat
    }
    else if (from && !ignoreArmour) {
        const bool shelled = e.armourAt(cenemy::FRONT) != e.armourAt(cenemy::BACK);
        if (ar * 3 >= dmg) {
            fx.blocked(b, d);
            say(head, eff * 4 <= dmg ? "chặn " + std::to_string(eff) : "giáp " + std::to_string(eff), ui::DIM,
                30, I_SHIELD);
            if (std::abs(_time - _clang) > .15f) {
                _clang = _time;
                SoundManager::playSoundEffect("assets/new/sfx_clang.wav", 40);
            }
        }
        else if (z == cenemy::BACK && shelled) {
            fx.backHit(b, d);
            say(head, "lưng " + std::to_string(eff), ui::YELLOW, 38);
        }
        else if (eff >= std::max(40.f, e.getMaxHealth() * .12f)) {
            say(head, std::to_string(eff), C(255, 236, 170), eff >= 90 ? 40 : 32);
        }
    }
    else if (eff >= std::max(40.f, e.getMaxHealth() * .12f)) {
        say(head, std::to_string(eff), C(255, 200, 130), eff >= 90 ? 40 : 32);
    }
    e.flash();
    const bool dead = e.takeDamage(eff, true);
    if (dead) {
        onEnemyKilled(e);
    }
    return dead;
}

void cgame::onEnemyKilled(cenemy& e) {
    const int r = e.getMoneyValue();
    _money += r;
    _enemiesDefeated++;
    int horn = 0; // Loa Vong gan nhat an them Am
    for (auto& t : _towers) {
        if (t->getTypeId() == "SpeakerTower" && !t->isSold() && len(t->getPosition() - e.getPosition()) <= t->range()) {
            horn = std::max(horn, t->getLevel());
        }
    }
    gainAm(5.f + horn);
    const V b = e.bodyCentre();
    say({ b.x, e.barY() - 22 }, "+" + std::to_string(r), ui::YELLOW, 32, -1, r);
    fx.coin(b);
    if (r >= 80) {
        for (int i = -1; i < 2; i += 2) {
            fx.coin(b + V(i * 26.f, 10));
        }
    }
    fx.poof(b, _availableEnemyTypes[e.getTypeIndex()].color);
    if (e.getKind() == EnemyType::SPLITTER) {
        const EnemyType& kind = _availableEnemyTypes[e.getTypeIndex()];
        for (int k = 0; k < 2; ++k) {
            _pendingSpawns.push_back({ kind.child, std::max(1.f, e.travelled() - 14 + k * 28), kind.childK });
        }
    }
    onMachineKilled(e);
    if (e.hitRadius() > 30) {
        fx.shake(6);
        fx.poof(b, C(188, 173, 159, 200));
    }
    SoundManager::playSoundEffect("assets/enemy_explode.ogg");
}

void cgame::applySplashDamage(const V& c, float r, int dmg, int skip, bool ignore, bool air) {
    if (r > 0) {
        for (auto& e : _enemies) {
            if (e.canHit() && e.getId() != skip && (air || !e.isFlying()) && len(e.getPosition() - c) <= r) {
                // Chi Mua Lua bo qua giap; Than Lan Than chiu lua nen an nua.
                damageEnemy(e, ignore && e.getKind() == EnemyType::LAVAPROOF ? dmg / 2 : dmg, nullptr, ignore);
            }
        }
    }
}

void cgame::zapChain(V muzzle, V tower, cenemy* t, int dmg, int jumps, int level) {
    std::set<int> hit;
    V from = muzzle;
    float k = 1;
    for (int i = 0; i < jumps && t; ++i, k *= .8f) {
        const V p = t->bodyCentre();
        fx.zap(from, p, level > 1 && i == 0);
        fx.zapHit(p);
        hit.insert(t->getId());
        damageEnemy(*t, int(dmg * k), &tower, false, .5f);
        from = p;
        t = nullptr;
        float best = 125;
        for (auto& e : _enemies) {
            if (e.canHit() && !hit.count(e.getId())) {
                const float d = len(e.bodyCentre() - from);
                if (d < best) {
                    best = d;
                    t = &e;
                }
            }
        }
    }
}

void cgame::updateBullets(sf::Time dt) {
    const bool trail = Fx::tick(_trailT, dt.asSeconds());
    for (auto& b : _bullets) {
        if (!b.isActive()) {
            continue;
        }
        if (b.getTargetId() != -1) {
            for (auto& e : _enemies) {
                if (e.getId() == b.getTargetId()) {
                    if (e.canHit()) {
                        b.steerTowards(e.bodyCentre(), dt);
                    }
                    break;
                }
            }
        }
        if (b.kind == cbullet::MISSILE) {
            retarget(b);
        }
        b.update(dt);
        const V p = b.getPosition();
        const bool far = b.kind == cbullet::BOLT && len(p - b.origin) > 560;
        if (far) {
            b.setActive(false);
        }
        if (!trail && !far) {
            continue;
        }
        if (b.kind == cbullet::ARROW) {
            fx.arrowTrail(p, b.dir());
        }
        else if (b.kind == cbullet::SHELL) {
            fx.shellTrail(p);
        }
        else if (b.kind == cbullet::ICE) {
            fx.iceTrail(p);
        }
        else if (b.kind == cbullet::MISSILE) {
            fx.missileTrail(p, b.dir());
        }
        else {
            fx.boltTrail(b.trail, p); // noi tu diem ve truoc nen vet lien net
            b.trail = p;
        }
    }
}

void cgame::handleCollisions() {
    for (auto& b : _bullets) {
        if (!b.canCollide()) {
            continue;
        }
        const V p = b.getPosition();
        for (auto& e : _enemies) {
            if (!e.canHit() || (b.kind == cbullet::SHELL && e.isFlying())) {
                continue;
            }
            const V c = e.bodyCentre();
            if (b.kind == cbullet::BOLT) { // xuyen: xet ca doan bay trong khung nay
                if (std::count(b.hits.begin(), b.hits.end(), e.getId())) {
                    continue;
                }
                const V d = p - b.last;
                const float l2 = std::max(1.f, d.x * d.x + d.y * d.y),
                            k = std::max(0.f, std::min(1.f, ((c - b.last).x * d.x + (c - b.last).y * d.y) / l2));
                if (len(b.last + d * k - c) > e.hitRadius() + 4) {
                    continue;
                }
                b.hits.push_back(e.getId());
                fx.splinters(c, b.dir());
                damageEnemy(e, b.getDamage(), &b.origin);
                if ((int)b.hits.size() >= b.pierce) {
                    fx.boltTrail(b.trail, p); // doan cuoi, tu nhip ve truoc toi cho dung
                    b.setActive(false);
                    break;
                }
                continue;
            }
            if (len(p - c) > e.hitRadius()) {
                continue;
            }
            b.setActive(false);
            const int id = e.getId();
            if (b.kind == cbullet::ICE) {
                fx.iceHit(c, b.getSplashRadius());
                for (auto& q : _enemies) {
                    if (q.canHit() &&
                        (q.getId() == id || len(q.getPosition() - e.getPosition()) <= b.getSplashRadius())) {
                        q.slow(b.slowK, b.slowT);
                    }
                }
                damageEnemy(e, b.getDamage(), &b.origin);
            }
            else if (b.kind == cbullet::MISSILE) { // dau dan nho: quai bo chi an nua
                fx.blast(c, 34);
                damageEnemy(e, e.isFlying() ? b.getDamage() : b.getDamage() / 2, &b.origin);
                soundEvery("assets/new/sfx_blast.wav", 45, .07f);
            }
            else if (b.kind == cbullet::SHELL) {
                fx.explode(c, b.getSplashRadius());
                damageEnemy(e, b.getDamage(), &b.origin);
                applySplashDamage(e.getPosition(), b.getSplashRadius(), b.getDamage(), id, false, false);
            }
            else {
                fx.arrowHit(c, b.dir());
                damageEnemy(e, b.getDamage(), &b.origin);
            }
            break;
        }
    }
}

// ===================================================================== ky nang
bool cgame::castReady(Cast c) const {
    return c == BELL  ? _am >= 100 && _event != EV_SILENT
           : c == HUM ? _am >= 60 && _event != EV_SILENT
                      : c == FIRE && _fireCd <= 0;
}

float cgame::castRadius(Cast c) const {
    return c == BELL ? BELL_R * (1 + progress().val(UP_RADIUS) / 100.f) : c == HUM ? HUM_R : FIRE_R;
}

// Dang gia bao nhieu neu dung ky nang tai p; n = so muc tieu that su an.
float cgame::castWorth(Cast c, V p, int* n) const {
    const float r = castRadius(c), burn = std::max(1.f, (float)fireDamage());
    float k = 0;
    int m = 0;
    if (c == HUM) {
        for (auto& t : _towers) {
            if (len(t->getPosition() - p) <= r && !t->isBusy()) {
                ++m;
                k += t->stun > 0 ? 4 : t->getCurrentState() == cbasictower::ATTACKING ? 2.f : .1f;
            }
        }
    }
    else {
        for (auto& e : _enemies) {
            if (len(e.getPosition() - p) > r || !(c == BELL ? e.canRing() && !jammed(e) : e.canHit())) {
                continue;
            }
            ++m;
            k += c == FIRE ? std::min(1.f, .15f + e.getHealth() / burn) : _availableEnemyTypes[e.getTypeIndex()].boss ? 3.f : 1.f;
        }
    }
    if (n) {
        *n = m;
    }
    return k;
}

bool cgame::overHud(V p) const {
    auto in = [&](const sf::FloatRect& r) { return r.contains(p); };
    return !sf::FloatRect(0, 0, 1920, 1080).contains(p) || std::any_of(_hud.begin(), _hud.end(), in);
}

// Con tro dang chi vao cho co muc tieu thi nghe nguoi choi; khong thi tu tim cho dong nhat, bang nhau thi gan cong nhat.
bool cgame::castSpot(Cast c, bool atCursor, V& p) const {
    if (atCursor && !overHud(_in.m) && castWorth(c, _in.m) > 0) {
        p = _in.m;
        return true;
    }
    float best = 0;
    auto tryAt = [&](V q, float tie) {
        const float k = castWorth(c, q);
        if (k > 0 && k + tie > best) {
            best = k + tie;
            p = q;
        }
    };
    if (c == HUM) {
        for (auto& t : _towers) {
            tryAt(t->getPosition(), 0);
        }
        return best >= 2; // khong tru nao dang ban hay te liet thi giu Am lai
    }
    for (auto& e : _enemies) {
        if (e.isAlive()) {
            tryAt(e.getPosition(), std::min(.5f, e.travelled() * 1e-4f));
        }
    }
    return best > 0;
}

void cgame::quickCast(Cast c, bool atCursor) {
    if (!castReady(c)) {
        _castShake[c] = .4f;
        SoundManager::playSoundEffect("assets/new/sfx_deny.wav", 45);
        deny(c == FIRE             ? "Mưa Lửa còn " + std::to_string(int(_fireCd) + 1) + " giây"
             : _event == EV_SILENT ? "Đêm Lặng: không gõ được chuông"
                                   : "Thiếu " + std::to_string((c == BELL ? 100 : 60) - int(_am)) + " Âm");
        return;
    }
    V p;
    if (!castSpot(c, atCursor, p)) {
        _castShake[c] = .4f;
        SoundManager::playSoundEffect("assets/new/sfx_deny.wav", 45);
        const bool any = std::any_of(_enemies.begin(), _enemies.end(), [](const cenemy& e) { return e.isAlive(); });
        deny(c == HUM    ? "Chưa trụ nào đang bắn, giữ Âm lại"
             : !any      ? "Chưa có quái trên đường"
             : c == BELL ? "Không con nào nghe được chuông lúc này"
                         : "Quái đang nấp, chưa trúng được");
        return;
    }
    int n = 0;
    castWorth(c, p, &n);
    castAt(c, p);
    _castGlow[c] = .35f;
    // Tren mep vong, de khong che con nao dang quay dau.
    say({ p.x, p.y - castRadius(c) - 26 }, c == HUM ? std::to_string(n) + " trụ" : "Trúng " + std::to_string(n) + " quái",
        ui::CREAM, 34, c == BELL ? I_BELL : c == HUM ? I_HUM : I_METEOR);
    if (p != _in.m) { // vet sang tu nut toi cho roi, de mat tim ra ngay
        fx.streak({ 84.f + (c - 1) * 110, 980 }, p,
                  c == BELL  ? C(255, 214, 120)
                  : c == HUM ? C(140, 240, 180)
                             : C(255, 150, 70));
    }
}

// Mot tieng chuong: moi con trong vong quay dau.
void cgame::ringBell(V p, float r, bool tell) {
    std::vector<bool> deaf; // xet nhieu song truoc: Pha Song quay dau trong chinh tieng nay van che duoc dong bon
    for (auto& e : _enemies) {
        deaf.push_back(jammed(e));
    }
    int jams = 0;
    for (size_t i = 0; i < _enemies.size(); ++i) {
        cenemy& e = _enemies[i];
        if (!e.isAlive() || len(e.getPosition() - p) > r) {
            continue;
        }
        if (deaf[i]) {
            ++jams;
        }
        else if (!e.ring(3) && tell) {
            say({ e.getPosition().x, e.barY() - 22 }, "miễn", ui::DIM, 32, I_MUTE);
        }
    }
    for (auto& e : _enemies) { // mot nhan cho ca dam, dat o chiec xe gay nhieu
        if (jams && tell && e.isAlive() && e.getKind() == EnemyType::JAMMER && len(e.getPosition() - p) <= r + 130) {
            say({ e.getPosition().x, e.barY() - 22 }, "nhiễu sóng ×" + std::to_string(jams), ui::DIM, 32, I_JAM);
            break;
        }
    }
}

void cgame::castAt(Cast c, V p) {
    if (!castReady(c)) {
        return;
    }
    if (c == BELL) {
        _am -= 100;
        const float r = castRadius(BELL);
        fx.bell(p, r);
        SoundManager::playSoundEffect("assets/new/sfx_bell.wav");
        ringBell(p, r, true);
        float t = .35f;
        for (auto& q : _towers) { // Loa Vong nhai lai tieng chuong, cai nay noi cai kia
            if (q->getTypeId() == "SpeakerTower" && !q->isBusy() && q->stun <= 0) {
                _echoes.push_back({ q->getPosition(), q->range(), t });
                t += .12f;
            }
        }
        ++_bellsUsed;
    }
    else if (c == HUM) {
        _am -= 60;
        fx.hum(p, HUM_R);
        SoundManager::playSoundEffect("assets/new/sfx_bell.wav", 60);
        for (auto& t : _towers) {
            if (len(t->getPosition() - p) <= HUM_R) {
                t->haste = 6;
                t->stun = 0;
                fx.levelUp(t->getPosition());
            }
        }
    }
    else {
        _fireCd = 25.f - progress().val(UP_FIRE);
        std::uniform_real_distribution<float> a(0, 6.28f), r(0, FIRE_R * .8f);
        fx.meteor(p, .4f);
        for (int i = 0; i < 6; ++i) {
            const float q = a(_rng), w = r(_rng);
            fx.meteor(p + V(std::cos(q) * w, std::sin(q) * w * .8f), .45f + i * .07f);
        }
        _strikes.push_back({ p, .42f });
        SoundManager::playSoundEffect("assets/new/sfx_boom.wav", 80);
    }
}

// ===================================================================== cap nhat
void cgame::updateEnemies(float dt) {
    const bool burn = stepLava(dt);
    for (auto& e : _enemies) {
        if (!e.isActive()) {
            continue;
        }
        e.update(sf::seconds(dt));
        zoneAndSkill(e, dt, burn);
        machineSkill(e, dt);
        if (e.isAlive() && e.getKind() == EnemyType::HEALER && !e.isReversed() && (e.skill += dt) > 1.5f) {
            e.skill = 0;
            bool any = false;
            for (auto& q : _enemies) {
                if (&q != &e && q.isAlive() && q.getHealth() < q.getMaxHealth() &&
                    len(q.getPosition() - e.getPosition()) < 120) {
                    q.heal(q.getMaxHealth() * .04f);
                    fx.mend(q.bodyCentre());
                    any = true;
                }
            }
            if (any) {
                fx.heal(e.bodyCentre(), 120);
            }
        }
        if (e.isAlive() && e.getKind() == EnemyType::GOLEM && (e.skill += dt) > 7) {
            e.skill = 0;
            fx.stomp(e.getPosition() + V(0, 60), 170);
            SoundManager::playSoundEffect("assets/new/sfx_boom.wav", 70);
            for (auto& t : _towers) {
                if (len(t->getPosition() - e.getPosition()) < 180) {
                    t->stun = 2;
                }
            }
        }
        if (e.hasReachedEnd()) {
            const V g(std::max(60.f, std::min(1860.f, e.getPosition().x)), e.getPosition().y);
            _lives = std::max(0, _lives - e.getLivesCost());
            _leaks[e.getTypeIndex()]++;
            // Vien giu nguyen do dam lau hon khoang cach giua hai con lot lien tiep, nen khong nhap nhay.
            _leakT = fx.calm ? 1.5f : .9f;
            if (!fx.calm) {
                flashScreen(C(220, 40, 40, 30));
            }
            _heartShake = .6f;
            fx.leak(g);
            say(g + V(g.x > 960 ? -90 : 90, 60), "-" + std::to_string(e.getLivesCost()) + " mạng", ui::RED, 48,
                I_HEART);
            SoundManager::playSoundEffect("assets/life_lost.ogg");
            e.setActive(false);
            if (_lives <= 0) {
                _isGameOver = true;
                _levelIsActive = false;
                SoundManager::playLoseMusic();
                return;
            }
        }
    }
}

void cgame::cleanupInactiveObjects() {
    _enemies.erase(
        std::remove_if(_enemies.begin(), _enemies.end(), [](const cenemy& e) { return e.isReadyForRemoval(); }),
        _enemies.end());
    _bullets.erase(std::remove_if(_bullets.begin(), _bullets.end(), [](const cbullet& b) { return !b.isActive(); }),
                   _bullets.end());
    if (_selected && _selected->isPendingRemoval()) {
        _selected = nullptr;
    }
    const size_t before = _towers.size();
    _towers.erase(std::remove_if(_towers.begin(), _towers.end(),
                                 [](const std::unique_ptr<cbasictower>& t) { return t->isPendingRemoval(); }),
                  _towers.end());
    if (_towers.size() != before) {
        refreshHarmony();
    }
    for (auto& s : _pendingSpawns) {
        addEnemy(s.type, s.hpK, s.at);
    }
    _pendingSpawns.clear();
}

// Mot khung ve co the dai (keo cua so, dia ngu): cat con 0,1 giay, roi chia thanh buoc <= 1/30 giay de quai khong nhay
// coc va ten khong xuyen qua dich.
void cgame::update(sf::Time real) {
    if (_isPaused || isGameOver() || !_map) {
        return;
    }
    const float rdt = std::max(0.f, std::min(.1f, real.asSeconds()));
    _time += rdt;
    for (float* t : { &_leakT, &_denyT, &_goldShake, &_heartShake, &_goldBump, &_sellArm, &_castShake[BELL],
                      &_castShake[HUM], &_castShake[FIRE], &_castGlow[BELL], &_castGlow[HUM], &_castGlow[FIRE] }) {
        *t = std::max(0.f, *t - rdt);
    }
    if (fx.coinsArrived()) {
        _goldBump = .18f;
    }
    // Dang chon the su kien: dung gio.
    if (!_eventChoices.empty()) {
        fx.update(rdt);
        return;
    }
    _toastT = std::max(0.f, _toastT - rdt);
    _bannerT = std::max(0.f, _bannerT - rdt);
    const float dt = rdt * (1 + _speedStep);
    fx.update(dt);
    for (auto& f : _floats) {
        f.t -= rdt;
        f.p.y -= FloatingText::SPEED * rdt;
    }
    _floats.erase(std::remove_if(_floats.begin(), _floats.end(), [](FloatingText& f) { return f.t <= 0; }),
                  _floats.end());
    if (!_waveInProgress) {
        ensurePendingWave();
    }
    const int n = std::max(1, int(std::ceil(dt * 30 - .001f)));
    for (int i = 0; i < n && !isGameOver() && _eventChoices.empty(); ++i) {
        step(dt / n);
    }
}

// Giong To: set danh mot con quai ngau nhien, bo qua giap.
void cgame::stormStrike() {
    std::vector<cenemy*> v;
    for (auto& e : _enemies) {
        if (e.canHit()) {
            v.push_back(&e);
        }
    }
    if (v.empty()) {
        return;
    }
    cenemy& e = *v[_rng() % v.size()];
    const V p = e.bodyCentre();
    fx.zap(p + V(60, -700), p, true);
    fx.zapHit(p);
    flashScreen(C(200, 220, 255, 70));
    damageEnemy(e, int(80 * hpScale(_currentWave)), nullptr, true);
}

// Het quai trong dot: thuong vang, roi thang man hoac vao luc nghi.
void cgame::finishWave() {
    _bullets.clear();
    _waveInProgress = false;
    const int bonus = 30 + _currentWave * 12 + (_event == EV_SILENT ? 80 : 0);
    _money += bonus;
    say({ 960, 330 }, "Sạch đợt " + std::to_string(_currentWave) + "! +" + std::to_string(bonus) + " vàng", ui::YELLOW,
        56);
    for (int i = 0; i < 5; ++i) {
        fx.coin({ 860 + i * 50.f, 340 });
    }
    _event = EV_NONE;
    for (auto& t : _towers) {
        t->rangeK = 1;
    }
    if (_currentWave >= totalWavesForCurrentMap()) {
        _levelWon = true;
        _levelIsActive = false;
        return;
    }
    _inIntermission = true;
    _intermissionTimer = sf::seconds(12);
    offerEvent();
}

void cgame::step(float dt) {
    const sf::Time sdt = sf::seconds(dt);
    if (_levelIsActive) {
        _levelTime += sdt;
    }
    _fireCd = std::max(0.f, _fireCd - dt);
    for (auto& s : _strikes) {
        if ((s.t -= dt) <= 0) {
            applySplashDamage(s.p, FIRE_R, fireDamage(), -1, true, true);
            kindleLava(s.p, FIRE_R);
        }
    }
    _strikes.erase(std::remove_if(_strikes.begin(), _strikes.end(), [](Strike& s) { return s.t <= 0; }),
                   _strikes.end());
    if (_inIntermission) {
        _intermissionTimer -= sdt;
        if (_intermissionTimer <= sf::Time::Zero) {
            _inIntermission = false;
            startNextWave();
        }
    }
    else if (_waveInProgress) {
        if (_event != EV_STORM) {
            gainAm(dt);
        }
        if (_event == EV_STORM && (_bolt += dt) > 3) {
            _bolt = 0;
            stormStrike();
        }
        _timeSinceLastSpawn += sdt;
        if (_timeSinceLastSpawn >= _spawnInterval && _enemiesSpawnedThisWave < _enemiesPerWave) {
            spawnEnemy();
            _timeSinceLastSpawn = sf::Time::Zero;
        }
        if (_enemiesSpawnedThisWave >= _enemiesPerWave && _enemies.empty() && _pendingSpawns.empty()) {
            finishWave();
            if (_levelWon) {
                return;
            }
        }
    }
    updateEnemies(dt);
    stepArms(dt);
    if (_isGameOver) {
        return;
    }
    for (auto& t : _towers) {
        t->update(sdt, _enemies, _bullets);
    }
    updateBullets(sdt);
    handleCollisions();
    cleanupInactiveObjects();
}

// ===================================================================== thao tac
bool cgame::canBuildAt(sf::Vector2i c) const {
    static const sf::FloatRect HUD[] = { { 16, 16, 428, 136 },
                                         { 444, 16, 1284, 150 },
                                         { 16, 890, 356, 174 },
                                         { 662, 908, 596, 156 },
                                         { 1572, 960, 332, 104 } };
    for (auto& h : HUD) {
        if (h.contains(c.x * 60 + 30.f, c.y * 60 + 30.f)) {
            return false; // o nam duoi HUD thi khong nhin thay tru, khong bam duoc
        }
    }
    if (!_map || !_map->isBuildable(c.y, c.x)) {
        return false;
    }
    for (auto& t : _towers) {
        if (_map->getGridCoordinates(t->getPosition()) == c) {
            return false;
        }
    }
    return true;
}

void cgame::selectTowerToBuild(const std::string& t) {
    if (_placing == t) {
        _placing.clear();
        return;
    }
    const int c = towerCost(t);
    if (_money < c) {
        lackGold(c);
        return;
    }
    _placing = t;
    _selected = nullptr;
}

bool cgame::tryBuild(const std::string& type, sf::Vector2i c) {
    const int cost = towerCost(type);
    if (_money < cost || !canBuildAt(c)) {
        return false;
    }
    const cpoint p = _map->getPixelPosition((float)c.y, (float)c.x, PositionContext::TowerPlacement);
    _towers.push_back(makeTower(this, type, _towerBlueprints.at(type)[0], p, nextTowerId++));
    _towers.back()->restoreInvestment(cost);
    if (_event == EV_FOG && _waveInProgress) {
        _towers.back()->rangeK = .85f;
    }
    _money -= cost;
    fx.build(p.toVector2f());
    refreshHarmony();
    SoundManager::playSoundEffect("assets/tower_place.ogg");
    return true;
}

void cgame::upgradeSelected() {
    if (!_selected || !_selected->canUpgrade() || _selected->isBusy()) {
        return;
    }
    const int c = _selected->getUpgradeCost();
    if (_money < c) {
        lackGold(c);
        return;
    }
    _money -= c;
    _selected->upgrade();
    fx.levelUp(_selected->getPosition());
    SoundManager::playSoundEffect(_selected->paidLevel() > 2 ? "assets/new/sfx_up3.wav" : "assets/new/sfx_up2.wav");
}

// Bam lan dau chi hoi "Chắc chưa?", bam lan hai trong 2,5 giay moi ban.
void cgame::sellSelected() {
    if (!_selected || _selected->isBusy()) {
        return;
    }
    if (_sellArm <= 0) {
        _sellArm = 2.5f;
        return;
    }
    _sellArm = 0;
    const int v = _selected->getSellValue();
    _money += v;
    say(_selected->getPosition(), "+" + std::to_string(v), ui::YELLOW, 40, I_COIN);
    fx.build(_selected->getPosition());
    fx.coin(_selected->getPosition());
    _selected->sell();
    _selected = nullptr;
    refreshHarmony();
    SoundManager::playSoundEffect("assets/tower_sell.ogg");
}

void cgame::cycleSpeed() {
    _speedStep = (_speedStep + 1) % 3;
}

bool cgame::cancelPendingAction() {
    if (!_eventChoices.empty()) {
        chooseEvent(-1);
        return true;
    }
    const bool had = !_placing.empty() || _selected || !_instructionsDismissed;
    _placing.clear();
    _selected = nullptr;
    _instructionsDismissed = true;
    return had;
}

void cgame::handleInput(const sf::Event& ev, sf::RenderWindow& window) {
    if (isGameOver() || !_map) {
        return;
    }
    if (ev.type == sf::Event::MouseMoved) {
        _in.m = window.mapPixelToCoords({ ev.mouseMove.x, ev.mouseMove.y });
    }
    if (ev.type == sf::Event::KeyPressed) {
        handleKey(ev.key.code);
        return;
    }
    if (ev.type != sf::Event::MouseButtonPressed) {
        return;
    }
    _in.m = window.mapPixelToCoords({ ev.mouseButton.x, ev.mouseButton.y });
    if (ev.mouseButton.button == sf::Mouse::Right) {
        cancelPendingAction();
    }
    else if (ev.mouseButton.button == sf::Mouse::Left) {
        handleClick();
    }
}

void cgame::handleKey(sf::Keyboard::Key k) {
    if (k == sf::Keyboard::Escape) {
        cancelPendingAction();
        return;
    }
    if (!_eventChoices.empty()) {
        if (k == sf::Keyboard::Num1 || k == sf::Keyboard::Num2) {
            chooseEvent(k - sf::Keyboard::Num1);
        }
        return;
    }
    if (!_instructionsDismissed && (k == sf::Keyboard::Q || k == sf::Keyboard::W || k == sf::Keyboard::R)) {
        _instructionsDismissed = true; // the mo man con mo: chi dong the, chua ra chieu
        return;
    }
    if (k == sf::Keyboard::N) {
        requestNextWave();
    }
    else if (k == sf::Keyboard::Space) {
        cycleSpeed();
    }
    else if (k == sf::Keyboard::Q) {
        quickCast(BELL, true);
    }
    else if (k == sf::Keyboard::W) {
        quickCast(HUM, true);
    }
    else if (k == sf::Keyboard::R) {
        quickCast(FIRE, true);
    }
    else if (k >= sf::Keyboard::Num1 && k <= sf::Keyboard::Num5) {
        selectTowerToBuild(towerOrder(_kit)[k - sf::Keyboard::Num1]);
    }
    else if (k == sf::Keyboard::U) {
        upgradeSelected();
    }
    else if (k == sf::Keyboard::X) {
        sellSelected();
    }
    else {
        _instructionsDismissed = true;
    }
}

// Bam trai tai _in.m. Click roi vao HUD chi duoc ghi nho (_in.click), HUD xu ly o lan ve ke tiep.
void cgame::handleClick() {
    if (!_eventChoices.empty()) {
        _in.click = true;
        return;
    }
    if (!_instructionsDismissed) {
        _instructionsDismissed = true;
        return;
    }
    for (auto& r : _hud) {
        if (r.contains(_in.m)) {
            _in.click = true;
            return;
        }
    }
    const sf::Vector2i cell = _map->getGridCoordinates(_in.m);
    if (!_placing.empty()) {
        if (!tryBuild(_placing, cell)) {
            const int c = towerCost(_placing);
            if (_money < c) {
                lackGold(c);
            }
            else {
                fx.cross(_in.m);
                bool own = false;
                for (auto& t : _towers) {
                    own |= _map->getGridCoordinates(t->getPosition()) == cell;
                }
                deny(own ? "Ô này đã có trụ" : "Không xây được ở đây");
            }
        }
        else if (!sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) || _money < towerCost(_placing)) {
            _placing.clear();
        }
        return;
    }
    _selected = nullptr;
    _sellArm = 0;
    for (auto& t : _towers) {
        if (_map->getGridCoordinates(t->getPosition()) == cell ||
            _map->getGridCoordinates(t->getPosition() - V(0, 60)) == cell) {
            _selected = t.get();
            if (_map->getGridCoordinates(t->getPosition()) == cell) {
                break;
            }
        }
    }
}

// ===================================================================== ve the gioi
// Mui ten chu V, co vien toi de doc duoc tren da sang lan da toi.
void cgame::chevron(sf::RenderTarget& t, V p, V d, float s, C c) {
    const V n(-d.y, d.x);
    static sf::VertexArray va(sf::Quads);
    va.clear();
    const float w[2] = { s * .62f, s * .36f };
    const C k[2] = { C(12, 15, 42, c.a), c };
    for (int q = 0; q < 2; ++q) {
        for (float sd : { -1.f, 1.f }) {
            const V tip = p + d * (s * .5f), wing = p - d * (s * .3f) + n * (sd * s * .82f), u = d * (w[q] * .5f),
                    ex = q ? V() : (n * sd - d * .5f) * 3.f;
            va.append({ tip + u + (q ? V() : d * 3.f), k[q] });
            va.append({ wing + u + ex, k[q] });
            va.append({ wing - u + ex, k[q] });
            va.append({ tip - u - (q ? V() : d * 3.f), k[q] });
        }
    }
    t.draw(va);
}

void cgame::renderPath(sf::RenderTarget& t) {
    const bool place = !_placing.empty();
    if (!place && _waveInProgress) {
        return;
    }
    V tower;
    float R = 0;
    bool ok = false, air = true;
    if (place) {
        const sf::Vector2i c = _map->getGridCoordinates(_in.m);
        tower = _map->getPixelPosition((float)c.y, (float)c.x, PositionContext::TowerPlacement).toVector2f();
        R = _towerBlueprints.at(_placing)[0].range;
        ok = canBuildAt(c);
        air = towerInfo(_placing).air;
    }
    const float gap = place ? 48.f : 96.f, R0 = place ? _towerBlueprints.at(_placing)[0].minRange : 0;
    auto draw = [&](const std::vector<cpoint>& path, bool sky) {
        float at = place ? 24 : std::fmod(_time * 80, gap), done = 0;
        for (size_t i = 1; i < path.size(); ++i) {
            const V a = path[i - 1].toVector2f(), b = path[i].toVector2f();
            const float l = len(b - a);
            if (l < 1) {
                continue;
            }
            const V d = (b - a) / l;
            for (; at < done + l; at += gap) {
                const V p = a + d * (at - done);
                C c = sky ? C(120, 226, 255, 215) : C(255, 240, 205, 215);
                float s = 24;
                if (place) {
                    const V q = tower - p;
                    const float k = len(q);
                    if (!ok || k > R || k < std::max(1.f, R0) || (sky && !air) || (!sky && _map->zoneAt(p) == cmap::TUNNEL)) {
                        c = sky ? C(120, 226, 255, 175) : C(200, 206, 226, 90); // duong bay van phai doc duoc tren container
                        s = sky ? 20.f : 16.f;
                    }
                    else {
                        const float dot = (q.x * d.x + q.y * d.y) / k;
                        s = 26;
                        c = sky           ? C(120, 226, 255)
                            : dot < -.45f ? C(255, 205, 70)
                            : dot > .45f  ? C(120, 170, 240)
                                          : C(241, 246, 240, 220);
                    }
                }
                chevron(t, p, d, s, c);
            }
            done += l;
        }
    };
    draw(_map->getEnemyPath(), false);
    // Tuyen bay rieng: hien khi dot ke co quai bay, hoac khi dang dat tru.
    if (_map->hasAirPath() && (place || std::any_of(_pendingWaveQueue.begin(), _pendingWaveQueue.end(),
                                                    [&](int k) { return _availableEnemyTypes[k].flying; }))) {
        draw(_map->getAirPath(), true);
    }
}

void cgame::renderWorld() {
    if (!_rtReady) {
        _rtReady = _world.create(1920, 1080) && _light.create(960, 540);
        _light.setSmooth(true);
    }
    sf::RenderTarget& t = _world;
    // Nen khong doi trong tran: ve mot lan.
    if (!_groundReady) {
        _groundReady = _ground.create(1920, 1080);
        _ground.clear();
        _map->render(_ground);
        _ground.display();
    }
    t.draw(sf::Sprite(_ground.getTexture()), sf::BlendNone);
    renderZones(t);
    fx.ground(t);
    if (_placing.empty()) {
        renderPath(t);
    }
    // Dang dat tru: to sang cac o xay duoc.
    else {
        static sf::VertexArray va(sf::Quads);
        va.clear();
        auto box = [&](float x, float y, float w, float h, C k) {
            for (const V& p : { V(x, y), V(x + w, y), V(x + w, y + h), V(x, y + h) }) {
                va.append({ p, k });
            }
        };
        const C k(170, 255, 170, 210), edge(12, 15, 42, 150); // vien toi de goc sang doc duoc tren dat vang va tuyet
        for (int r = 0; r < 18; ++r) {
            for (int c = 0; c < 32; ++c) {
                if (canBuildAt({ c, r })) {
                    const float x = c * 60.f + 5, y = r * 60.f + 5;
                    box(x + 4, y + 4, 42, 42, C(120, 230, 130, 44));
                    for (int q = 0; q < 4; ++q) {
                        const float X = x + (q % 2) * 38, Y = y + (q / 2) * 38, h = q / 2 ? Y + 8 : Y,
                                    v = q % 2 ? X + 8 : X;
                        box(X - 2, h - 2, 16, 8, edge);
                        box(v - 2, Y - 2, 8, 16, edge);
                        box(X, h, 12, 4, k);
                        box(v, Y, 4, 12, k);
                    }
                }
            }
        }
        t.draw(va);
    }

    // Quai va tru ve chung mot danh sach, xep theo do sau (y cua chan).
    struct D {
        float y;
        cenemy* e;
        cbasictower* t;
        const cmap::Top* top;
    };

    std::vector<D> v;
    for (auto& e : _enemies) {
        float y = e.getRenderDepth();
        if (e.isFlying()) {
            y += 40;
            for (auto& q : _map->tops) { // bay tren noc ham, khong chui xuong duoi
                const float x = e.getPosition().x - q.p.x;
                y = x > -60 && x < ui::tex(q.png).getSize().x * 2 + 60 ? std::max(y, q.y + 1) : y;
            }
        }
        v.push_back({ y, &e, nullptr, nullptr });
    }
    for (auto& q : _towers) {
        v.push_back({ q->getPosition().y + 8, nullptr, q.get(), nullptr });
    }
    for (auto& q : _map->tops) {
        v.push_back({ q.y, nullptr, nullptr, &q });
    }
    renderArms(t, true);
    std::stable_sort(v.begin(), v.end(), [](const D& a, const D& b) { return a.y < b.y; });
    for (auto& d : v) {
        if (d.top) {
            sf::Sprite s(ui::tex(d.top->png));
            s.setPosition(d.top->p);
            s.setScale(2, 2);
            t.draw(s);
        }
        else {
            d.e ? d.e->render(t) : d.t->render(t);
        }
    }
    for (auto& e : _enemies) {
        if (e.hidden && e.isAlive()) {
            e.renderGhost(t);
        }
    }
    for (auto& b : _bullets) {
        b.render(t);
    }
    renderArms(t, false);
    fx.draw(t);
    renderLight();
    renderFog();
    fx.glow(t);
    renderOverlay(t);
    _world.display();
}

// Lop sang: tong moi nguon sang ve o nua do phan giai roi nhan len the gioi.
void cgame::renderLight() {
    C amb = _map->ambient;
    bool on = _map->night;
    auto mul = [&](int r, int g, int b) {
        amb = C(amb.r * r / 255, amb.g * g / 255, amb.b * b / 255);
        on = true;
    };
    if (_event == EV_RED) {
        mul(255, 140, 140);
    }
    else if (_event == EV_STORM) {
        mul(150, 165, 200);
    }
    else if (_event == EV_SILENT) {
        mul(150, 150, 210);
    }
    else if (_event == EV_FOG) {
        mul(225, 230, 235);
    }
    if (on) {
        std::vector<Fx::Light> L;
        for (auto& l : _map->lights) {
            const float f = .92f + .08f * std::sin(_time * 5 + l.p.x) * std::sin(_time * 3.1f + l.p.y);
            L.push_back({ l.p, l.r * f, l.c });
        }
        for (auto& e : _enemies) {
            if (e.isAlive()) {
                const EnemyType& k = _availableEnemyTypes[e.getTypeIndex()];
                L.push_back({ e.bodyCentre() - V(0, k.lightR > 0 && k.flying ? 26.f : 0.f),
                              k.lightR > 0 ? k.lightR : e.hitRadius() * 3.4f, k.light });
            }
        }
        for (auto& q : _towers) {
            L.push_back({ q->muzzle(), 110.f + q->getLevel() * 12,
                          q->haste > 0 ? C(150, 255, 190, 230) : towerInfo(q->getTypeId()).light });
        }
        for (auto& b : _bullets) {
            if (b.kind != cbullet::ARROW) {
                L.push_back(
                    { b.getPosition(), 70, b.kind == cbullet::ICE ? C(130, 210, 255, 200) : C(255, 170, 90, 200) });
            }
        }
        fx.addLights(L);
        sf::View vw(sf::FloatRect(0, 0, 1920, 1080));
        _light.setView(vw);
        _light.clear(amb);
        for (auto& l : L) {
            Fx::drawLight(_light, l.p, l.r, l.c, sf::BlendAdd);
        }
        _light.display();
        sf::Sprite s(_light.getTexture());
        s.setScale(2, 2);
        _world.draw(s, sf::BlendMultiply);
        for (auto& l : _map->lights) {
            if (l.r > 100) {
                Fx::drawLight(_world, l.p, l.r * .32f, C(l.c.r, l.c.g, l.c.b, 70), sf::BlendAdd);
            }
        }
    }
}

// Suong: nhieu lien mach troi hai lop.
void cgame::renderFog() {
    const C fog = _event == EV_FOG ? C(200, 214, 226, 105) : _map->fog;
    if (!fog.a) {
        return;
    }
    static sf::Texture ft;
    static bool ok = [] {
        sf::Image im;
        im.create(128, 128);
        for (int y = 0; y < 128; ++y) {
            for (int x = 0; x < 128; ++x) {
                const float X = x * 6.28318f / 128, Y = y * 6.28318f / 128;
                float v = .5f + .22f * std::sin(X + 2 * std::sin(Y)) + .16f * std::sin(2 * Y + 1.7f * std::sin(X * 2)) +
                          .12f * std::sin(3 * X - 2 * Y);
                v = std::floor(std::max(0.f, std::min(1.f, v)) * 7) / 7;
                im.setPixel(x, y, C(255, 255, 255, sf::Uint8(255 * v * v)));
            }
        }
        bool r = ft.loadFromImage(im);
        ft.setRepeated(true);
        return r;
    }();
    (void)ok;
    for (int i = 0; i < 2; ++i) {
        sf::Sprite s(
            ft, sf::IntRect(int(_time * (9 + i * 7)) + i * 50, i * 37 + int(_time * 2), 200 - i * 40, 114 - i * 20));
        s.setScale(1920.f / (200 - i * 40), 1080.f / (114 - i * 20));
        s.setColor(C(fog.r, fog.g, fog.b, fog.a));
        _world.draw(s);
    }
}

// Vong net dut xoay cham: tam ban tru, vung ky nang.
void cgame::dashedCircle(sf::RenderTarget& t, V c, float r, C col) {
    sf::CircleShape f(r, 60);
    f.setOrigin(r, r);
    f.setPosition(c);
    f.setFillColor(C(col.r, col.g, col.b, 26));
    t.draw(f);
    const int n = std::max(16, int(r * .42f));
    for (int i = 0; i < n; ++i) {
        if (i % 2) {
            const float a = 6.28318f * i / n + _time * .25f;
            ui::rect(t,
                     { std::round((c.x + std::cos(a) * r) / 2) * 2 - 3, std::round((c.y + std::sin(a) * r) / 2) * 2 - 3,
                       6, 6 },
                     col);
        }
    }
}

// Soi noi toi cac tru dang hoa am; tra ve so loai tru noi duoc.
int cgame::harmonyLinks(sf::RenderTarget& t, V p, const std::string& type) {
    std::vector<const cbasictower*> L;
    const int n = harmony(p, type, &L);
    for (auto* q : L) {
        const V a = p + V(0, -16), d = q->getPosition() + V(0, -16) - a;
        const float l = std::max(1.f, len(d));
        for (float s = std::fmod(_time * 40, 18.f); s < l; s += 18) {
            ui::rect(t, { std::round(a.x + d.x * s / l) - 3, std::round(a.y + d.y * s / l) - 3, 6, 6 },
                     C(150, 240, 200, 220));
        }
    }
    return n;
}

// Thanh mau, dau hieu tren dau quai va tru.
void cgame::overlayMarks(sf::RenderTarget& t) {
    for (auto& e : _enemies) {
        e.renderHealthBar(t);
    }
    // Du Am thi danh dau san nhung con se quay dau neu bam Q ngay luc nay.
    const bool bell = castReady(BELL) && _placing.empty() && !overHud(_in.m);
    const float R = castRadius(BELL);
    for (auto& e : _enemies) {
        if (e.isAlive()) {
            const V p = e.bodyCentre() + V(0, -52);
            if (e.isReversed()) {
                if (e.reversedFor() < .5f) {
                    ui::icon(t, I_BELL, p.x + 40, p.y + 34 - e.reversedFor() * 20, 1,
                             C(255, 255, 255, sf::Uint8(255 * std::min(1.f, 3 - e.reversedFor() * 6))));
                }
            }
            else if (bell && len(e.getPosition() - _in.m) <= R) {
                const bool ok = e.canRing() && !jammed(e);
                ui::icon(t, ok ? I_BELL : I_MUTE, p.x, p.y - 4, 1, C(255, 255, 255, ok ? 210 : 150));
            }
        }
    }
    for (auto& q : _towers) {
        if (q->stun > 0) {
            ui::icon(t, I_ROOT, q->getPosition().x, q->getPosition().y - 4, 1.5f);
        }
        else if (q->haste > 0) {
            ui::icon(t, I_HUM, q->getPosition().x, q->getPosition().y - 84 + std::sin(_time * 6) * 4, 1.5f,
                     C(170, 255, 190));
        }
    }
    for (auto& q : _towers) {
        if (q->aim != cbasictower::FIRST && q.get() != _selected) {
            static const char* A[] = { "", "Cuối", "Khỏe", "Gần" };
            const V p = q->getPosition();
            ui::rect(t, { p.x - 28, p.y + 12, 56, 28 }, ui::INK);
            ui::text(t, A[q->aim], p.x, p.y + 25, 24, ui::YELLOW, ui::M, false);
        }
    }
}

// Mui ten do o cong khi quai toi gan.
void cgame::overlayGate(sf::RenderTarget& t) {
    if (gateDanger() <= 0) {
        return;
    }
    const V g = _map->getEnemyPath().back().toVector2f();
    const float x = std::min(1852.f, g.x), y = std::max(150.f, g.y - 92) + std::sin(_time * 12) * 8;
    ui::rect(t, { x - 13, y - 34, 26, 26 }, ui::INK);
    ui::rect(t, { x - 8, y - 30, 16, 24 }, ui::RED);
    sf::CircleShape a(34, 3);
    a.setOrigin(34, 34);
    a.setRotation(180);
    a.setPosition(x, y);
    a.setFillColor(ui::INK);
    t.draw(a);
    a.setRadius(24);
    a.setOrigin(24, 24);
    a.setFillColor(ui::RED);
    t.draw(a);
}

// Tru dang re theo chuot: tam ban, bong tru, muc hoa am.
void cgame::overlayPlacing(sf::RenderTarget& t) {
    const sf::Vector2i c = _map->getGridCoordinates(_in.m);
    const V p = _map->getPixelPosition((float)c.y, (float)c.x, PositionContext::TowerPlacement).toVector2f();
    const bool ok = canBuildAt(c);
    const auto& d = _towerBlueprints.at(_placing)[0];
    dashedCircle(t, p, d.range, ok ? ui::GREEN : ui::RED);
    const int hn = ok ? harmonyLinks(t, p, _placing) : 0;
    sf::Sprite s(getTexture(d.idle_texturePath), { 0, 0, d.frameSize.x, d.frameSize.y });
    s.setOrigin(d.frameSize.x / 2.f, float(d.frameSize.y - d.frameOffsetY));
    s.setPosition(p);
    s.setColor(ok ? C(255, 255, 255, 200) : C(255, 110, 110, 170));
    t.draw(s);
    if (const char* head = towerInfo(_placing).head) {
        ui::sprite(t, head + std::string("1.png"), { 0, 0, 72, 72 }, p.x + 6, p.y + d.muzzleY, 1, s.getColor());
    }
    if (d.minRange > 0) {
        dashedCircle(t, p, d.minRange, ui::RED);
    }
    if (!ok) {
        sf::RectangleShape b({ 54, 8 });
        b.setOrigin(27, 4);
        b.setFillColor(ui::RED);
        b.setPosition(p);
        for (float a : { 45.f, -45.f }) {
            b.setRotation(a);
            t.draw(b);
        }
    }
    if (hn) {
        const std::string s = "Hòa âm +" + std::to_string(int(hn * HARM_K * 100 + .5f)) + "%";
        const float w = ui::width(s, 32);
        const float x = std::max(w / 2 + 20, std::min(1900 - w / 2, p.x)), y = p.y > 160 ? p.y - 128 : p.y + 60;
        ui::rect(t, { x - w / 2 - 12, y - 20, w + 24, 40 }, C(12, 15, 42, 225));
        ui::text(t, s, x, y - 1, 32, C(150, 240, 200), ui::M);
    }
}

// Re chuot len nut ky nang: vong o dung cho no se roi neu bam, va so muc tieu.
void cgame::overlayCast(sf::RenderTarget& t, Cast k) {
    V p;
    if (!castReady(k) || !castSpot(k, false, p)) {
        return;
    }
    const float r = castRadius(k);
    const C c = k == BELL ? ui::YELLOW : k == HUM ? C(140, 240, 180) : C(255, 160, 90);
    dashedCircle(t, p, r, c);
    dashedCircle(t, p, r - 6, c);
    int n = 0;
    castWorth(k, p, &n);
    const std::string s = (k == HUM ? "Vào vòng " : "Trúng ") + std::to_string(n) + (k == HUM ? " trụ" : " quái");
    const float w = ui::width(s, 36), x = std::max(w / 2 + 20, std::min(1900 - w / 2, p.x)),
                y = p.y + r + 34 > 860 ? p.y - r - 30 : p.y + r + 34;
    ui::rect(t, { x - w / 2 - 12, y - 22, w + 24, 44 }, C(12, 15, 42, 215));
    ui::text(t, s, x, y - 1, 36, c, ui::M);
}

void cgame::renderOverlay(sf::RenderTarget& t) {
    if (!_placing.empty()) {
        renderPath(t); // ve sau lop sang de mui ten truoc/lung doc duoc ban dem
    }
    overlayMarks(t);
    overlayArms(t);
    overlayGate(t);
    if (_selected) {
        harmonyLinks(t, _selected->getPosition(), _selected->getTypeId());
        dashedCircle(t, _selected->getPosition(), _selected->range(), ui::CREAM);
        if (_selected->getCurrentLevelData().minRange > 0) {
            dashedCircle(t, _selected->getPosition(), _selected->getCurrentLevelData().minRange, ui::RED);
        }
        if (_selected->canUpgrade()) {
            const auto* n = getTowerNextLevelData(_selected->getTypeId(), _selected->getLevel());
            if (n->range > _selected->range()) {
                dashedCircle(t, _selected->getPosition(), n->range, C(166, 206, 90, 150));
            }
        }
    }
    if (!_placing.empty()) {
        overlayPlacing(t);
    }
    for (int i = 0; i < 3; ++i) {
        if (SPELL[i].contains(_in.m)) {
            overlayCast(t, Cast(i + 1));
        }
    }
}

void cgame::render(sf::RenderWindow& window) {
    if (!_map) {
        return;
    }
    renderWorld();
    const auto vp = window.getViewport(window.getView());
    _world.setSmooth(std::abs(vp.width - 1920) > .5f || std::abs(vp.height - 1080) > .5f);
    sf::Sprite s(_world.getTexture());
    window.draw(s);
    const V o = fx.shakeOffset();
    if (o.x != 0 || o.y != 0) {
        s.setPosition(o);
        window.draw(s);
    }
    ui::begin(window);
    if (!isGameOver()) {
        fx.drawCoins(window); // duoi chu bay va moi bang: dong xu khong che con so nao
        for (auto& f : _floats) {
            const float a = std::min(1.f, f.t / .4f);
            C c = f.c;
            c.a = sf::Uint8(255 * a);
            const float iw = f.icon >= 0 ? 28.f : 0.f, w = f.w - 8 - iw;
            if (f.icon >= 0) { // nhan co icon hay mau xam: lot nen de doc duoc tren thanh mau va chuong nho
                ui::rect(window, f.box(), C(12, 15, 42, sf::Uint8(190 * a)));
                ui::icon(window, f.icon, f.p.x - w / 2, f.p.y, 1, C(255, 255, 255, c.a));
            }
            ui::text(window, f.s, f.p.x - w / 2 + iw / 2, f.p.y, f.size, c, ui::L, false, 2);
        }
    }
    if (!isGameOver()) {
        renderHud(window);
    }
    _in.click = false;
}

// ===================================================================== luu / tai
// Moi dong mot khoa. Ban luu cu (thieu khoa moi) van doc duoc. Ghi ra tep tam roi doi ten, de mat dien giua chung khong
// hong ban luu cu.
bool cgame::saveGame(const std::string& filename) const {
    if (!_map || isGameOver() || _lives <= 0) {
        return false; // tran da xong thi khong con gi de choi tiep
    }
    const std::string tmp = filename + ".tmp";
    std::ofstream f(tmp);
    if (!f) {
        std::cerr << "Khong ghi duoc ban luu: " << filename << std::endl;
        return false;
    }
    f << "map_id " << _currentMapId;
    auto put = [&](const char* k, const auto& v) { f << "\n" << k << " " << v; };
    put("mode", _mode);
    put("branch", _map->branch);
    put("am", _am);
    put("event", _event);
    put("event_done", _eventDoneWave);
    put("fire_cd", _fireCd);
    put("lava", _lavaT);
    put("bells", _bellsUsed);
    put("lives", _lives);
    put("max_lives", _maxLives);
    put("money", _money);
    put("wave", _currentWave);
    put("wave_in_progress", _waveInProgress);
    put("wave_enemy_type", _currentWaveEnemyTypeIndex);
    put("enemies_spawned", _enemiesSpawnedThisWave);
    put("spawn_timer", _timeSinceLastSpawn.asSeconds());
    put("spawn_interval", _spawnInterval.asSeconds());
    put("enemies_defeated", _enemiesDefeated);
    put("level_time", _levelTime.asSeconds());
    put("in_intermission", _inIntermission);
    put("intermission_timer", _intermissionTimer.asSeconds());
    auto list = [&](const char* k, const std::vector<int>& v) {
        f << "\n" << k << " " << v.size();
        for (int t : v) {
            f << " " << t;
        }
    };
    list("spawn_queue", _spawnQueue);
    if (_pendingWaveNumber > 0) {
        list("pending_wave", _pendingWaveQueue);
    }
    if (!_eventChoices.empty()) {
        list("event_choices", _eventChoices);
    }
    for (auto& [t, n] : _leaks) {
        f << "\nleak " << t << " " << n;
    }
    int n = 0;
    for (auto& t : _towers) {
        n += !t->isSold();
    }
    f << "\ntowers_count " << n;
    for (auto& t : _towers) {
        if (!t->isSold()) {
            f << "\ntower " << t->getTypeId() << " " << t->paidLevel() << " " << t->getPosition().x << " "
              << t->getPosition().y << "\naim " << t->aim << "\ntower_state " << t->invested() << " " << t->stun << " "
              << t->haste;
        }
    }
    n = 0;
    for (auto& e : _enemies) {
        n += e.isActive() && e.isAlive();
    }
    f << "\nenemies_on_map_count " << n;
    for (auto& e : _enemies) {
        if (e.isActive() && e.isAlive()) {
            const auto s = e.state();
            f << "\nenemy " << e.getTypeIndex() << " " << e.getHealth() << " " << e.getPosition().x << " "
              << e.getPosition().y << " " << e.getPathIndex() << "\nenemy_state " << s.travelled << " " << s.reverse
              << " " << s.immune << " " << s.slowT << " " << s.slowK << " " << s.skill << " " << s.maxHp << " "
              << s.money;
        }
    }
    f << std::endl;
    f.close();
    return replaceFile(tmp, filename, bool(f));
}

bool cgame::peekSave(const std::string& filename, SaveInfo& o) {
    std::ifstream f(filename);
    std::string line, k;
    o = SaveInfo();
    while (std::getline(f, line)) {
        std::stringstream s(line);
        if (!(s >> k)) {
            continue;
        }
        if (k == "map_id") {
            s >> o.map;
        }
        else if (k == "wave") {
            s >> o.wave;
        }
        else if (k == "wave_in_progress") {
            s >> o.fighting;
        }
        else if (k == "lives") {
            s >> o.lives;
        }
        else if (k == "mode" || k == "endless") { // ban luu truoc khi co Thu thach chi co khoa endless 0/1
            std::string rest;
            if (!(s >> o.mode) || s >> rest || o.mode < CAMPAIGN || o.mode > (k == "mode" ? HARD : ENDLESS)) {
                return false;
            }
        }
    }
    // Dot vuot dot cuoi, hoac da xong dot cuoi: khong con gi de choi tiep.
    const int last = wavesFor(o.map, o.mode);
    return !o.map.empty() && o.lives > 0 && o.wave <= last && (o.wave < last || o.fighting > 0);
}

// Dong "tower <loai> <cap> <x> <y>": bo qua neu sai loai, sai cap, ngoai o xay duoc hoac trung o.
bool cgame::loadTower(std::istream& s) {
    std::string id;
    int lv = 0;
    float px = 0, py = 0;
    if (!(s >> id >> lv >> px >> py)) {
        return false;
    }
    if (!(px >= 0 && px < 1920 && py >= 0 && py < 1080)) {
        return false; // chan truoc khi doi sang int
    }
    auto it = _towerBlueprints.find(id);
    const sf::Vector2i cell = _map->getGridCoordinates({ px, py });
    bool ok = it != _towerBlueprints.end() && lv > 0 && size_t(lv) <= it->second.size() &&
              _map->isBuildable(cell.y, cell.x);
    for (auto& t : _towers) {
        ok &= _map->getGridCoordinates(t->getPosition()) != cell;
    }
    if (!ok) {
        return false;
    }
    int paid = 0;
    for (int l = 0; l < lv; ++l) {
        paid += it->second[l].cost;
    }
    _towers.push_back(makeTower(this, id, it->second[lv - 1], cpoint(px, py), nextTowerId++));
    _towers.back()->restoreInvestment(paid);
    return true;
}

// Dong "enemy <loai> <mau> <x> <y> <diem re>".
bool cgame::loadEnemy(std::istream& s) {
    int t = -1, idx = 0;
    float hp = 0, px = 0, py = 0;
    if (!(s >> t >> hp >> px >> py >> idx) || t < 0 || t >= (int)_availableEnemyTypes.size() || hp <= 0 ||
        _enemies.size() >= 500) {
        return false;
    }
    addEnemy(t, 1, 0);
    cenemy& e = _enemies.back();
    e.setHealth(std::min(hp, e.getMaxHealth()));
    e.setPosition(cpoint(px, py));
    e.setPathIndex(idx);
    return true;
}

// Tep luu la du lieu ngoai: moi so doc vao deu bi chan trong khoang hop le, loai quai la thi bo.
bool cgame::loadGame(const std::string& filename) {
    SaveInfo info;
    if (!_map || !peekSave(filename, info) || info.map != _currentMapId) {
        return false;
    }
    std::ifstream f(filename);
    _mode = info.mode;
    resetGameStats();
    const int types = (int)_availableEnemyTypes.size();
    std::string line, k;
    bool towerOk = false, enemyOk = false; // dong bi bo thi dong trang thai di kem cung bo
    auto lim = [](auto v, auto a, auto b) { return std::max(decltype(v)(a), std::min(decltype(v)(b), v)); };
    auto list = [&](std::stringstream& s, int hi) {
        int n = 0;
        s >> n;
        std::vector<int> v;
        for (int t; (int)v.size() < std::min(n, 500) && s >> t;) {
            v.push_back(t >= 0 && t < hi ? t : -1);
        }
        return v;
    };
    while (std::getline(f, line)) {
        std::stringstream s(line);
        if (!(s >> k)) {
            continue;
        }
        int i = 0;
        float x = 0;
        auto I = [&](int& to, int a, int b) {
            if (s >> i) {
                to = lim(i, a, b);
            }
        };
        auto T = [&](sf::Time& to, float b) {
            if (s >> x) {
                to = sf::seconds(lim(x, 0.f, b));
            }
        };
        if (k == "branch") {
            if (s >> i && i >= 0) {
                _map->forceBranch = i != 0;
                _map->calculateEnemyPath(_currentMapId);
            }
        }
        else if (k == "am") {
            if (s >> x) {
                _am = lim(x, 0.f, 100.f);
            }
        }
        else if (k == "fire_cd") {
            if (s >> x) {
                _fireCd = lim(x, 0.f, 60.f);
            }
        }
        else if (k == "lava") {
            if (s >> x) {
                _lavaT = lim(x, 0.f, 16.f);
            }
        }
        else if (k == "event") {
            I(_event, EV_NONE, EV_COUNT - 1);
        }
        else if (k == "event_done") {
            I(_eventDoneWave, 0, 99999);
        }
        else if (k == "bells") {
            I(_bellsUsed, 0, 99999);
        }
        else if (k == "lives") {
            I(_lives, 0, 999);
        }
        else if (k == "max_lives") {
            I(_maxLives, 1, 999);
        }
        else if (k == "money") {
            I(_money, 0, 9999999);
        }
        else if (k == "wave") {
            I(_currentWave, 0, 9999);
        }
        else if (k == "wave_in_progress") {
            I(i, 0, 1);
            _waveInProgress = i;
        }
        else if (k == "in_intermission") {
            I(i, 0, 1);
            _inIntermission = i;
        }
        else if (k == "enemies_spawned") {
            I(_enemiesSpawnedThisWave, 0, 500);
        }
        else if (k == "enemies_defeated") {
            I(_enemiesDefeated, 0, 9999999);
        }
        else if (k == "spawn_timer") {
            T(_timeSinceLastSpawn, 60);
        }
        else if (k == "spawn_interval") {
            T(_spawnInterval, 10);
        }
        else if (k == "level_time") {
            T(_levelTime, 1e6f);
        }
        else if (k == "intermission_timer") {
            T(_intermissionTimer, 60);
        }
        else if (k == "spawn_queue") {
            _spawnQueue = list(s, types);
        }
        else if (k == "pending_wave") {
            _pendingWaveQueue = list(s, types);
            _pendingWaveQueue.erase(std::remove(_pendingWaveQueue.begin(), _pendingWaveQueue.end(), -1),
                                    _pendingWaveQueue.end());
        }
        else if (k == "event_choices") {
            _eventChoices = list(s, EV_COUNT);
            _eventChoices.erase(std::remove(_eventChoices.begin(), _eventChoices.end(), -1), _eventChoices.end());
            if (_eventChoices.size() > 2) {
                _eventChoices.resize(2);
            }
        }
        else if (k == "leak") {
            int t = -1, n = 0;
            if (s >> t >> n && t >= 0 && t < types && n > 0) {
                _leaks[t] = n;
            }
        }
        else if (k == "tower") {
            towerOk = loadTower(s);
        }
        else if (k == "aim") {
            if (towerOk) {
                I(_towers.back()->aim, 0, cbasictower::AIM_COUNT - 1);
            }
        }
        else if (k == "tower_state") {
            int paid = 0;
            float st = 0, h = 0;
            if (towerOk && s >> paid >> st >> h) {
                _towers.back()->restoreInvestment(lim(paid, 0, 99999));
                _towers.back()->stun = lim(st, 0.f, 10.f);
                _towers.back()->haste = lim(h, 0.f, 10.f);
            }
        }
        else if (k == "enemy") {
            enemyOk = loadEnemy(s);
        }
        else if (k == "enemy_state") {
            cenemy::State q;
            if (enemyOk &&
                s >> q.travelled >> q.reverse >> q.immune >> q.slowT >> q.slowK >> q.skill >> q.maxHp >> q.money) {
                q.reverse = lim(q.reverse, 0.f, 10.f);
                q.immune = lim(q.immune, 0.f, 30.f);
                q.slowT = lim(q.slowT, 0.f, 10.f);
                q.slowK = lim(q.slowK, 0.f, .9f);
                q.skill = lim(q.skill, -5.f, 60.f);
                q.maxHp = lim(q.maxHp, 1.f, 1e8f);
                q.money = lim(q.money, 0, 99999);
                _enemies.back().restore(q);
            }
        }
    }
    // Bo loai quai la khoi hang doi ma khong lam lech so con da ra.
    for (int i = (int)_spawnQueue.size() - 1; i >= 0; --i) {
        if (_spawnQueue[i] < 0) {
            _spawnQueue.erase(_spawnQueue.begin() + i);
            if (i < _enemiesSpawnedThisWave) {
                --_enemiesSpawnedThisWave;
            }
        }
    }
    capLives();
    _totalWaves = totalWavesForCurrentMap();
    _pendingWaveNumber = !_waveInProgress && !_pendingWaveQueue.empty() ? _currentWave + 1 : -1;
    if (_waveInProgress) {
        _inIntermission = false;
    }
    if (_currentWave > 0) {
        _levelIsActive = _instructionsDismissed = true;
    }
    if (_waveInProgress && _spawnQueue.empty() && _enemies.empty()) {
        buildWaveComposition(); // ban luu rat cu khong co hang doi
    }
    _enemiesPerWave = (int)_spawnQueue.size();
    _enemiesSpawnedThisWave = std::min(_enemiesSpawnedThisWave, _enemiesPerWave);
    _currentWaveEnemyTypeIndex = _spawnQueue.empty() ? -1 : _spawnQueue.front();
    if (_event == EV_FOG && _waveInProgress) {
        for (auto& t : _towers) {
            t->rangeK = .85f;
        }
    }
    refreshHarmony();
    refillMines();
    return true;
}
