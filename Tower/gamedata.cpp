#include "cgame.h"
#include "cnewtowers.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <set>

// Du lieu tru, quai, su kien, dot.
// The two towers used to be near-identical: same range, same fire rate, same
// damage, and the cannon simply added a flat +10. They now fill different
// roles - the archer is the cheap, fast single-target option, the cannon is
// the expensive, slow one that hits a whole group at once.
// clang-format off: bang so lieu, giu cot
void cgame::setupTowerTypes() {
    _towerBlueprints.clear();

    // --- ARCHER TOWER: cheap, long range, fast, single target ---
    sf::Vector2i archerFrameSize = { 70, 115 };
    int archerFrameOffsetY = 15;
    std::vector<TowerLevelData> archerLevels;
    archerLevels.push_back(TowerLevelData{
        /*level*/ 1, /*cost*/ 60,
        /*frameSize*/ archerFrameSize, /*frameOffsetY*/ archerFrameOffsetY,
        /*build*/ "assets/2.png", 0, 3, 0.5f,
        /*attack*/ "assets/2.png", 2, 2, 0.5f,
        /*idle*/ "assets/2_idle.png", 0, 4, 2.0f,
        /*range*/ 160.f, /*fireRate*/ 0.80f, /*damage*/ 14, /*bulletSpeed*/ 420.f,
        /*bulletTexturePath*/ "assets/new/shot_arrow.png", /*splashRadius*/ 0.f
        });
    archerLevels.push_back(TowerLevelData{
        /*level*/ 2, /*cost*/ 90,
        archerFrameSize, archerFrameOffsetY,
        "assets/3.png", 0, 3, 0.4f,
        "assets/3.png", 2, 2, 0.4f,
        "assets/3_idle.png", 0, 4, 1.8f,
        190.f, 0.65f, 24, 460.f,
        "assets/new/shot_arrow.png", 0.f
        });
    archerLevels.push_back(TowerLevelData{
        /*level*/ 3, /*cost*/ 140,
        archerFrameSize, archerFrameOffsetY,
        "assets/4.png", 0, 3, 0.4f,
        "assets/4.png", 2, 2, 0.4f,
        "assets/4_idle.png", 0, 6, 1.8f,
        225.f, 0.50f, 36, 500.f,
        "assets/new/shot_arrow.png", 0.f
        });
    _towerBlueprints["ArcherTower"] = archerLevels;

    // --- CANNON TOWER: expensive, short range, slow, splash damage ---
    sf::Vector2i cannonFrameSize = { 70, 115 };
    int cannonFrameOffsetY = 15;
    std::vector<TowerLevelData> cannonLevels;
    cannonLevels.push_back(TowerLevelData{
        /*level*/ 1, /*cost*/ 110,
        cannonFrameSize, cannonFrameOffsetY,
        "assets/5.png", 0, 3, 0.5f,
        "assets/5.png", 2, 2, 0.5f,
        "assets/5_idle.png", 0, 6, 2.0f,
        /*range*/ 135.f, /*fireRate*/ 1.80f, /*damage*/ 60, /*bulletSpeed*/ 300.f,
        "assets/fire.png", /*splashRadius*/ 55.f
        });
    cannonLevels.push_back(TowerLevelData{
        /*level*/ 2, /*cost*/ 165,
        cannonFrameSize, cannonFrameOffsetY,
        "assets/6.png", 0, 3, 0.4f,
        "assets/6.png", 2, 2, 0.4f,
        "assets/6_idle.png", 0, 6, 1.8f,
        155.f, 1.60f, 101, 320.f,
        "assets/fire.png", 66.f
        });
    cannonLevels.push_back(TowerLevelData{
        /*level*/ 3, /*cost*/ 240,
        cannonFrameSize, cannonFrameOffsetY,
        "assets/7.png", 0, 3, 0.4f,
        "assets/7.png", 2, 2, 0.4f,
        "assets/7_idle.png", 0, 6, 1.8f,
        175.f, 1.40f, 156, 340.f,
        "assets/fire.png", 78.f
        });
    _towerBlueprints["CannonTower"] = cannonLevels;
}
// clang-format on

void cgame::setupEnemyTypes() {
    _availableEnemyTypes.clear();
    // --- GOBLIN ---
    EnemyType goblin;
    goblin.frameSize = { 48, 48 };
    goblin.frameCount = 6;
    goblin.stride = 48;
    goblin.name = "Yêu Tinh";
    goblin.health = 120;
    goblin.speed = 20.f;
    goblin.scale = 2.0f;
    goblin.moneyValue = 30;
    goblin.armour = 0;
    goblin.livesCost = 1;
    goblin.texturePaths[EnemyState::WALKING][MovementDirection::UP] = "assets/U_Walk.png";
    goblin.texturePaths[EnemyState::WALKING][MovementDirection::DOWN] = "assets/D_Walk.png";
    goblin.texturePaths[EnemyState::WALKING][MovementDirection::SIDE] = "assets/S_Walk.png";
    goblin.texturePaths[EnemyState::DYING][MovementDirection::UP] = "assets/U_Death.png";
    goblin.texturePaths[EnemyState::DYING][MovementDirection::DOWN] = "assets/D_Death.png";
    goblin.texturePaths[EnemyState::DYING][MovementDirection::SIDE] = "assets/S_Death.png";
    _availableEnemyTypes.push_back(goblin);
    // --- WOLF ---
    EnemyType wolf = goblin;
    wolf.name = "Sói";
    wolf.health = 60;
    wolf.speed = 35.f;
    wolf.scale = 1.2f;
    wolf.moneyValue = 20;
    wolf.armour = 0;
    wolf.livesCost = 1;
    wolf.texturePaths[EnemyState::WALKING][MovementDirection::UP] = "assets/U1_WALK.png";
    wolf.texturePaths[EnemyState::WALKING][MovementDirection::DOWN] = "assets/D1_WALK.png";
    wolf.texturePaths[EnemyState::WALKING][MovementDirection::SIDE] = "assets/S1_WALK.png";
    wolf.texturePaths[EnemyState::DYING][MovementDirection::UP] = "assets/U1_Death.png";
    wolf.texturePaths[EnemyState::DYING][MovementDirection::DOWN] = "assets/D1_Death.png";
    wolf.texturePaths[EnemyState::DYING][MovementDirection::SIDE] = "assets/S1_Death.png";
    _availableEnemyTypes.push_back(wolf);
    // --- BEE ---
    EnemyType bee = goblin;
    bee.name = "Ong";
    bee.health = 250;
    bee.speed = 15.f;
    bee.scale = 1.5f;
    bee.moneyValue = 22;
    bee.armour = 4;
    bee.livesCost = 1;
    bee.texturePaths[EnemyState::WALKING][MovementDirection::UP] = "assets/U2_WALK.png";
    bee.texturePaths[EnemyState::WALKING][MovementDirection::DOWN] = "assets/D2_WALK.png";
    bee.texturePaths[EnemyState::WALKING][MovementDirection::SIDE] = "assets/S2_WALK.png";
    bee.texturePaths[EnemyState::DYING][MovementDirection::UP] = "assets/U2_Death.png";
    bee.texturePaths[EnemyState::DYING][MovementDirection::DOWN] = "assets/D2_Death.png";
    bee.texturePaths[EnemyState::DYING][MovementDirection::SIDE] = "assets/S2_Death.png";
    _availableEnemyTypes.push_back(bee);
    // --- SLIME ---
    EnemyType slime = goblin;
    slime.name = "Nhớt";
    slime.health = 150;
    slime.speed = 20.f;
    slime.scale = 2.0f;
    slime.moneyValue = 20;
    slime.armour = 2;
    slime.livesCost = 1;
    slime.texturePaths[EnemyState::WALKING][MovementDirection::UP] = "assets/U3_Walk.png";
    slime.texturePaths[EnemyState::WALKING][MovementDirection::DOWN] = "assets/D3_Walk.png";
    slime.texturePaths[EnemyState::WALKING][MovementDirection::SIDE] = "assets/S3_Walk.png";
    slime.texturePaths[EnemyState::DYING][MovementDirection::UP] = "assets/U3_Death.png";
    slime.texturePaths[EnemyState::DYING][MovementDirection::DOWN] = "assets/D3_Death.png";
    slime.texturePaths[EnemyState::DYING][MovementDirection::SIDE] = "assets/S3_Death.png";
    _availableEnemyTypes.push_back(slime);
    // --- SLIME 1 ---
    EnemyType slime1 = goblin;
    slime1.name = "Nhớt Chúa";
    slime1.health = 150;
    slime1.speed = 20.f;
    slime1.scale = 2.0f;
    slime1.moneyValue = 24;
    slime1.armour = 3;
    slime1.livesCost = 1;
    slime1.texturePaths[EnemyState::WALKING][MovementDirection::UP] = "assets/U3_Special.png";
    slime1.texturePaths[EnemyState::WALKING][MovementDirection::DOWN] = "assets/D3_Special.png";
    slime1.texturePaths[EnemyState::WALKING][MovementDirection::SIDE] = "assets/S3_Special.png";
    slime1.texturePaths[EnemyState::DYING][MovementDirection::UP] = "assets/U3_Death2.png";
    slime1.texturePaths[EnemyState::DYING][MovementDirection::DOWN] = "assets/D3_Death2.png";
    slime1.texturePaths[EnemyState::DYING][MovementDirection::SIDE] = "assets/S3_Death2.png";
    _availableEnemyTypes.push_back(slime1);
    // --- HORSERIDER ---
    EnemyType horserider;
    horserider.frameSize = { 96, 96 };
    horserider.frameCount = 6;
    horserider.stride = 96;
    horserider.name = "Kỵ Sĩ";
    horserider.health = 200;
    horserider.speed = 30.f;
    horserider.scale = 1.5f;
    horserider.moneyValue = 40;
    horserider.armour = 9;
    horserider.livesCost = 2;
    horserider.texturePaths[EnemyState::WALKING][MovementDirection::UP] = "assets/U4_Walk.png";
    horserider.texturePaths[EnemyState::WALKING][MovementDirection::DOWN] = "assets/D4_Walk.png";
    horserider.texturePaths[EnemyState::WALKING][MovementDirection::SIDE] = "assets/S4_Walk.png";
    horserider.texturePaths[EnemyState::DYING][MovementDirection::UP] = "assets/U4_Death.png";
    horserider.texturePaths[EnemyState::DYING][MovementDirection::DOWN] = "assets/D4_Death.png";
    horserider.texturePaths[EnemyState::DYING][MovementDirection::SIDE] = "assets/S4_Death.png";
    _availableEnemyTypes.push_back(horserider);
    // --- RAT ---
    EnemyType rat = horserider;
    rat.name = "Chuột Cống";
    rat.health = 400;
    rat.speed = 20.f;
    rat.scale = 2.0f;
    rat.moneyValue = 80;
    rat.armour = 7;
    rat.livesCost = 2;
    rat.texturePaths[EnemyState::WALKING][MovementDirection::UP] = "assets/U5_Walk.png";
    rat.texturePaths[EnemyState::WALKING][MovementDirection::DOWN] = "assets/D5_Walk.png";
    rat.texturePaths[EnemyState::WALKING][MovementDirection::SIDE] = "assets/S5_Walk.png";
    rat.texturePaths[EnemyState::DYING][MovementDirection::UP] = "assets/U5_Death.png";
    rat.texturePaths[EnemyState::DYING][MovementDirection::DOWN] = "assets/D5_Death.png";
    rat.texturePaths[EnemyState::DYING][MovementDirection::SIDE] = "assets/S5_Death.png";
    _availableEnemyTypes.push_back(rat);
    // --- WIZARD ---
    EnemyType wizard = horserider;
    wizard.name = "Phù Thủy";
    wizard.health = 1400;
    wizard.speed = 15.f;
    wizard.scale = 2.0f;
    wizard.moneyValue = 250;
    wizard.armour = 12;
    wizard.livesCost = 5;
    wizard.texturePaths[EnemyState::WALKING][MovementDirection::UP] = "assets/U6_Walk.png";
    wizard.texturePaths[EnemyState::WALKING][MovementDirection::DOWN] = "assets/D6_Walk.png";
    wizard.texturePaths[EnemyState::WALKING][MovementDirection::SIDE] = "assets/S6_Walk.png";
    wizard.texturePaths[EnemyState::DYING][MovementDirection::UP] = "assets/U6_Death.png";
    wizard.texturePaths[EnemyState::DYING][MovementDirection::DOWN] = "assets/D6_Death.png";
    wizard.texturePaths[EnemyState::DYING][MovementDirection::SIDE] = "assets/S6_Death.png";
    _availableEnemyTypes.push_back(wizard);
}

// ===================================================================== noi dung moi
void cgame::setupNewTypes() {
    auto tower = [](const std::string& art, int lv, int cost, float range, float rate, int dmg, float speed,
                    const char* shot, float mz) {
        TowerLevelData d;
        d.level = lv;
        d.cost = cost;
        d.frameSize = { 70, 130 };
        d.frameOffsetY = 30;
        const std::string p = "assets/new/" + art + std::to_string(lv);
        d.build_texturePath = d.attack_texturePath = p + ".png";
        d.idle_texturePath = p + "_idle.png";
        d.build_numFrames = 2;
        d.build_animationSpeed = .7f;
        d.attack_startFrame = 2;
        d.attack_numFrames = 2;
        d.attack_animationSpeed = .3f;
        d.idle_numFrames = 6;
        d.idle_animationSpeed = 1.2f;
        d.range = range;
        d.fireRate = rate;
        d.damage = dmg;
        d.bulletSpeed = speed;
        d.bulletTexturePath = shot;
        d.muzzleY = mz;
        return d;
    };
    auto add = [&](const char* id, TowerLevelData d, float k = 0, float t = 0, int n = 0, float splash = 0) {
        d.slowK = k;
        d.slowT = t;
        d.count = n;
        d.splashRadius = splash;
        _towerBlueprints[id].push_back(d);
    };
    add("IceTower", tower("ice", 1, 90, 140, 1.f, 10, 430, "assets/new/shot_ice.png", -22), .35f, 2.f, 0, 40);
    add("IceTower", tower("ice", 2, 135, 155, .9f, 18, 460, "assets/new/shot_ice.png", -32), .42f, 2.2f, 0, 52);
    add("IceTower", tower("ice", 3, 207, 172, .8f, 28, 500, "assets/new/shot_ice.png", -42), .5f, 2.5f, 0, 66);
    add("TeslaTower", tower("tesla", 1, 120, 150, 1.5f, 29, 0, "", -30), 0, 0, 4);
    add("TeslaTower", tower("tesla", 2, 180, 165, 1.4f, 48, 0, "", -40), 0, 0, 5);
    add("TeslaTower", tower("tesla", 3, 276, 182, 1.25f, 74, 0, "", -52), 0, 0, 6);
    add("BallistaTower", tower("ballista", 1, 140, 240, 2.2f, 36, 1000, "assets/new/shot_bolt.png", -18), 0, 0, 3);
    add("BallistaTower", tower("ballista", 2, 210, 265, 2.f, 59, 1100, "assets/new/shot_bolt.png", -24), 0, 0, 4);
    add("BallistaTower", tower("ballista", 3, 322, 290, 1.8f, 92, 1200, "assets/new/shot_bolt.png", -30), 0, 0, 5);

    auto& E = _availableEnemyTypes;
    E[2].flying = true;
    E[4].kind = EnemyType::SPLITTER;
    for (auto& [dir, p] : E[4].texturePaths[WALKING]) {
        p = std::string("assets/new/") + "UDS"[dir] + "_slimeking_Walk.png";
        E[4].texturePaths[DYING][dir] = std::string("assets/new/") + "UDS"[dir] + "_slimeking_Death.png";
    }
    E[5].armour = 12;
    E[5].armourBack = 3;
    E[7].armourBack = 4;
    const char* tips[] = { "Không giáp. Trụ nào cũng hạ được.",
                           "Chạy nhanh, máu mỏng. Băng hoặc Cung.",
                           "Biết bay: Pháo không bắn tới.",
                           "Đi thành đám. Pháo và Sét dọn gọn.",
                           "Chết thì tách thành hai con Nhớt nhỏ.",
                           "Giáp trước dày. Gõ chuông rồi bắn vào lưng.",
                           "Máu trâu, giáp đều. Pháo cấp cao, Nỏ Xuyên.",
                           "Trùm. Giáp trước 12, lưng chỉ 4." };
    for (int i = 0; i < 8; ++i) {
        E[i].tip = tips[i];
    }
    auto foe = [&](const char* art, const char* name, int hp, float sp, int gold, int af, int ab, int lives,
                   const char* tip) {
        EnemyType t;
        const bool big = std::string(art) == "golem";
        const int f = big ? 96 : 48;
        t.name = name;
        t.health = hp;
        t.speed = sp;
        t.moneyValue = gold;
        t.armour = af;
        t.armourBack = ab;
        t.livesCost = lives;
        t.tip = tip;
        t.scale = 2;
        t.frameSize = { f, f };
        t.frameCount = 6;
        t.stride = f;
        const char* D[] = { "U_", "D_", "S_" };
        for (int d = 0; d < 3; ++d) {
            t.texturePaths[WALKING][(MovementDirection)d] = std::string("assets/new/") + D[d] + art + "_Walk.png";
            t.texturePaths[DYING][(MovementDirection)d] = std::string("assets/new/") + D[d] + art + "_Death.png";
        }
        E.push_back(t);
    };
    foe("shield", "Lính Khiên", 170, 18, 30, 14, 0, 1,
        "Khiên chặn 14 sát thương phía trước, lưng để trần. Gõ chuông cho nó quay lại.");
    foe("snail", "Ốc Thạch", 260, 12, 36, 0, 16, 1, "Vỏ đá che lưng. Đừng gõ chuông, bắn khi nó đang bò tới.");
    foe("bat", "Dơi Nến", 90, 32, 24, 0, 0, 1, "Biết bay: Pháo không bắn tới. Chuông đẩy lùi gấp đôi.");
    E.back().flying = true;
    foe("crow", "Thầy Quạ", 170, 17, 40, 0, 0, 1, "Hồi máu cho cả đám. Đổi trụ sang ưu tiên mục tiêu gần để hạ sớm.");
    E.back().kind = EnemyType::HEALER;
    foe("mush", "Nấm Bịt Tai", 220, 20, 34, 4, 4, 1, "Bịt tai nên miễn chuông. Dùng Băng và Sét.");
    E.back().bellProof = true;
    foe("golem", "Mộc Nhân", 1400, 9, 220, 10, 4, 15,
        "Trùm. Dậm đất làm trụ quanh nó tê liệt 2 giây. Lọt cổng là mất 15 mạng.");
    E.back().kind = EnemyType::GOLEM;

    struct Nt {
        const char* counter;
        unsigned color;
    };

    static const Nt N[] = { { "trụ nào cũng được", 0xa6b04f },       { "Cột Băng, Cung", 0x6c81a1 },
                            { "Cung, Cột Sét", 0xde9f47 },           { "Pháo, Cột Sét", 0xc5cf4d },
                            { "Pháo, Cột Sét", 0x9a62b8 },           { "Nỏ Xuyên, gõ chuông", 0xb55945 },
                            { "Pháo, Nỏ Xuyên", 0xbcad9f },          { "Nỏ Xuyên, Mưa Lửa", 0xdf3532 },
                            { "bắn vào lưng, gõ chuông", 0xbbc3d0 }, { "bắn mặt trước, Cột Sét", 0x87857c },
                            { "Cung, Cột Băng, Cột Sét", 0xb55945 }, { "Cung nhắm Gần, Mưa Lửa", 0x405273 },
                            { "Cột Băng, Cột Sét", 0xdf3532 },       { "Nỏ Xuyên, Mưa Lửa", 0x734c44 } };
    for (size_t i = 0; i < E.size(); ++i) {
        E[i].counter = N[i].counter;
        E[i].color = sf::Color(N[i].color << 8 | 0xdc);
    }
}

const std::vector<std::string>& cgame::towerOrder() {
    static const std::vector<std::string> v = { "ArcherTower", "CannonTower", "IceTower", "TeslaTower",
                                                "BallistaTower" };
    return v;
}

const char* cgame::towerName(const std::string& t) {
    return t == "ArcherTower"   ? "Cung"
           : t == "CannonTower" ? "Pháo"
           : t == "IceTower"    ? "Cột Băng"
           : t == "TeslaTower"  ? "Cột Sét"
                                : "Nỏ Xuyên";
}

const cgame::EventInfo cgame::EVENTS[EV_COUNT] = {
    { "Trăng Đỏ", "Mọi nguồn Âm tăng gấp đôi", "Quái nhanh hơn 20%", I_MOON },
    { "Sương Dày", "Vàng rơi thêm 25%", "Tầm mọi trụ giảm 15%", I_FOG },
    { "Giông Tố", "Sét đánh quái mỗi 3 giây", "Âm không tự hồi", I_STORM },
    { "Chợ Rong", "Nhận ngay 3 mạng", "Trả 150 vàng", I_CART },
    { "Đêm Lặng", "Qua đợt thưởng 80 vàng", "Không gõ được chuông", I_MUTE }
};

// ===================================================================== dot quai
int cgame::fireDamage() const {
    return int(110 * hpScale(std::max(1, _currentWave)));
}

float cgame::hpScale(int w) const {
    static const float M[] = { 1.4f, 2.f, 2.2f, .84f, 2.f, 2.64f };
    static const float HARD_K[] = { 1.18f, 1.75f, 1.12f, 1.07f, 1.22f, 1.28f }; // Thu thach
    const int map = _currentMapId.back() - '1';
    // Vai dot dau nhe hon de kip dung tru.
    const float ramp = std::min(1.f, .4f + .15f * w);
    const float m = (1 + (M[map] - 1) * ramp) * (_mode == HARD ? 1 + (HARD_K[map] - 1) * ramp : 1);
    return m * std::pow(1.22f, (float)std::min(w - 1, 9)) * std::pow(1.12f, (float)std::max(0, w - 10));
}

int cgame::wavesFor(const std::string& map, int mode) {
    return mode == ENDLESS ? 9999 : map >= "MAP_4" ? 10 : 8;
}

int cgame::totalWavesForCurrentMap() const {
    return wavesFor(_currentMapId, _mode);
}

using WaveDef = std::vector<std::pair<int, int>>; // (loai, so luong)

static const std::vector<WaveDef>& script(const std::string& m) {
    static const std::vector<WaveDef> mist = { { { 0, 8 } },
                                               { { 8, 3 }, { 0, 6 } },
                                               { { 10, 8 }, { 0, 4 } },
                                               { { 9, 3 }, { 8, 6 } },
                                               { { 1, 8 }, { 9, 5 } },
                                               { { 8, 5 }, { 11, 2 }, { 0, 6 } },
                                               { { 12, 6 }, { 10, 8 } },
                                               { { 9, 5 }, { 11, 3 }, { 12, 5 } },
                                               { { 8, 8 }, { 10, 6 }, { 11, 3 }, { 5, 2 } },
                                               { { 8, 6 }, { 11, 2 }, { 12, 4 }, { 13, 1 } } };
    static const std::vector<WaveDef> snow = { { { 1, 8 } },
                                               { { 8, 4 }, { 3, 6 } },
                                               { { 10, 7 }, { 2, 3 } },
                                               { { 9, 5 }, { 4, 4 } },
                                               { { 8, 6 }, { 11, 2 }, { 1, 6 } },
                                               { { 5, 5 }, { 12, 5 } },
                                               { { 1, 14 }, { 10, 8 }, { 11, 2 } },
                                               { { 8, 7 }, { 3, 12 }, { 4, 4 } },
                                               { { 5, 4 }, { 1, 12 }, { 12, 6 }, { 11, 3 } },
                                               { { 8, 6 }, { 3, 10 }, { 13, 1 }, { 11, 2 } } };
    return m == "MAP_6" ? snow : mist;
}

int cgame::unlockMapEnemies(const std::string& m, std::vector<int>& out) {
    std::set<int> s;
    if (m >= "MAP_5") {
        for (auto& w : script(m)) {
            for (auto& p : w) {
                s.insert(p.first);
            }
        }
    }
    else {
        for (int i = 0; i < 8; ++i) {
            s.insert(i);
        }
        if (m != "MAP_1") {
            s.insert(m == "MAP_2" ? 8 : m == "MAP_3" ? 9 : 10);
        }
    }
    out.assign(s.begin(), s.end());
    return (int)out.size();
}

std::vector<int> cgame::makeWaveComposition(int w) {
    std::vector<int> q;
    // Map moi: dot soan tay, xen ke cac nhom, trum di cuoi.
    if (_currentMapId >= "MAP_5") {
        const auto& S = script(_currentMapId);
        const int loop = (w - 1) / (int)S.size();
        WaveDef d = S[(w - 1) % S.size()];
        std::vector<int> boss;
        size_t left = 0;
        for (auto& p : d) {
            if (p.first == 13 || p.first == 7) {
                boss.insert(boss.end(), p.second + loop / 2, p.first);
                p.second = 0;
            }
            else {
                p.second = std::max(1, p.second + p.second * loop / 2 + int(_rng() % 3) - 1);
            }
            left += p.second;
        }
        std::vector<float> acc(d.size(), 0);
        const float total = (float)left;
        while (left--) {
            size_t b = 0;
            for (size_t i = 0; i < d.size(); ++i) {
                acc[i] += d[i].second / total;
                if (acc[i] > acc[b]) {
                    b = i;
                }
            }
            acc[b] -= 1;
            q.push_back(d[b].first);
        }
        for (size_t i = 1; i < q.size(); ++i) {
            if (_rng() % 3 == 0) {
                std::swap(q[i - 1], q[i]); // xe dich nhe de moi van mot khac
            }
        }
        q.insert(q.end(), boss.begin(), boss.end());
        return q;
    }
    static const int order[] = { 0, 1, 3, 2, 4, 5, 6 };
    const bool fin = w >= totalWavesForCurrentMap() || (_mode == ENDLESS && w % 10 == 0);
    const int n = std::max(1, std::min(7, w));
    std::uniform_int_distribution<int> dist(0, n - 1);
    const int total = fin ? 6 + w : 6 + w * 2;
    for (int i = 0; i < std::min(total, 40); ++i) {
        q.push_back(order[dist(_rng)]);
    }
    if (fin) {
        q.push_back(7);
    }
    else if (q.size() > 4) {
        q[q.size() / 2] = order[n - 1];
    }
    // Moi map cu gioi thieu mot quai moi.
    const int guest = _currentMapId == "MAP_2" ? 8 : _currentMapId == "MAP_3" ? 9 : _currentMapId == "MAP_4" ? 10 : -1;
    if (guest >= 0 && w >= 3) {
        for (size_t i = 1; i + 1 < q.size(); i += 4) {
            q[i] = guest;
        }
        // Dong Que: hai dot cuoi them Ky Si, de suc ep nam o ca dam chu khong don het vao trum.
        if (_currentMapId == "MAP_3" && w >= 7) {
            for (size_t i = 3; i + 1 < q.size(); i += 3) {
                q[i] = 6;
            }
        }
    }
    return q;
}
