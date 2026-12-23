// Kiem thu viet tu spec (khong suy tu code). Chay trong Tower/, ma thoat khac 0 khi co loi.
// Chi dung tep data/_spec_*; khong dung toi savegame.txt, leaderboards.txt, progress.txt cua nguoi choi.
#include <map>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include "hidden_window.h"
#include "GameView.h"
#include "SoundManager.h"
#include "cnewtowers.h"
#include "Leaderboard.h"
#include "cgame.h"
#include "mapdata.h"

using V = sf::Vector2f;
namespace fs = std::filesystem;

static int failed = 0, passed = 0;

static bool check(bool c, const std::string& s) {
    printf("%s %s\n", c ? "DAT  " : "HONG ", s.c_str());
    c ? ++passed : ++failed;
    return c;
}

static const char* const A = "data/_spec_save.txt";
static const char* const B = "data/_spec_bad.txt";
static const char* const C = "data/_spec_again.txt";
static const char* const PR = "data/_spec_progress.txt";
static const char* const LB = "data/_spec_board.txt";

static void write(const std::string& f, const std::string& s) {
    std::ofstream o(f, std::ios::binary);
    o << s;
}

static std::string read(const std::string& f) {
    std::ifstream i(f);
    std::stringstream s;
    s << i.rdbuf();
    return s.str();
}

static std::vector<std::string> lines(const std::string& s) {
    std::stringstream in(s);
    std::vector<std::string> v;
    for (std::string l; std::getline(in, l);) {
        v.push_back(l);
    }
    return v;
}

static std::string join(const std::vector<std::string>& v) {
    std::string s;
    for (auto& l : v) {
        s += l + "\n";
    }
    return s;
}

static Progress& fresh(const std::string& file = "") {
    progress() = Progress();
    progress().file = file;
    return progress();
}

static std::string mapFile(int m) {
    return "data/map" + std::to_string(m) + ".txt";
}

struct Harness {
    static void load(cgame& g, int m, int mode = CAMPAIGN, unsigned seed = 7) {
        g._rng.seed(seed);
        g.setMode(mode);
        g.loadMap("MAP_" + std::to_string(m), mapFile(m));
        g._instructionsDismissed = true;
    }

    static void run(cgame& g, float s, int hz = 60) {
        for (int i = 0; i < int(s * hz + .5f); ++i) {
            g.update(sf::seconds(1.f / hz));
        }
    }

    static cenemy& foe(cgame& g, int type, float at) {
        g.addEnemy(type, 1, at);
        return g._enemies.back();
    }

    static cbasictower* put(cgame& g, const std::string& ty, V p) {
        g._towers.push_back(makeTower(&g, ty, g._towerBlueprints.at(ty)[0], cpoint(p), int(g._towers.size())));
        g.refreshHarmony();
        return g._towers.back().get();
    }

    static std::vector<sf::Vector2i> freeCells(cgame& g) {
        std::vector<sf::Vector2i> v;
        for (int r = 0; r < 18; ++r) {
            for (int c = 0; c < 32; ++c) {
                if (g.canBuildAt({ c, r })) {
                    v.push_back({ c, r });
                }
            }
        }
        return v;
    }

    // Cac o xay duoc gan duong nhat truoc.
    static std::vector<sf::Vector2i> nearCells(cgame& g) {
        auto v = freeCells(g);
        auto dist = [&](sf::Vector2i c) {
            float best = 1e9f;
            auto& a = g._map->getEnemyPath();
            for (size_t i = 1; i < a.size(); ++i) {
                const V u = a[i - 1].toVector2f(), w = a[i].toVector2f() - u, p(c.x * 60 + 30.f, c.y * 60 + 30.f);
                const float k =
                    std::clamp(((p - u).x * w.x + (p - u).y * w.y) / std::max(1.f, w.x * w.x + w.y * w.y), 0.f, 1.f);
                const V d = u + w * k - p;
                best = std::min(best, std::hypot(d.x, d.y));
            }
            return best;
        };
        std::stable_sort(v.begin(), v.end(), [&](auto a, auto b) { return dist(a) < dist(b); });
        return v;
    }

    // ------------------------------------------------------------ 1. chuong
    static void bell() {
        fresh();
        cgame g;
        load(g, 1);
        foe(g, 0, 200);
        g._am = 99;
        const V p = g._enemies[0].getPosition();
        g.handleKey(sf::Keyboard::Q);
        g.castAt(cgame::BELL, p);
        check(g._am == 99 && !g._enemies[0].isReversed(), "1.thieu_am: 99 Am khong go duoc, khong mat Am");
        g._am = 100;
        g.castAt(cgame::BELL, p);
        check(g._am == 0 && g._enemies[0].isReversed(), "1.du_100: tru dung 100 Am, quai di lui");
        float t0 = g._enemies[0].travelled();
        run(g, 2.9f);
        const float t1 = g._enemies[0].travelled();
        check(t1 < t0 - 80 && g._enemies[0].isReversed(), "1.lui_3s: con lui o giay 2.9");
        run(g, .2f);
        const float t2 = g._enemies[0].travelled();
        run(g, 1);
        check(!g._enemies[0].isReversed() && g._enemies[0].travelled() > t2 + 30, "1.het_3s: quai di toi lai");
        run(g, 7.9f - 1.1f); // 7.9 giay sau khi chuong het
        g._am = 100;
        g.castAt(cgame::BELL, g._enemies[0].getPosition());
        check(!g._enemies[0].isReversed(), "1.mien: 7.9s sau khi chuong het van mien");
        run(g, .2f);
        g._am = 100;
        g.castAt(cgame::BELL, g._enemies[0].getPosition());
        check(g._enemies[0].isReversed(), "1.het_mien: 8.1s sau khi chuong het go lai duoc");

        g._enemies.clear();
        foe(g, 0, 20);
        const V gate = g._map->getEnemyPath().front().toVector2f();
        g._am = 100;
        g.castAt(cgame::BELL, g._enemies[0].getPosition());
        run(g, 3);
        bool ok = g._enemies.size() == 1 && g._enemies[0].travelled() >= 0;
        ok = ok && g._enemies[0].getPosition().x >= gate.x - .5f;
        check(ok, "1.cong_vao: khong lui qua cong vao");

        g._enemies.clear();
        foe(g, 12, 300);
        foe(g, 0, 300);
        foe(g, 0, 1500); // xa tren man hinh, khong chi xa theo quang duong
        g._am = 100;
        g.castAt(cgame::BELL, g._enemies[1].getPosition());
        check(!g._enemies[0].isReversed() && g._enemies[1].isReversed(), "1.nam_bit_tai: khong bi anh huong");
        check(!g._enemies[2].isReversed(), "1.ban_kinh: quai ngoai ban kinh khong lui");

        // Lung khi dang lui: tru phia truoc duong di thanh tru ban lung.
        g._enemies.clear();
        foe(g, 8, 200);
        const V at = g._enemies[0].getPosition(), ahead = at + V(100, 0), behind = at - V(100, 0);
        check(g._enemies[0].zoneFrom(ahead) == cenemy::FRONT && g._enemies[0].zoneFrom(behind) == cenemy::BACK,
              "1.huong_truoc_chuong: phia truoc la mat, phia sau la lung");
        g._am = 100;
        g.castAt(cgame::BELL, at);
        check(g._enemies[0].zoneFrom(ahead) == cenemy::BACK && g._enemies[0].zoneFrom(behind) == cenemy::FRONT,
              "1.huong_trong_chuong: tru phia truoc duong ban trung lung");
        run(g, 3.2f);
        const V at2 = g._enemies[0].getPosition();
        check(g._enemies[0].zoneFrom(at2 + V(100, 0)) == cenemy::FRONT, "1.huong_sau_chuong: quay lai mat truoc");
    }

    // ------------------------------------------------------------ 2. giap
    static float hit(cgame& g, int type, int dmg, float dir) { // dir +1 = tu phia truoc
        g._enemies.clear();
        cenemy& e = foe(g, type, 200);
        const V from = e.getPosition() + V(100 * dir, 0);
        const float h = e.getHealth();
        g.damageEnemy(e, dmg, &from);
        return h - e.getHealth();
    }

    static void armour() {
        fresh();
        cgame g;
        load(g, 1);
        check(hit(g, 8, 20, 1) == 6 && hit(g, 8, 20, -1) == 20, "2.linh_khien: truoc 20-14=6, lung 20");
        check(hit(g, 9, 20, 1) == 20 && hit(g, 9, 20, -1) == 4, "2.oc_thach: truoc 20, lung 20-16=4");
        check(hit(g, 8, 10, 1) == 1 && hit(g, 8, 14, 1) == 1 && hit(g, 9, 1, -1) == 1, "2.toi_thieu_1");
        progress().up[UP_BACK] = 3;
        check(hit(g, 8, 20, -1) == 26 && hit(g, 8, 20, 1) == 6, "2.mui_tam_bac: +30% chi vao lung");
        fresh();
    }

    // ------------------------------------------------------------ 3. kinh te
    static void economy() {
        fresh();
        cgame g;
        load(g, 1);
        const auto cells = freeCells(g);
        for (const auto& ty : cgame::towerOrder()) {
            g._towers.clear();
            const int base = g._towerBlueprints[ty][0].cost;
            g._money = 100000;
            bool ok = true;
            for (int n = 0; n < 5; ++n) {
                const int want = int(std::lround(base * (1 + .25 * n))), had = g._money;
                ok &= g.towerCost(ty) == want && g.tryBuild(ty, cells[n]) && had - g._money == want;
            }
            check(ok, "3.gia_tang_25: " + ty);
        }
        check(g.towerCost("ArcherTower") == g._towerBlueprints["ArcherTower"][0].cost,
              "3.gia_loai_khac: khong bi tru loai khac lam dat");
        g._towers.clear();
        g._money = g.towerCost("ArcherTower") - 1;
        const int had = g._money;
        check(!g.tryBuild("ArcherTower", cells[0]) && g._money == had && g._towers.empty(), "3.thieu_vang");
        g._money = 100000;
        g.tryBuild("ArcherTower", cells[0]);
        const int m = g._money;
        check(!g.tryBuild("CannonTower", cells[0]) && g._money == m && g._towers.size() == 1, "3.o_da_co_tru");
        check(!g.tryBuild("ArcherTower", { -1, 3 }) && !g.tryBuild("ArcherTower", { 32, 3 }) &&
                  !g.tryBuild("ArcherTower", { 3, 18 }) && g._money == m,
              "3.ngoai_ban_do");
        for (int k = 1; k <= 8; ++k) {
            cgame q;
            load(q, k);
            q._money = 100000;
            int bad = 0;
            for (int r = 0; r < 18; ++r) {
                for (int c = 0; c < 32; ++c) {
                    if (q._map->getTileType(r, c) != TileType::GRASS || q._map->isDecorated(r, c)) {
                        bad += q.tryBuild("ArcherTower", { c, r });
                    }
                }
            }
            check(!bad && q._money == 100000, "3.duong_va_o_chan MAP_" + std::to_string(k));
        }
        // Ban hai lan.
        run(g, 3);
        g._selected = g._towers[0].get();
        const int before = g._money;
        g.handleKey(sf::Keyboard::X);
        run(g, .5f);
        check(g._money == before && g._towers.size() == 1, "3.ban_lan_1: chua ban");
        g.handleKey(sf::Keyboard::X);
        run(g, .5f);
        check(g._money > before && g._towers.empty(), "3.ban_lan_2: ban that");
    }

    // ------------------------------------------------------------ 4. hoa am
    static void harmony() {
        fresh();
        cgame g;
        load(g, 1);
        const V p(900, 400);
        auto* a = put(g, "ArcherTower", p);
        put(g, "ArcherTower", p + V(60, 0));
        check(a->harm == 1, "4.cung_loai: khong cong");
        put(g, "CannonTower", p + V(0, 100));
        put(g, "CannonTower", p + V(0, -100));
        check(std::abs(a->harm - 1.3f) < 1e-4f, "4.mot_loai_khac: +30% du co hai Phao");
        put(g, "IceTower", p + V(199, 0));
        check(std::abs(a->harm - 1.6f) < 1e-4f, "4.hai_loai_khac: +60%, 199px tinh");
        put(g, "TeslaTower", p + V(-201, 0));
        check(std::abs(a->harm - 1.6f) < 1e-4f, "4.xa_201px: khong tinh");
        check(a->damage() == int(std::lround(a->getCurrentLevelData().damage * 1.6f)), "4.sat_thuong_thuc");
        run(g, 3);
        for (size_t i = 2; i < 4; ++i) { // ban ca hai Phao
            g._selected = g._towers[i].get();
            g._sellArm = 0;
            g.sellSelected();
            g.sellSelected();
        }
        check(std::abs(a->harm - 1.3f) < 1e-4f, "4.ban_tru: tinh lai ngay");
    }

    // ------------------------------------------------------------ 5. lo duc
    static void forge() {
        Progress& p = fresh(PR);
        for (int u = 0; u < UP_COUNT; ++u) {
            p.shards = UP_COST[0] - 1;
            p.buy(u);
            const bool no = p.up[u] == 0 && p.shards == UP_COST[0] - 1;
            p.shards = 1000;
            for (int i = 0; i < 6; ++i) {
                p.buy(u);
            }
            const int total = UP_COST[0] + UP_COST[1] + UP_COST[2];
            check(no && p.up[u] == 3 && p.shards == 1000 - total && !p.canBuy(u),
                  "5.mua nang cap " + std::to_string(u));
            p.refund();
        }
        p.shards = 500;
        std::mt19937 r(11);
        for (int i = 0; i < 400; ++i) {
            if (r() % 5) {
                p.buy(int(r() % UP_COUNT));
            }
            else {
                p.refund();
            }
            if (p.shards + p.spent() != 500 || p.shards < 0) {
                break;
            }
        }
        const bool kept = p.shards + p.spent() == 500;
        p.refund();
        p.refund();
        bool zero = true;
        for (int l : p.up) {
            zero &= l == 0;
        }
        check(kept && zero && p.shards == 500, "5.hoan_diem: khong sinh them manh sau nhieu lan");
    }

    // ------------------------------------------------------------ 6. sao va thuong
    static int win(cgame& g, int lives) {
        g._settled = false;
        g._levelWon = true;
        g._lives = lives;
        return g.settle();
    }

    static void rewards() {
        Progress& p = fresh();
        cgame g;
        load(g, 1);
        const int M = g._maxLives;
        g._levelWon = true;
        auto st = [&](int l) {
            g._lives = l;
            return g.stars();
        };
        check(st(M) == 3 && st(M - 1) == 2 && st((M + 1) / 2) == 2 && st(M / 2) == 1 && st(1) == 1,
              "6.sao: 3/2/1 theo mang");
        g._maxLives = 16;
        check(st(8) == 2 && st(7) == 1, "6.sao_dung_mot_nua: 8/16 la 2 sao");
        g._maxLives = M;
        check(win(g, 1) == 30 && p.stars["MAP_1"] == 1 && p.shards == 30, "6.thang_dau_1_sao: 20+10");
        check(win(g, M) == 28 && p.stars["MAP_1"] == 3 && p.shards == 58, "6.len_3_sao: 8+20");
        check(win(g, 1) == 8 && p.stars["MAP_1"] == 3 && p.shards == 66, "6.kem_hon: sao khong giam, +8");
        check(g.settle() == 0 && p.shards == 66, "6.tinh_hai_lan: khong cong hai lan");
        g.resetGame();
        g._isGameOver = true;
        check(g.settle() == 0 && p.shards == 66 && p.stars["MAP_1"] == 3, "6.thua: khong duoc gi");
        // Chợ Rong cong mang khong duoc bien tran da mat mang thanh "khong mat mang".
        g.resetGame();
        for (int i = 0; i < 2; ++i) { // hai con di lot cong that
            g.addEnemy(0, 1, 1e6f);
        }
        g.updateEnemies(1 / 30.f);
        check(g._lives == M - 2, "6.cho_rong: hai con lot cong mat 2 mang");
        g._money = 500;
        g._eventChoices = { cgame::EV_MARKET };
        g.chooseEvent(0);
        g._levelWon = true;
        check(g.stars() < 3,
              "6.cho_rong: mat 2 mang roi mua 3 mang khong duoc 3 sao (ra " + std::to_string(g.stars()) + " sao)");
    }

    // ------------------------------------------------------------ 7. thu thach
    static void hard() {
        Progress& p = fresh();
        check(!p.hardOpen("MAP_1"), "7.khoa: chua co sao");
        p.stars["MAP_1"] = 2;
        check(!p.hardOpen("MAP_1"), "7.khoa: 2 sao");
        p.stars["MAP_1"] = 3;
        check(p.hardOpen("MAP_1") && !p.hardOpen("MAP_2"), "7.mo: dung map du 3 sao");
        p.up[UP_LIVES] = 3;
        cgame g;
        load(g, 1, HARD);
        check(g._lives <= 5 && g._maxLives <= 5, "7.toi_da_5_mang: co Tuong Day");
        g._lives = 3;
        g._money = 500;
        g._eventChoices = { cgame::EV_MARKET };
        g.chooseEvent(0);
        check(g._lives <= 5 && g._maxLives <= 5, "7.toi_da_5_mang: Cho Rong");
        p.up[UP_LIVES] = 0;
        for (int m = 1; m <= int(mapDefs().size()); ++m) {
            cgame c, h;
            load(c, m, CAMPAIGN);
            load(h, m, HARD);
            bool ok = true;
            for (int w = 1; w <= (m >= 4 ? 10 : 8); ++w) {
                c._currentWave = h._currentWave = w;
                for (int ty = 0; ty < ::foe::COUNT; ++ty) {
                    c._enemies.clear();
                    h._enemies.clear();
                    ok &= foe(h, ty, 100).getMaxHealth() > foe(c, ty, 100).getMaxHealth();
                }
            }
            check(ok, "7.mau_nhieu_hon MAP_" + std::to_string(m));
        }
        auto early = [&](int mode) {
            cgame k;
            load(k, 1, mode);
            k._currentWave = 1;
            k._inIntermission = true;
            k._intermissionTimer = sf::seconds(10);
            const int had = k._money;
            k.requestNextWave();
            return k._money - had;
        };
        const int c = early(CAMPAIGN), h = early(HARD);
        check(c > 0 && h == 2 * c, "7.goi_som: gap doi vang (" + std::to_string(c) + "/" + std::to_string(h) + ")");
        p.shards = 0;
        cgame k;
        load(k, 1, HARD);
        check(win(k, 5) == 40 && p.crowns.count("MAP_1") && p.stars["MAP_1"] == 3, "7.thang_dau: +40, vuong mien");
        check(win(k, 1) == 12 && p.shards == 52 && p.stars["MAP_1"] == 3, "7.thang_lai: +12, khong doi sao");
        check(k.settle() == 0 && p.shards == 52, "7.tinh_hai_lan");
        cgame l;
        load(l, 2, HARD);
        l._isGameOver = true;
        check(l.settle() == 0 && p.shards == 52 && !p.crowns.count("MAP_2") && !p.stars.count("MAP_2"),
              "7.thua: khong duoc gi");
    }

    // ------------------------------------------------------------ 8. vo tan
    static void endless() {
        Progress& p = fresh();
        for (int m : { 1, 4, 6 }) {
            cgame g;
            load(g, m, ENDLESS);
            bool ok = true;
            for (int w : { 8, 10, 11, 30, 100 }) {
                g._currentWave = w;
                g._waveInProgress = true;
                g.finishWave();
                g._eventChoices.clear();
                ok &= !g._levelWon && !g.isGameOver() && !g.makeWaveComposition(w + 1).empty();
            }
            check(ok, "8.khong_co_dot_cuoi MAP_" + std::to_string(m));
        }
        cgame g;
        load(g, 1, ENDLESS);
        auto lose = [&](int w) {
            g.resetGame();
            g._currentWave = w;
            g._isGameOver = true;
            return g.settle();
        };
        check(lose(12) == 24 && p.best["MAP_1"] == 12 && p.shards == 24, "8.ky_luc va 2 manh moi dot");
        check(lose(5) == 10 && p.best["MAP_1"] == 12 && p.shards == 34, "8.ky_luc khong giam");
        check(g.settle() == 0 && p.shards == 34 && p.stars.empty(), "8.tinh_hai_lan, khong doi sao");
    }

    // ------------------------------------------------------------ 9. luu tai
    static void rich(cgame& g, int mode = CAMPAIGN) {
        load(g, 4, mode);
        g._map->forceBranch = 1;
        g._map->calculateEnemyPath("MAP_4");
        g._money = 5000;
        const auto cells = nearCells(g);
        for (int i = 0; i < 5; ++i) {
            g.tryBuild(cgame::towerOrder()[i], cells[i * 3]);
            g._towers.back()->aim = i % 4;
        }
        run(g, 3);
        g._selected = g._towers[0].get();
        g.upgradeSelected();
        g._selected = nullptr;
        run(g, 3);
        g._currentWave = 2;
        g._pendingWaveNumber = -1;
        g._pendingWaveQueue.clear();
        g.requestNextWave();
        run(g, 6);
        foe(g, 0, 400);
        g._enemies.back().setHealth(33);
        g._am = 100;
        g.castAt(cgame::BELL, g._enemies.back().getPosition());
        g.castAt(cgame::FIRE, V(10, 10));
        g._am = 43;
        run(g, 1);
    }

    static std::string snap(cgame& g) {
        std::remove(C);
        if (!g.saveGame(C)) {
            return "<khong luu duoc> lives=" + std::to_string(g._lives);
        }
        return "mode=" + std::to_string(g._mode) + "\n" + read(C);
    }

    // So tung tu, so thuc cho lech nho.
    static std::string diff(const std::string& a, const std::string& b) {
        const auto x = lines(a), y = lines(b);
        for (size_t i = 0; i < std::max(x.size(), y.size()); ++i) {
            if (i >= x.size() || i >= y.size()) {
                return "so dong " + std::to_string(x.size()) + " / " + std::to_string(y.size());
            }
            std::stringstream p(x[i]), q(y[i]);
            std::string s, t;
            while (true) {
                const bool u = bool(p >> s), v = bool(q >> t);
                if (!u && !v) {
                    break;
                }
                char* e1 = nullptr;
                char* e2 = nullptr;
                const double n = u ? std::strtod(s.c_str(), &e1) : 0, m = v ? std::strtod(t.c_str(), &e2) : 0;
                const bool num = u && v && !*e1 && !*e2;
                if (u != v || (num ? std::abs(n - m) > .05 + 1e-4 * std::abs(n) : s != t)) {
                    return "[" + x[i] + "] / [" + y[i] + "]";
                }
            }
        }
        return "";
    }

    static std::string invalid(cgame& g) {
        std::stringstream e;
        if (g._lives < 1 || g._lives > g._maxLives) {
            e << "mang " << g._lives << "/" << g._maxLives << "; ";
        }
        if (g._mode == HARD && g._maxLives > 5) {
            e << "thu thach > 5 mang; ";
        }
        if (g._money < 0 || !(g._am >= 0 && g._am <= 100) || !(g._fireCd >= 0 && g._fireCd <= 60)) {
            e << "vang/Am/hoi chieu; ";
        }
        if (g._currentWave < 0 || g._currentWave > g.totalWavesForCurrentMap()) {
            e << "dot " << g._currentWave << "; ";
        }
        std::set<std::pair<int, int>> used;
        for (auto& t : g._towers) {
            const V p = t->getPosition();
            const bool in = p.x >= 0 && p.x < 1920 && p.y >= 0 && p.y < 1080;
            const auto c = in ? g._map->getGridCoordinates(p) : sf::Vector2i(-1, -1);
            if (!in || !g._map->isBuildable(c.y, c.x) || !used.insert({ c.x, c.y }).second) {
                e << "tru " << t->getTypeId() << " o (" << p.x << "," << p.y << ") khong phai o xay duoc; ";
            }
            if (t->aim < 0 || t->aim >= 4) {
                e << "kieu nham; ";
            }
        }
        for (auto& q : g._enemies) {
            const V p = q.getPosition();
            if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(q.travelled()) ||
                !(q.getHealth() > 0 && q.getHealth() <= q.getMaxHealth() + .5f)) {
                e << "quai; ";
            }
            else if (std::abs(p.x) > 3000 || std::abs(p.y) > 3000) {
                e << "quai o (" << p.x << "," << p.y << "); ";
            }
        }
        return e.str();
    }

    struct Tally {
        int bad = 0;
        std::string first;

        void add(const std::string& s) {
            if (!bad++) {
                first = s;
            }
        }

        std::string str() const { return bad ? " -> " + std::to_string(bad) + " lan, vd: " + first : ""; }
    };

    struct Fuzz {
        Tally thrown, changed, invalidState;
    };

    // Dua game ve trang thai goc (A) roi nap tep B. Tra ve ket qua loadGame.
    static bool feed(cgame& g, const std::string& goodSnap, const std::string& text, const std::string& name, Fuzz& f) {
        g.setMode(CAMPAIGN);
        g.loadGame(A);
        write(B, text);
        bool ok = false;
        try {
            ok = g.loadGame(B);
            if (ok) {
                const std::string e = invalid(g);
                if (!e.empty()) {
                    f.invalidState.add(name + ": " + e);
                }
            }
            else {
                const std::string d = diff(goodSnap, snap(g));
                if (!d.empty()) {
                    f.changed.add(name + ": " + d);
                }
            }
        } catch (const std::exception& e) {
            f.thrown.add(name + ": " + e.what());
        }
        return ok;
    }

    static void report(const std::string& group, const Fuzz& f) {
        check(!f.thrown.bad, group + " khong nem ngoai le" + f.thrown.str());
        check(!f.changed.bad, group + " tra false thi van dang choi giu nguyen" + f.changed.str());
        check(!f.invalidState.bad, group + " tra true thi trang thai hop le" + f.invalidState.str());
    }

    static void saveLoad() {
        fresh();
        for (int mode : { CAMPAIGN, ENDLESS, HARD }) {
            cgame g, k;
            rich(g, mode);
            const std::string tag = " che do " + std::to_string(mode);
            check(g.saveGame(A), "9.luu duoc" + tag);
            load(k, 4);
            const bool ok = k.loadGame(A);
            bool same = ok && k._mode == mode && k._lives == g._lives && k._money == g._money &&
                        std::abs(k._am - g._am) < .01f && k._currentWave == g._currentWave &&
                        k._towers.size() == g._towers.size() && k._enemies.size() == g._enemies.size() &&
                        std::abs(k._fireCd - g._fireCd) < .01f && k._map->branch == g._map->branch;
            for (size_t i = 0; same && i < g._towers.size(); ++i) {
                auto &a = *g._towers[i], &b = *k._towers[i];
                same = a.getTypeId() == b.getTypeId() && a.getLevel() == b.getLevel() && a.aim == b.aim &&
                       a.getPosition() == b.getPosition() && a.invested() == b.invested() && a.harm == b.harm;
            }
            check(same, "9.tai: giu mang, vang, Am, dot, tru, quai, hoi chieu, che do, nhanh" + tag);
            const std::string d = ok ? diff(read(A), (k.saveGame(C), read(C))) : "khong tai duoc";
            check(d.empty(), "9.luu_tai_luu tuong duong" + tag + (d.empty() ? "" : " -> " + d));
            auto &p = g._map->getEnemyPath(), &q = k._map->getEnemyPath();
            bool path = p.size() == q.size();
            for (size_t i = 0; path && i < p.size(); ++i) {
                path = p[i].x == q[i].x && p[i].y == q[i].y;
            }
            check(path, "9.nhanh MAP_4 giu duong di" + tag);
        }
        // Luu dung luc tru dang nang cap / dang ban.
        {
            cgame g, k;
            load(g, 1);
            g._money = 1000;
            g.tryBuild("ArcherTower", freeCells(g)[0]);
            run(g, 3);
            g._selected = g._towers[0].get();
            g.upgradeSelected();
            const int money = g._money;
            g.saveGame(A);
            load(k, 1);
            k.loadGame(A);
            check(k._towers.size() == 1 && k._towers[0]->getLevel() == 2 && k._money == money,
                  "9.luu_luc_nang_cap: da tra vang thi tai lai phai cap 2 (ra cap " +
                      std::to_string(k._towers.empty() ? 0 : k._towers[0]->getLevel()) + ")");
            run(g, 3);
            g._selected = g._towers[0].get();
            g.sellSelected();
            g.sellSelected();
            const int sold = g._money;
            g.saveGame(A);
            load(k, 1);
            k.loadGame(A);
            check(k._money == sold && k._towers.empty(),
                  "9.luu_ngay_sau_khi_ban: tru da hoan vang khong duoc song lai (con " +
                      std::to_string(k._towers.size()) + " tru)");
        }

        cgame base, g;
        rich(base);
        std::remove(A);
        base.saveGame(A);
        const std::string good = read(A);
        const auto L = lines(good);
        load(g, 4);
        g.loadGame(A);
        const std::string gs = snap(g);
        check(diff(gs, snap(g)).empty() && g.loadGame(A), "9.tep goc cho fuzz tai duoc");

        { // Cat cut o moi dong va moi byte.
            Fuzz f;
            for (size_t n = 0; n < L.size(); ++n) {
                feed(g, gs, join({ L.begin(), L.begin() + n }), "cut con " + std::to_string(n) + " dong", f);
            }
            report("9.cut_theo_dong:", f);
            Fuzz b;
            for (size_t n = 0; n < good.size(); ++n) {
                const std::string s = good.substr(0, n), tail = s.substr(s.find_last_of('\n') + 1);
                feed(g, gs, s, "cut con byte " + std::to_string(n) + " (dong cuoi '" + tail + "')", b);
            }
            report("9.cut_theo_byte:", b);
        }
        { // Hong co chu dich. Tep khong biet la van nao (rong, map, che do) thi phai tu choi. Mot gia tri hong thi duoc
          // phep bo gia tri do ma nap tiep, mien van nap ra hop le (feed kiem, ghi vao f).
            Fuzz f;
            auto with = [&](size_t i, const std::string& line) {
                auto v = L;
                v[i] = line;
                return join(v);
            };
            auto find = [&](const std::string& key) {
                for (size_t i = 0; i < L.size(); ++i) {
                    if (L[i].rfind(key + " ", 0) == 0) {
                        return i;
                    }
                }
                return L.size() - 1;
            };
            auto token = [&](const std::string& key, int pos, const std::string& val) {
                const size_t i = find(key);
                std::stringstream s(L[i]);
                std::vector<std::string> w;
                for (std::string t; s >> t;) {
                    w.push_back(t);
                }
                w.at(pos) = val;
                std::string out;
                for (auto& t : w) {
                    out += t + " ";
                }
                return with(i, out);
            };
            auto group = [&](const std::string& name, const std::vector<std::pair<std::string, std::string>>& cases,
                             bool mustReject = true) {
                std::string got;
                for (auto& c : cases) {
                    if (feed(g, gs, c.second, c.first, f) && mustReject) {
                        got += " [" + c.first + "]";
                    }
                }
                check(got.empty(), "9.tra_false " + name + (got.empty() ? "" : " -> lai tra true:" + got));
            };
            using Cases = std::vector<std::pair<std::string, std::string>>;
            group("tep rong", { { "rong", "" }, { "toan dong trang", "\n\n  \n" }, { "rac", "xin chao\n\x01\x02" } });
            group("ma map la", { { "MAP_9", with(0, "map_id MAP_9") }, { "map khac", with(0, "map_id MAP_1") } });
            group("che do la", { { "mode 3", token("mode", 1, "3") },
                                 { "mode -1", token("mode", 1, "-1") },
                                 { "mode abc", token("mode", 1, "abc") } });
            const std::vector<std::pair<std::string, int>> nums = { { "lives", 1 },   { "money", 1 },
                                                                    { "wave", 1 },    { "am", 1 },
                                                                    { "fire_cd", 1 }, { "tower", 3 },
                                                                    { "enemy", 2 },   { "towers_count", 1 } };
            auto all = [&](const std::string& val) {
                Cases c;
                for (auto& n : nums) {
                    c.push_back({ n.first + "=" + val, token(n.first, n.second, val) });
                }
                return c;
            };
            group("chu o cho so", all("abc"), false);
            group("so am", all("-5"), false);
            group("so rat lon (99999999999999999999)", all("99999999999999999999"), false);
            group("so rat lon (1e30)", all("1e30"), false);
            group("nan", all("nan"), false);
            group("inf", all("inf"), false);
            group("loai tru/quai la",
                  { { "tru LaserTower", token("tower", 1, "LaserTower") },
                    { "quai 999", token("enemy", 1, "999") },
                    { "quai -1", token("enemy", 1, "-1") },
                    { "hang doi co loai 999", token("spawn_queue", 2, "999") } },
                  false);
            group("so khai khac so dong",
                  { { "towers_count 50", token("towers_count", 1, "50") },
                    { "towers_count 0", token("towers_count", 1, "0") },
                    { "enemies 50", token("enemies_on_map_count", 1, "50") },
                    { "spawn_queue 500", token("spawn_queue", 1, "500") },
                    { "spawn_queue 1", token("spawn_queue", 1, "1") } },
                  false);
            group("dot vuot so dot", { { "wave 9999", token("wave", 1, "9999") } });
            report("9.hong_co_chu_dich:", f);
        }
        { // Tru dat len duong / chong len nhau.
            Fuzz f;
            auto v = L;
            for (auto& l : v) {
                if (l.rfind("tower ", 0) == 0) {
                    l = "tower ArcherTower 1 210 210"; // o (3,3) la duong tren MAP_4
                }
            }
            const bool ok = feed(g, gs, join(v), "tru tren duong", f);
            check(g._map->getTileType(3, 3) != TileType::GRASS, "9.o (3,3) MAP_4 la duong");
            check(!ok || invalid(g).empty(), "9.tru_tren_duong: tu choi hoac trang thai van hop le " + invalid(g));
        }
        { // Fuzz ngau nhien, hat giong co dinh.
            Fuzz f;
            std::mt19937 r(1234);
            static const char* junk[] = { "abc",        "-1",          "0",   "999999999", "1e39",  "nan",
                                          "inf",        "-inf",        "",    "MAP_4",     "tower", "enemy",
                                          "2147483648", "-2147483649", "3.5", "\xff" };
            for (int it = 0; it < 1500; ++it) {
                std::string s = good;
                for (int k = 1 + int(r() % 4); k > 0; --k) {
                    const size_t at = r() % s.size();
                    switch (r() % 4) {
                    case 0:
                        s[at] = char(r() % 256);
                        break;
                    case 1:
                        s.erase(at, 1 + r() % 20);
                        break;
                    case 2: {
                        auto v = lines(s);
                        const size_t i = r() % v.size();
                        if (r() & 1) {
                            v.insert(v.begin() + i, v[r() % v.size()]);
                        }
                        else {
                            v.erase(v.begin() + i);
                        }
                        s = join(v);
                        break;
                    }
                    default: {
                        const size_t b = s.find(' ', at);
                        if (b != std::string::npos) {
                            const size_t e = s.find_first_of(" \n", b + 1);
                            s.replace(b + 1, (e == std::string::npos ? s.size() : e) - b - 1, junk[r() % 16]);
                        }
                    }
                    }
                    if (s.empty()) {
                        s = "x";
                    }
                }
                feed(g, gs, s, "lan " + std::to_string(it), f);
                if (it % 300 == 0) { // ca tran chay tiep duoc sau khi nap
                    run(g, .5f, 30);
                }
            }
            report("9.fuzz_1500:", f);
        }
        { // Tran da thua / het mang.
            cgame k;
            load(k, 1);
            k._lives = 0;
            std::remove(B);
            check(!k.saveGame(B) && !fs::exists(B), "9.0_mang: khong luu");
            k._lives = 5;
            k._isGameOver = true;
            check(!k.saveGame(B) && !fs::exists(B), "9.da_thua: khong luu");
            load(k, 4);
            auto v = L;
            for (auto& l : v) {
                if (l.rfind("lives ", 0) == 0) {
                    l = "lives 0";
                }
            }
            write(B, join(v));
            check(!k.loadGame(B), "9.0_mang: khong tai");
        }
        { // Ban cu.
            cgame k;
            load(k, 4);
            check(k.loadGame("../tests/fixtures/savegame_cu.txt") && k._lives == 1 && k._money == 1000,
                  "9.savegame_cu.txt doc duoc");
            for (int e : { 0, 1 }) {
                load(k, 4);
                write(B, "map_id MAP_4\nendless " + std::to_string(e) + "\nlives 7\nmoney 123\nwave 2\n");
                check(k.loadGame(B) && k._mode == e && k._lives == 7 && k._money == 123,
                      "9.khoa endless " + std::to_string(e));
            }
        }
        { // Dong tru / quai hong bi bo thi dong trang thai di kem khong duoc roi vao tru / quai lien truoc.
            cgame k;
            g.setMode(CAMPAIGN);
            g.loadGame(A);
            for (const std::string kind : { "tower", "enemy" }) {
                std::vector<size_t> at;
                for (size_t i = 0; i < L.size(); ++i) {
                    if (L[i].rfind(kind + " ", 0) == 0) {
                        at.push_back(i);
                    }
                }
                auto v = L;
                v[at.at(1)] = kind + " hong";
                for (size_t i = at[1] + 1; i < (at.size() > 2 ? at[2] : at[1] + 2); ++i) {
                    if (v[i].rfind("tower_state ", 0) == 0) {
                        v[i] = "tower_state 77777 9 9";
                    }
                    else if (v[i].rfind("enemy_state ", 0) == 0) {
                        v[i] = "enemy_state 1 0 0 0 0 0 5 77777";
                    }
                }
                load(k, 4);
                write(B, join(v));
                check(k.loadGame(B) && k._towers.size() + k._enemies.size() + 1 == g._towers.size() + g._enemies.size(),
                      "9.bo dong " + kind + " hong, nap phan con lai");
                check(kind == "tower" ? k._towers[0]->invested() == g._towers[0]->invested()
                                      : k._enemies[0].getMoneyValue() == g._enemies[0].getMoneyValue(),
                      "9.dong " + kind + " hong khong lam doi con lien truoc");
            }
        }
        { // Khong ghi duoc.
            cgame k;
            load(k, 1);
            check(!k.saveGame("data/_spec_nodir/x.txt"), "9.thu muc khong ton tai: bao that bai");
            fs::create_directory("data/_spec_dir");
            check(!k.saveGame("data/_spec_dir"), "9.duong dan la thu muc: bao that bai");
            printf("      (ghi nhan, khong tinh) tep tam con lai sau khi doi ten that bai: %s\n",
                   fs::exists("data/_spec_dir.tmp") ? "co data/_spec_dir.tmp" : "khong");
            std::error_code ec;
            fs::remove("data/_spec_dir.tmp", ec);
            fs::remove("data/_spec_dir", ec);
            write(B, "cu");
            fs::create_directory(std::string(B) + ".tmp");
            check(!k.saveGame(B) && read(B) == "cu", "9.khong tao duoc tep tam: ban cu con nguyen");
            fs::remove(std::string(B) + ".tmp", ec);
        }
    }

    // ------------------------------------------------------------ 12. thoi gian
    struct Out {
        int kills, lives, money, wave;
        float t;
    };

    static Out play(int map, int hz) {
        fresh();
        cgame g;
        load(g, map, CAMPAIGN, 99);
        g._money = 900;
        g.ensurePendingWave();
        const auto cells = nearCells(g);
        for (int i = 0; i < 6; ++i) {
            g.tryBuild(cgame::towerOrder()[i % 5], cells[i * 4]);
        }
        g.requestNextWave();
        for (int f = 0; f < hz * 90 && !g.isGameOver(); ++f) {
            g.chooseEvent(-1);
            g.update(sf::seconds(1.f / hz));
        }
        return { g._enemiesDefeated, g._lives, g._money, g._currentWave, g._levelTime.asSeconds() };
    }

    static void timing() {
        for (int m : { 1, 4, 5 }) {
            const Out a = play(m, 60), b = play(m, 144);
            char s[200];
            snprintf(s, sizeof s, "12.60_vs_144 MAP_%d: ha %d/%d, mang %d/%d, vang %d/%d, dot %d/%d", m, a.kills,
                     b.kills, a.lives, b.lives, a.money, b.money, a.wave, b.wave);
            check(std::abs(a.kills - b.kills) <= std::max(2, a.kills / 10) && std::abs(a.lives - b.lives) <= 2 &&
                      std::abs(a.money - b.money) <= std::max(60, a.money / 6) && std::abs(a.wave - b.wave) <= 1,
                  s);
        }
        fresh();
        for (int speed : { 0, 2 }) {
            float worst = 0;
            int who = -1;
            for (int ty = 0; ty < ::foe::COUNT; ++ty) {
                for (int rev = 0; rev < 2; ++rev) {
                    cgame g;
                    load(g, 1, ENDLESS);
                    g._currentWave = 40;
                    g._event = cgame::EV_RED;
                    g._speedStep = speed;
                    cenemy& e = foe(g, ty, 900);
                    if (rev) {
                        e.ring(3);
                    }
                    const float x = e.travelled();
                    g.update(sf::seconds(3));
                    const float d = std::abs(g._enemies[0].travelled() - x);
                    if (d > worst) {
                        worst = d;
                        who = ty;
                    }
                }
            }
            if (speed == 0) {
                check(worst <= 30, "12.khung 3s: nhay nhieu nhat " + std::to_string(worst) + " px (quai " +
                                       std::to_string(who) + ")");
            }
            else {
                printf("      (ghi nhan, khong tinh) toc do x3 + khung 3s: %.1f px (quai %d)\n", worst, who);
            }
        }
        cgame g;
        rich(g);
        g._am = 50;
        g.castAt(cgame::FIRE, g._enemies[0].getPosition());
        const std::string before = snap(g);
        std::vector<V> pos;
        for (auto& e : g._enemies) {
            pos.push_back(e.getPosition());
        }
        for (auto& b : g._bullets) {
            pos.push_back(b.getPosition());
        }
        const size_t strikes = g._strikes.size();
        g.setPaused(true);
        run(g, 10);
        g.update(sf::seconds(3));
        std::vector<V> after;
        for (auto& e : g._enemies) {
            after.push_back(e.getPosition());
        }
        for (auto& b : g._bullets) {
            after.push_back(b.getPosition());
        }
        check(diff(before, snap(g)).empty() && pos == after && g._strikes.size() == strikes,
              "12.tam_dung: khong gi di chuyen");
    }

    // ------------------------------------------------------------ 13. nham
    static void aim() {
        fresh();
        cgame g;
        load(g, 1);
        cbasictower* t = put(g, "ArcherTower", V(150, 440));
        foe(g, 0, 130); // x=100
        foe(g, 0, 180); // x=150, sat tru
        foe(g, 0, 260); // x=230, di xa nhat
        g._enemies[0].setHealth(100);
        g._enemies[1].setHealth(10);
        g._enemies[2].setHealth(50);
        auto pick = [&](int a) {
            t->aim = a;
            const int id = t->findTarget(g._enemies);
            for (size_t i = 0; i < g._enemies.size(); ++i) {
                if (g._enemies[i].getId() == id) {
                    return int(i);
                }
            }
            return -1;
        };
        check(pick(cbasictower::FIRST) == 2, "13.dau: quang duong xa nhat");
        check(pick(cbasictower::LAST) == 0, "13.cuoi");
        check(pick(cbasictower::STRONG) == 0, "13.khoe: nhieu mau nhat");
        check(pick(cbasictower::CLOSE) == 1, "13.gan");
        g._enemies[2].ring(3);
        run(g, .2f);
        check(pick(cbasictower::FIRST) == 2, "13.dau_khi_lui: van theo quang duong that");
        g._enemies.clear();
        cbasictower* c = put(g, "CannonTower", V(150, 440));
        foe(g, 2, 180);
        foe(g, 10, 190);
        check(c->findTarget(g._enemies) == -1 && t->findTarget(g._enemies) != -1,
              "13.phao khong nham quai bay, cung thi duoc");
        foe(g, 0, 100);
        check(c->findTarget(g._enemies) == g._enemies[2].getId(), "13.phao chon con duoi dat");
    }

    // ------------------------------------------------------------ 14. map
    static void maps() {
        fresh();
        for (int m = 1; m <= int(mapDefs().size()); ++m) {
            for (int br = 0; br < (m == 4 ? 2 : 1); ++br) {
                const std::string tag = " MAP_" + std::to_string(m) + (m == 4 ? " nhanh " + std::to_string(br) : "");
                cgame g;
                load(g, m);
                if (m == 4) {
                    g._map->forceBranch = br;
                    g._map->calculateEnemyPath("MAP_4");
                }
                const auto& a = g._map->getEnemyPath();
                auto outside = [](const cpoint& p) { return p.x <= 60 || p.x >= 1860 || p.y <= 60 || p.y >= 1020; };
                bool ok = a.size() >= 2 && outside(a.front()) && outside(a.back());
                std::string off;
                for (size_t i = 1; i < a.size(); ++i) {
                    ok &= std::abs(a[i].x - a[i - 1].x) < 1 || std::abs(a[i].y - a[i - 1].y) < 1;
                    const V u = a[i - 1].toVector2f(), d = a[i].toVector2f() - u;
                    const int n = std::max(1, int(std::hypot(d.x, d.y) / 10));
                    for (int k = 0; k <= n; ++k) {
                        const V p = u + d * (float(k) / n);
                        if (p.x >= 0 && p.x < 1920 && p.y >= 0 && p.y < 1080 && off.empty() &&
                            g._map->getTileType(int(p.y / 60), int(p.x / 60)) == TileType::GRASS) {
                            off = " qua co o (" + std::to_string(int(p.x)) + "," + std::to_string(int(p.y)) + ")";
                        }
                    }
                }
                check(ok && off.empty(), "14.duong lien mach cong vao -> cong ra" + tag + off);
                foe(g, 0, 0);
                const int lives = g._lives;
                run(g, 300, 30);
                check(g._enemies.empty() && g._lives == lives - 1, "14.quai di het duong toi cong ra" + tag);
            }
            cgame g;
            load(g, m);
            check(!freeCells(g).empty(), "14.co o xay duoc MAP_" + std::to_string(m));
            bool waves = true;
            for (int w = 1; w <= g.totalWavesForCurrentMap(); ++w) {
                const auto q = g.makeWaveComposition(w);
                waves &= !q.empty();
                for (int t : q) {
                    waves &= t >= 0 && t < int(g._availableEnemyTypes.size());
                }
            }
            check(waves, "14.moi dot co quai MAP_" + std::to_string(m));
            g.ensurePendingWave();
            g.requestNextWave();
            int f = 0;
            while (!g.isGameOver() && f < 30 * 60 * 20) {
                g.chooseEvent(-1);
                g.update(sf::seconds(1 / 30.f));
                ++f;
            }
            check(g.isGameOver() && !g.hasWon(), "14.khong tru thi thua MAP_" + std::to_string(m));
        }
    }
    // ------------------------------------------------------------ 15. phim ky nang
    static float gap(V a, V b) { return std::hypot(a.x - b.x, a.y - b.y); }

    // Map 1: mot con le o dau duong, ba con dung chum o xa (ngoai tam chuong cua nhau).
    static void clusters(cgame& g) {
        load(g, 1);
        foe(g, 0, 200);
        for (int i = 0; i < 3; ++i) {
            foe(g, 0, 1500.f + i * 15);
        }
        g._am = 100;
    }

    static bool bellHit(cgame& g, bool lone) { // dung mot trong hai cum quay dau
        const bool one = g._enemies[0].isReversed();
        const bool three = g._enemies[1].isReversed() && g._enemies[2].isReversed() && g._enemies[3].isReversed();
        return g._am == 0 && one == lone && three == !lone;
    }

    static void keys() {
        fresh();
        const V empty(960, 1070);
        {
            cgame g;
            clusters(g);
            const V lone = g._enemies[0].getPosition();
            check(gap(lone, g._enemies[2].getPosition()) > 500, "15.du_lieu: hai cum cach xa nhau");
            g._in.m = lone;
            g.handleKey(sf::Keyboard::Q);
            check(bellHit(g, true), "15.Q_tai_con_tro: ra ngay tai con tro du cho khac dong hon");
        }
        {
            cgame g;
            clusters(g);
            g._in.m = empty;
            check(g.castWorth(cgame::BELL, empty) == 0, "15.du_lieu: cho trong khong co muc tieu");
            g.handleKey(sf::Keyboard::Q);
            check(bellHit(g, false), "15.Q_cho_trong: tu chon cho dong");
        }
        {
            cgame g;
            clusters(g);
            g._in.m = g._enemies[0].getPosition();
            g._hud = { { g._in.m.x - 5, g._in.m.y - 5, 10, 10 } };
            g.handleKey(sf::Keyboard::Q);
            check(bellHit(g, false), "15.Q_tren_HUD: khong ra chieu duoi bang HUD");
        }
        {
            cgame g;
            clusters(g);
            const V p = g._enemies[0].getPosition();
            g._in.m = V(p.x, -20);
            if (gap(g._in.m, p) > 200) {
                g._in.m = V(-20, p.y);
            }
            check(g.castWorth(cgame::BELL, g._in.m) > 0, "15.du_lieu: diem ngoai man van cham quai");
            g.handleKey(sf::Keyboard::Q);
            check(bellHit(g, false), "15.Q_ngoai_man: tu chon cho dong");
        }
        { // Bam nut HUD that su: ve HUD, bam, ve lan nua.
            cgame g;
            clusters(g);
            sf::RenderTexture rt;
            rt.create(1920, 1080);
            g.hudSpells(rt);
            g._in.m = { g.SPELL[0].left + 50, g.SPELL[0].top + 50 };
            g.handleClick();
            g.hudSpells(rt);
            check(bellHit(g, false), "15.nut_HUD_chuong: bam nut la ra o cho dong");
        }
        { // R: tai con tro, tu chon, dang hoi chieu.
            cgame g;
            clusters(g);
            g._in.m = g._enemies[0].getPosition();
            g.handleKey(sf::Keyboard::R);
            check(g._fireCd > 0 && g._strikes.size() == 1 && gap(g._strikes[0].p, g._in.m) < 1,
                  "15.R_tai_con_tro: ra ngay");
            const float cd = g._fireCd;
            g.handleKey(sf::Keyboard::R);
            check(g._strikes.size() == 1 && g._fireCd == cd, "15.R_dang_hoi: khong ra them, khong hoi lai");
            g._strikes.clear();
            g._fireCd = 0;
            g._in.m = empty;
            g.handleKey(sf::Keyboard::R);
            check(g._strikes.size() == 1 && gap(g._strikes[0].p, g._enemies[2].getPosition()) <= cgame::FIRE_R,
                  "15.R_cho_trong: roi vao cum dong");
        }
        { // Khong co muc tieu / thieu Am.
            cgame g;
            load(g, 1);
            put(g, "ArcherTower", V(900, 400));
            run(g, 3);
            g._am = 100;
            g._in.m = V(900, 400);
            g.handleKey(sf::Keyboard::Q);
            g.handleKey(sf::Keyboard::R);
            check(g._am == 100 && g._fireCd == 0 && g._strikes.empty(), "15.Q_R_khong_quai: khong mat Am, khong hoi");
            g._in.m = empty;
            g.handleKey(sf::Keyboard::W);
            check(g._am == 100 && g._towers[0]->haste == 0, "15.W_tru_ranh: con tro cho trong thi giu Am");
            g._in.m = V(900, 450);
            g.handleKey(sf::Keyboard::W);
            check(g._am == 40 && g._towers[0]->haste > 0, "15.W_con_tro_trung_tru_ranh: van cho");
            g._towers[0]->haste = 0;
            g._am = 59;
            g.handleKey(sf::Keyboard::W);
            check(g._am == 59 && g._towers[0]->haste == 0, "15.W_thieu_Am");
            g._am = 100;
            g._in.m = empty;
            g._towers[0]->stun = 3;
            g.handleKey(sf::Keyboard::W);
            check(g._am == 40 && g._towers[0]->stun == 0 && g._towers[0]->haste > 0,
                  "15.W_tru_te_liet: tu tim, go te liet");
        }
        { // W tu tim tru dang ban.
            cgame g;
            load(g, 1);
            foe(g, 0, 400);
            put(g, "ArcherTower", g._enemies[0].getPosition() + V(0, 90));
            g._enemies[0]._maxHealth = 1000000;
            g._enemies[0].setHealth(1000000);
            for (int i = 0; i < 180; ++i) {
                g._enemies[0].setTravelled(400);
                g.update(sf::seconds(1 / 60.f));
            }
            g._am = 60;
            g._in.m = empty;
            g.handleKey(sf::Keyboard::W);
            check(g._am < 1 && g._towers[0]->haste > 0, "15.W_tru_dang_ban: tu tim va ra ngay");
        }
        { // The su kien, the mo man, dang dat tru.
            cgame g;
            clusters(g);
            g._in.m = g._enemies[0].getPosition();
            g._eventChoices = { cgame::EV_RED, cgame::EV_FOG };
            for (auto k : { sf::Keyboard::Q, sf::Keyboard::W, sf::Keyboard::R }) {
                g.handleKey(k);
            }
            check(g._am == 100 && g._fireCd == 0 && !g._enemies[0].isReversed() && g._eventChoices.size() == 2,
                  "15.the_su_kien: phim khong ra chieu");
            g._eventChoices.clear();
            for (auto k : { sf::Keyboard::Q, sf::Keyboard::R }) {
                g._instructionsDismissed = false;
                g.handleKey(k);
                check(g._instructionsDismissed && g._am == 100 && g._fireCd == 0 && !g._enemies[0].isReversed(),
                      "15.the_mo_man: phim chi dong the " + std::to_string(int(k)));
            }
            g._placing = "ArcherTower";
            g.handleKey(sf::Keyboard::Q);
            check(g._am == 0 && g._placing == "ArcherTower", "15.dang_dat_tru: ra chieu van giu tru dang dat");
        }
    }

    // ------------------------------------------------------------ 16. vung duong
    static float zoneAt(cgame& g, int i, int kind) { // quang duong o giua doan dau tien nam trong vung
        cenemy& e = g._enemies[i];
        float a = -1, b = -1;
        for (float d = 0; d < 9000; d += 4) {
            e.setTravelled(d);
            if (g._map->zoneAt(e.getPosition()) == kind) {
                a = a < 0 ? d : a;
                b = d;
            }
            else if (a >= 0) {
                break;
            }
        }
        e.setTravelled((a + b) / 2);
        return a < 0 ? -1 : (a + b) / 2;
    }

    static void tough(cenemy& e) {
        e._maxHealth = 1000000;
        e.setHealth(1000000);
    }

    static float lost(const cenemy& e) { return 1000000 - e.getHealth(); }

    static void tick(cgame& g, float s) {
        for (int i = 0; i < int(s * 60 + .5f); ++i) {
            g.updateEnemies(1 / 60.f);
            g.cleanupInactiveObjects();
        }
    }

    // Giu con 0 dung yen tai d trong khi tru ban; tra ve sat thuong no nhan.
    static float shot(cgame& g, float d, float s) {
        tough(g._enemies[0]);
        for (int i = 0; i < int(s * 60); ++i) {
            g._enemies[0].setTravelled(d);
            g.update(sf::seconds(1 / 60.f));
        }
        return lost(g._enemies[0]);
    }

    static void zones() {
        fresh();
        { // Ham.
            cgame g;
            load(g, 7);
            foe(g, ::foe::TROOPER, 0);
            const float in = zoneAt(g, 0, cmap::TUNNEL);
            check(in > 0, "16.du_lieu: MAP_7 co ham tren duong");
            tough(g._enemies[0]);
            tick(g, 1 / 60.f);
            g._enemies[0].setTravelled(in);
            tick(g, 1 / 60.f);
            const V p = g._enemies[0].getPosition();
            g.damageEnemy(g._enemies[0], 100, nullptr, true);
            g.applySplashDamage(p, 100, 100, -1, false, false);
            check(lost(g._enemies[0]) == 0, "16.ham: don thang va no lan khong trung");
            put(g, "MineTower", p + V(0, 100));
            g._mines = { { p, p, g._towers[0]->getId(), 1.f } };
            g.stepArms(1 / 60.f);
            check(lost(g._enemies[0]) == 0 && g._mines.size() == 1, "16.ham: min khong no, khong trung");
            g._towers.clear();
            g._mines.clear();
            g._strikes.push_back({ p, .01f });
            g.step(1 / 60.f);
            check(lost(g._enemies[0]) == 0, "16.ham: Mua Lua khong trung");
            put(g, "GatlingTower", p + V(0, 100));
            check(shot(g, in, 3) == 0, "16.ham: tru khong ban trung");
            { // Doi chung: bo vung ham di thi cung cho do, cung cach danh, phai trung.
                const auto keep = g._map->zones;
                g._map->zones.clear();
                check(shot(g, in, 3) > 0, "16.doi_chung: khong co ham thi tru ban trung");
                g._towers.clear();
                g._bullets.clear();
                tough(g._enemies[0]);
                put(g, "MineTower", p + V(0, 100));
                const V here = g._enemies[0].getPosition();
                g._mines = { { here, here, g._towers[0]->getId(), 1.f } };
                g.stepArms(1 / 60.f);
                check(lost(g._enemies[0]) > 0, "16.doi_chung: khong co ham thi min trung");
                tough(g._enemies[0]);
                g._strikes.push_back({ here, .01f });
                g.step(1 / 60.f);
                check(lost(g._enemies[0]) > 0, "16.doi_chung: khong co ham thi Mua Lua trung");
                g._map->zones = keep;
            }
            g._towers.clear();
            g._enemies[0].setTravelled(in);
            tick(g, 2 / 60.f);
            g._am = 100;
            g.castAt(cgame::BELL, g._enemies[0].getPosition());
            tick(g, .5f);
            check(g._enemies[0].isReversed() && g._enemies[0].travelled() < in - 10, "16.ham: chuong van lam quay dau");
            g._enemies.clear();
            foe(g, ::foe::DRONE, 0);
            zoneAt(g, 0, cmap::TUNNEL);
            tough(g._enemies[0]);
            tick(g, 1 / 60.f);
            const bool over = g._map->zoneAt(g._enemies[0].getPosition()) == cmap::TUNNEL;
            g.damageEnemy(g._enemies[0], 100, nullptr, true);
            check(over && lost(g._enemies[0]) == 100, "16.ham: quai bay khong bi che");
        }
        { // Duong bay rieng cua MAP_8.
            cgame g;
            load(g, 8);
            foe(g, ::foe::DRONE, 0);
            foe(g, ::foe::TROOPER, 0);
            std::set<int> fy, wy;
            for (float d = 100; d < 1800; d += 100) {
                g._enemies[0].setTravelled(d);
                g._enemies[1].setTravelled(d);
                fy.insert(int(g._enemies[0].getPosition().y / 60));
                wy.insert(int(g._enemies[1].getPosition().y / 60));
            }
            check(g._map->hasAirPath() && fy.size() <= 2 && wy.size() >= 4, "16.MAP_8: bay thang, bo di vong");
        }
        { // Bun.
            cgame g;
            load(g, 9);
            foe(g, 0, 0);
            const float in = zoneAt(g, 0, cmap::MUD);
            check(in > 0, "16.du_lieu: MAP_9 co bun");
            auto moved = [&](float from) {
                g._enemies[0].setTravelled(from);
                tick(g, 2 / 60.f);
                const float a = g._enemies[0].travelled();
                tick(g, 1);
                return g._enemies[0].travelled() - a;
            };
            const float dry = moved(100), wet = moved(in - 40);
            check(dry > 10 && std::abs(wet / dry - .75f) < .02f, "16.bun: di toi x0,75 (" + std::to_string(wet / dry) + ")");
            g._enemies[0].setTravelled(in);
            tick(g, 2 / 60.f);
            g._enemies[0].ring(3);
            tick(g, 1 / 60.f);
            const float at = g._enemies[0].travelled();
            tick(g, 1);
            check(g._enemies[0].isReversed() && std::abs(g._enemies[0].travelled() - at) < .5f,
                  "16.bun: bi day lui thi dung yen");
            g._enemies.clear();
            foe(g, ::foe::CROC, 0);
            zoneAt(g, 0, cmap::MUD);
            tick(g, 2 / 60.f);
            put(g, "ArcherTower", g._enemies[0].getPosition() + V(0, 100));
            run(g, 3);
            check(shot(g, in, 3) == 0, "16.ca_sau: di toi trong bun thi khong bi ban");
            g._am = 100;
            g.castAt(cgame::BELL, g._enemies[0].getPosition());
            check(g._enemies[0].isReversed() && shot(g, in, 2) > 0, "16.ca_sau: bi go thi ban trung duoc");
        }
        { // Dung nham.
            cgame g;
            load(g, 10);
            foe(g, 0, 0);
            foe(g, 10, 0); // Doi Nen
            const float in = zoneAt(g, 0, cmap::LAVA), air = zoneAt(g, 1, cmap::LAVA);
            check(in > 0 && air > 0, "16.du_lieu: MAP_10 co khe lua");
            tough(g._enemies[0]);
            tough(g._enemies[1]);
            put(g, "ArcherTower", g._enemies[0].getPosition() + V(100, 0));
            auto hold = [&] {
                g._enemies[0].setTravelled(in);
                g._enemies[1].setTravelled(air);
                g.updateEnemies(1 / 60.f);
            };
            for (int i = 0; i < 60 * 20; ++i) {
                hold();
            }
            check(lost(g._enemies[0]) == 0 && g._lavaT == 0, "16.lua: ngoai dot thi khong chay");
            g._waveInProgress = true;
            std::vector<float> hits;
            float last = 0;
            for (int i = 1; i <= 60 * 32; ++i) {
                hold();
                if (lost(g._enemies[0]) > last) {
                    hits.push_back(i / 60.f);
                    last = lost(g._enemies[0]);
                }
            }
            float end1 = 0, start2 = 0;
            for (float t : hits) {
                if (t <= 17) {
                    end1 = t;
                }
                else if (!start2) {
                    start2 = t;
                }
            }
            check(!hits.empty() && hits[0] > 12.9f && hits[0] < 13.4f && end1 > 15.5f && end1 < 16.1f && start2 > 28.9f &&
                      start2 < 29.4f,
                  "16.lua: phun 3 giay cuoi moi chu ky 16 giay");
            check(lost(g._enemies[1]) == 0, "16.lua: khong dot quai bay");
            check(g._towers.size() == 1 && g._towers[0]->stun == 0, "16.lua: khong hai tru");
            g._waveInProgress = false;
            g._lavaT = 14;
            const float a = lost(g._enemies[0]);
            for (int i = 0; i < 60 * 3; ++i) {
                hold();
            }
            const float b = lost(g._enemies[0]);
            for (int i = 0; i < 60 * 30; ++i) {
                hold();
            }
            check(b > a && lost(g._enemies[0]) == b && (g._lavaT < 1 || g._lavaT >= 15.9f),
                  "16.lua: het dot giua luc phun thi phun not roi tat");
            g._towers.clear();
            auto fireAt = [&](V p) {
                g._waveInProgress = true;
                g._lavaT = 2;
                g._fireCd = 0;
                g.castAt(cgame::FIRE, p);
                for (int i = 0; i < 40; ++i) {
                    g.step(1 / 60.f);
                }
                return g._lavaT;
            };
            const V p = g._enemies[0].getPosition();
            check(fireAt(p) >= 13, "16.lua: Mua Lua cham khe thi phun ngay");
            check(fireAt(V(30, 30)) < 3, "16.lua: Mua Lua xa khe khong kich");
        }
    }

    // ------------------------------------------------------------ 17. quai moi
    static int count(cgame& g, int type) {
        return int(std::count_if(g._enemies.begin(), g._enemies.end(),
                                 [&](const cenemy& e) { return e.isAlive() && e.getTypeIndex() == type; }));
    }

    static void kill(cgame& g, int i) {
        g.damageEnemy(g._enemies[i], 2000000, nullptr, true);
        g.cleanupInactiveObjects();
    }

    static void monsters() {
        fresh();
        {
            cgame g;
            load(g, 9);
            foe(g, ::foe::LEECH, 600);
            kill(g, 0);
            check(count(g, ::foe::LEECHLET) == 2, "17.dia_bun: chet tach 2 Dia Con");
        }
        { // Coc Chua.
            cgame g;
            load(g, 9);
            foe(g, ::foe::TOAD, 300);
            tough(g._enemies[0]);
            float puff = -1, spit = -1;
            for (int i = 1; i <= 60 * 30 && spit < 0; ++i) {
                tick(g, 1 / 60.f);
                if (puff < 0 && g._enemies[0].drag == 0) {
                    puff = i / 60.f;
                }
                if (count(g, ::foe::LEECHLET)) {
                    spit = i / 60.f;
                }
            }
            check(puff > 0 && spit > puff && count(g, ::foe::LEECHLET) == 2, "17.coc: phong co roi sinh 2 Dia Con");
            cgame h;
            load(h, 9);
            foe(h, ::foe::TOAD, 300);
            tough(h._enemies[0]);
            tick(h, puff + .2f);
            h._am = 100;
            h.castAt(cgame::BELL, h._enemies[0].getPosition());
            tick(h, spit - puff + 1);
            check(count(h, ::foe::LEECHLET) == 0, "17.coc: go luc phong co thi khong sinh luot do");
        }
        { // Than Lan.
            cgame g;
            load(g, 10);
            foe(g, ::foe::LIZARD, 300);
            foe(g, ::foe::CRAB, 300);
            tough(g._enemies[0]);
            tough(g._enemies[1]);
            const float full = float(g.fireDamage());
            g.applySplashDamage(g._enemies[0].getPosition(), 200, int(full), -1, true, true);
            check(lost(g._enemies[1]) == full && lost(g._enemies[0]) == float(int(full) / 2),
                  "17.than_lan: nua Mua Lua, con khac an du");
            tough(g._enemies[0]);
            const float in = zoneAt(g, 0, cmap::LAVA);
            g._lavaT = 13;
            for (int i = 0; i < 60; ++i) {
                g._enemies[0].setTravelled(in);
                g.updateEnemies(1 / 60.f);
            }
            check(lost(g._enemies[0]) == 0, "17.than_lan: mien dung nham");
        }
        { // Cua.
            cgame g;
            load(g, 10);
            check(hit(g, ::foe::CRAB, 30, 1) == 16 && hit(g, ::foe::CRAB, 30, -1) == 16, "17.cua: giap 14 hai phia");
            g._enemies.clear();
            foe(g, ::foe::CRAB, 0);
            tough(g._enemies[0]);
            const float in = zoneAt(g, 0, cmap::LAVA);
            g._lavaT = 12.99f;
            g.updateEnemies(1 / 30.f);
            check(lost(g._enemies[0]) > 0, "17.du_lieu: cua bi dot mot nhip");
            g._lavaT = 0;
            g._enemies[0].setTravelled(100);
            auto ar = [&] { return g._enemies[0].armourAt(cenemy::FRONT) * 100 + g._enemies[0].armourAt(cenemy::BACK); };
            tick(g, 5.8f);
            const int cracked = ar();
            tick(g, .4f);
            check(in > 0 && cracked == 202 && ar() == 1414,
                  "17.cua: giap 2 trong 6 giay (" + std::to_string(cracked) + "/" + std::to_string(ar()) + ")");
        }
        { // Rua.
            cgame g;
            load(g, 10);
            foe(g, ::foe::TURTLE, 600);
            auto all = [&](int v) {
                const cenemy& e = g._enemies[0];
                return e.armourAt(cenemy::FRONT) == v && e.armourAt(cenemy::SIDE_ZONE) == v &&
                       e.armourAt(cenemy::BACK) == v;
            };
            bool shell = false;
            for (int i = 0; i < 60 * 30 && !shell; ++i) {
                tick(g, 1 / 60.f);
                shell = all(18);
            }
            check(shell, "17.rua: rut mai giap 18 moi phia");
            g._am = 100;
            g.castAt(cgame::BELL, g._enemies[0].getPosition());
            tick(g, .1f);
            check(all(0), "17.rua: bi go luc rut mai thi giap 0");
        }
        { // Xe tang, Xe cho quan.
            cgame g;
            load(g, 7);
            check(hit(g, ::foe::TANK, 30, 1) == 12 && hit(g, ::foe::TANK, 30, -1) == 29, "17.xe_tang: truoc 18, lung 1");
            g._enemies.clear();
            foe(g, ::foe::APC, 600);
            kill(g, 0);
            check(count(g, ::foe::TROOPER) == 3, "17.xe_cho_quan: no tha 3 Linh May");
            g._enemies.clear();
            foe(g, ::foe::APC, 600);
            g._enemies[0].ring(3);
            tick(g, .2f);
            kill(g, 0);
            check(count(g, ::foe::TROOPER) == 0, "17.xe_cho_quan: no luc dang lui thi khong tha");
        }
        { // Xe pha song.
            cgame g;
            load(g, 7);
            foe(g, ::foe::JAMMER, 600);
            foe(g, ::foe::TROOPER, 640);
            foe(g, ::foe::TROOPER, 940);
            g._am = 100;
            g.castAt(cgame::BELL, g._enemies[0].getPosition() + V(0, 1));
            const bool away = gap(g._enemies[2].getPosition(), g._enemies[0].getPosition()) > 200;
            check(away && g._enemies[0].isReversed() && !g._enemies[1].isReversed(),
                  "17.pha_song: che cho quai quanh, khong che chinh no");
            g._enemies[0].setTravelled(2000);
            g._am = 100;
            g.castAt(cgame::BELL, g._enemies[1].getPosition());
            check(g._enemies[1].isReversed(), "17.pha_song: xa no thi nghe chuong");
        }
        { // Phao dai xich.
            cgame g;
            load(g, 7);
            foe(g, ::foe::FORTRESS, 600);
            const V p = g._enemies[0].getPosition();
            put(g, "GatlingTower", p + V(0, 120));
            put(g, "MortarTower", p + V(0, -200));
            run(g, 3);
            g._towers[0]->stun = g._towers[1]->stun = 0;
            tough(g._enemies[0]);
            auto stunned = [&] { return (g._towers[0]->stun > 0) + (g._towers[1]->stun > 0); };
            auto until = [&](const std::function<bool()>& f) {
                int i = 0;
                for (; i < 60 * 30 && !f(); ++i) {
                    tick(g, 1 / 60.f);
                }
                return i / 60.f;
            };
            until([&] { return g._enemies[0].aimT > 0; });
            const float t = until([&] { return stunned() > 0; });
            check(std::abs(t - 2) < .1f && stunned() == 1,
                  "17.phao_dai: ngam 2 giay roi te 1 tru (" + std::to_string(t) + " s)");
            g._towers[0]->stun = g._towers[1]->stun = 0;
            g._enemies[0].setTravelled(600);
            until([&] { return g._enemies[0].aimT > 0; });
            tick(g, 1);
            g._am = 100;
            g.castAt(cgame::BELL, g._enemies[0].getPosition());
            const bool rung = g._enemies[0].isReversed();
            tick(g, 2.5f);
            check(rung && stunned() == 0, "17.phao_dai: go luc ngam thi hong phat ban");
        }
        { // Tau me.
            cgame g;
            load(g, 8);
            foe(g, ::foe::MOTHERSHIP, 300);
            tough(g._enemies[0]);
            tick(g, 5.8f);
            const int a = count(g, ::foe::DRONE);
            tick(g, .4f);
            const int b = count(g, ::foe::DRONE);
            tick(g, 6);
            const int c = count(g, ::foe::DRONE);
            check(a == 0 && b == 2 && c == 4, "17.tau_me: moi 6 giay tha 2 may bay con (" + std::to_string(a) + "/" +
                                                  std::to_string(b) + "/" + std::to_string(c) + ")");
            g._enemies.erase(g._enemies.begin() + 1, g._enemies.end());
            g._enemies[0].setTravelled(900);
            g._enemies[0].skill = 5.9f;
            g._enemies[0].ring(20);
            tick(g, 8);
            check(g._enemies[0].isReversed() && count(g, ::foe::DRONE) == 0, "17.tau_me: dang lui thi khong tha");
        }
    }

    // ------------------------------------------------------------ 18. khi tai
    static float fireFor(cgame& g, float s) { // chi tru ban, quai dung yen
        const float before = lost(g._enemies[0]);
        for (int i = 0; i < int(s * 60 + .5f); ++i) {
            for (auto& t : g._towers) {
                t->update(sf::seconds(1 / 60.f), g._enemies, g._bullets);
            }
            g.updateBullets(sf::seconds(1 / 60.f));
            g.handleCollisions();
        }
        return lost(g._enemies[0]) - before;
    }

    static void arms() {
        fresh();
        for (int m = 1; m <= 10; ++m) {
            cgame g;
            load(g, m);
            g._money = 100000;
            std::set<std::string> got;
            for (int k = 0; k < 5; ++k) {
                g._placing.clear();
                g.handleKey(sf::Keyboard::Key(sf::Keyboard::Num1 + k));
                got.insert(g._placing);
            }
            const std::set<std::string> arm = { "GatlingTower", "MortarTower", "SamTower", "MineTower",
                                                "SpeakerTower" },
                                        old = { "ArcherTower", "CannonTower", "IceTower", "TeslaTower",
                                                "BallistaTower" };
            check(got == (m == 7 || m == 8 ? arm : old), "18.phim_1_5 MAP_" + std::to_string(m));
        }
        cgame g;
        load(g, 7);
        { // Sung xoay.
            foe(g, 0, 600);
            tough(g._enemies[0]);
            put(g, "GatlingTower", g._enemies[0].getPosition() + V(0, 100));
            g._towers[0]->_currentState = cbasictower::IDLE;
            const float first = fireFor(g, 1);
            fireFor(g, 2);
            const float late = fireFor(g, 1);
            check(first > 0 && late > first * 1.4f,
                  "18.sung_xoay: ban lau thi nhanh hon (" + std::to_string(first) + " -> " + std::to_string(late) + ")");
        }
        { // Coi.
            g._towers.clear();
            g._enemies.clear();
            foe(g, ::foe::TROOPER, 600);
            const V p = g._enemies[0].getPosition();
            auto* m = put(g, "MortarTower", p + V(0, 139));
            const int close = m->findTarget(g._enemies);
            auto* reach = put(g, "MortarTower", p + V(0, 142));
            check(close == -1 && reach->findTarget(g._enemies) == g._enemies[0].getId(), "18.coi: gan hon 140 px thi bo");
            g._enemies.clear();
            foe(g, ::foe::DRONE, 600);
            auto* c = put(g, "MortarTower", g._enemies[0].getPosition() + V(0, 250));
            check(c->findTarget(g._enemies) == -1, "18.coi: khong ban quai bay");
        }
        { // Ten lua.
            g._towers.clear();
            g._enemies.clear();
            foe(g, 0, 700);
            foe(g, ::foe::DRONE, 0);
            const V p = g._enemies[0].getPosition();
            g._enemies[1].setPosition(cpoint(p + V(60, 0)));
            auto* s = put(g, "SamTower", p + V(0, 150));
            check(s->findTarget(g._enemies) == g._enemies[1].getId(), "18.ten_lua: uu tien quai bay du di sau");
            const float one = float(s->damage()), n = float(s->getCurrentLevelData().count);
            for (int type : { 0, int(::foe::DRONE) }) {
                g._enemies.clear();
                g._bullets.clear();
                g._towers.clear();
                foe(g, type, 700);
                tough(g._enemies[0]);
                put(g, "SamTower", g._enemies[0].getPosition() + V(0, 150))->_currentState = cbasictower::IDLE;
                const float d = fireFor(g, 2.4f),
                            want = n * (type == 0 ? float(int(one) / 2) : one);
                check(d == want, std::string("18.ten_lua: ") + (type ? "bay an du" : "bo an nua") + " (" +
                                     std::to_string(d) + " / " + std::to_string(want) + ")");
            }
        }
        { // Tram min.
            g._towers.clear();
            g._enemies.clear();
            g._bullets.clear();
            foe(g, 0, 600);
            const V p = g._enemies[0].getPosition();
            g._enemies.clear();
            g._money = 100000;
            auto* t = put(g, "MineTower", p + V(0, 80));
            bool within = true;
            auto wait = [&](float s) {
                for (int i = 0; i < int(s * 30); ++i) {
                    t->update(sf::seconds(1 / 30.f), g._enemies, g._bullets);
                    g.stepArms(1 / 30.f);
                    within &= g.minesOf(t->getId()) <= t->getCurrentLevelData().count;
                }
            };
            wait(60);
            check(within && g.minesOf(t->getId()) == 3, "18.min: day thi dung o 3 qua cap 1");
            g._mines.clear();
            g.refillMines(); // nhu sau khi tai ban luu
            check(g.minesOf(t->getId()) == 3, "18.min: rai lai khong vuot so qua");
            g._selected = t;
            g.sellSelected();
            g.sellSelected();
            run(g, .5f);
            check(g._towers.empty() && g._mines.empty(), "18.min: ban tram thi min bien mat");
        }
        { // Loa vong.
            g._towers.clear();
            g._enemies.clear();
            g._mines.clear();
            foe(g, 0, 600);
            const V p = g._enemies[0].getPosition();
            put(g, "SpeakerTower", p + V(0, 60));
            put(g, "SpeakerTower", p + V(60, 60));
            run(g, 3);
            g._enemies[0].setTravelled(600);
            g._am = 100;
            const V remote = g._enemies[0].getPosition() + V(600, 0);
            g.castAt(cgame::BELL, remote);
            const bool direct = g._enemies[0].isReversed();
            const size_t queued = g._echoes.size();
            size_t most = queued;
            for (int i = 0; i < 120; ++i) {
                g.stepArms(1 / 60.f);
                most = std::max(most, g._echoes.size());
            }
            check(!direct && g._enemies[0].isReversed(), "18.loa: tieng vong go duoc quai ngoai vong chuong");
            check(queued == 2 && most == 2 && g._echoes.empty(), "18.loa: moi loa vong dung mot lan");
            auto gain = [&](bool speakers) {
                if (!speakers) {
                    g._towers.clear();
                }
                g._enemies.clear();
                foe(g, 0, 600);
                g._am = 0;
                kill(g, 0);
                return g._am;
            };
            const float with = gain(true), without = gain(false);
            check(with > without && without > 0,
                  "18.loa: ha quai gan loa them Am (" + std::to_string(with) + "/" + std::to_string(without) + ")");
        }
    }

    // ------------------------------------------------------------ 19. du lieu
    static void data() {
        fresh();
        check(mapDefs().size() == 10, "19.dung 10 map");
        for (int m = 1; m <= 10; ++m) {
            const std::string tag = " MAP_" + std::to_string(m);
            cgame g;
            load(g, m);
            check(g._availableEnemyTypes.size() == 28, "19.28 loai quai" + tag);
            const int waves = m <= 3 ? 8 : 10;
            check(g.totalWavesForCurrentMap() == waves, "19.so dot" + tag);
            // Kich ban ghi so quai goc; moi nhom thuong lech nhieu nhat 1 con, trum dung nhu ghi.
            const auto& script = mapDef("MAP_" + std::to_string(m)).script;
            bool valid = true, fits = true, boss = true;
            for (unsigned seed : { 1u, 2u, 99u, 12345u, 777u }) {
                g._rng.seed(seed);
                for (int w = 1; w <= waves; ++w) {
                    const auto q = g.makeWaveComposition(w);
                    int b = 0;
                    std::map<int, int> got;
                    for (int t : q) {
                        ++got[t];
                        const bool ok = t >= 0 && t < 28;
                        valid &= ok;
                        b += ok && g._availableEnemyTypes[t].boss;
                    }
                    if (m >= 5) {
                        fits &= got.size() == script[w - 1].size();
                        for (auto& p : script[w - 1]) {
                            fits &= std::abs(got[p.first] - p.second) <= (g._availableEnemyTypes[p.first].boss ? 0 : 1);
                        }
                    }
                    boss &= b == (w == 10 ? 1 : 0);
                }
            }
            check(valid, "19.loai trong dot hop le" + tag);
            if (m >= 5) {
                check(fits, "19.moi nhom quai lech kich ban nhieu nhat 1 con, trum dung so" + tag);
            }
            if (m >= 7) {
                check(boss, "19.dung 1 trum o dot 10" + tag);
            }
        }
    }

    // ------------------------------------------------------------ 20. luu tai map moi
    static void newSaves() {
        fresh();
        for (int m = 7; m <= 10; ++m) {
            const std::string tag = " MAP_" + std::to_string(m);
            cgame g, k;
            load(g, m);
            g._money = 5000;
            const auto cells = nearCells(g);
            const auto order = cgame::towerOrder(m <= 8 ? 1 : 0);
            for (int i = 0; i < 5; ++i) {
                g.tryBuild(order[i], cells[i * 3]);
            }
            run(g, 3);
            g._currentWave = 3;
            g.requestNextWave();
            run(g, 5);
            foe(g, m <= 8 ? ::foe::TANK : ::foe::CRAB, 500);
            foe(g, m <= 8 ? ::foe::DRONE : ::foe::LEECH, 300);
            g._am = 37;
            g._money = 1234;
            g._lavaT = m == 10 ? 11.5f : 0;
            const size_t towers = g._towers.size(), foes = g._enemies.size();
            check(towers == 5 && foes >= 3 && g.saveGame(A), "20.luu giua tran" + tag);
            load(k, m);
            const bool ok = k.loadGame(A);
            check(ok && k._towers.size() == towers && k._enemies.size() == foes && std::abs(k._am - 37) < .01f &&
                      k._money == 1234 && k._currentWave == 4 && std::abs(k._lavaT - g._lavaT) < .01f,
                  "20.tai giu so quai, tru, Am, vang, dot" + tag);
            bool mines = true;
            for (auto& t : k._towers) {
                mines &= t->getTypeId() != "MineTower" || k.minesOf(t->getId()) <= t->getCurrentLevelData().count;
            }
            check(mines, "20.tai xong min khong qua so" + tag);
            auto L = lines(read(A));
            auto edited = [&](const std::string& key, const std::string& with) { // thay / xoa dong dau co khoa
                auto v = L;
                for (size_t i = 0; i < v.size(); ++i) {
                    if (v[i].rfind(key + " ", 0) == 0) {
                        if (with.empty()) {
                            v.erase(v.begin() + i);
                        }
                        else {
                            v[i] = with;
                        }
                        break;
                    }
                }
                write(B, join(v));
                load(k, m);
                return k.loadGame(B);
            };
            check(edited("lava", "") && k._towers.size() == towers && k._enemies.size() == foes && k._lavaT == 0,
                  "20.tep thieu dong lava van doc" + tag);
            for (const char* bad : { "28", "999", "-1" }) {
                check(edited("enemy", std::string("enemy ") + bad + " 10 100 100 1") && k._enemies.size() == foes - 1 &&
                          k._towers.size() == towers,
                      std::string("20.chi so quai la ") + bad + " bo dong do" + tag);
            }
            check(edited("tower", "tower LaserTower 1 210 210") && k._towers.size() == towers - 1 &&
                      k._enemies.size() == foes,
                  "20.ten tru la bo dong do" + tag);
        }
        auto from = [](const std::string& s) {
            write(PR, s);
            Progress p;
            p.file = PR;
            p.load();
            return p;
        };
        Progress p = from("shards 5\nup 0 0 0 0 0 0 0 0\nreducefx 0\n");
        check(p.shards == 5 && p.soundOn && p.musicOn && p.volume == 50, "20.progress cu: bat, bat, 50");
        p = from("sound 0\nmusic 0\nvolume 30\n");
        check(!p.soundOn && !p.musicOn && p.volume == 30, "20.doc am thanh da luu");
        p = from("sound abc\nmusic\nvolume xyz\n");
        check(p.soundOn && p.musicOn && p.volume == 50, "20.dong hong giu mac dinh");
        p = from("sound 7\nvolume\n");
        check(p.soundOn && p.volume == 50, "20.gia tri bat tat hong giu mac dinh");
        check(from("volume -20\n").volume == 0 && from("volume 999\n").volume == 100, "20.volume kep 0-100");
        p = from("crown MAP_10\ncrown MAP_11\ncrown rac\ncrown\ncrown MAP_100\n");
        check(p.crowns == std::set<std::string>{ "MAP_10" }, "20.vuong mien: chi MAP_10");
    }
};

// ---------------------------------------------------------------- 10. tien trinh
static void progressFile() {
    std::remove(PR);
    Progress d;
    d.file = PR;
    d.load();
    check(d.shards == 0 && d.spent() == 0 && d.stars.empty() && d.best.empty() && d.crowns.empty(),
          "10.thieu tep: mac dinh");
    Progress a;
    a.file = PR;
    a.shards = 123;
    for (int i = 0; i < UP_COUNT; ++i) {
        a.up[i] = i % 4;
    }
    a.stars = { { "MAP_1", 3 }, { "MAP_2", 1 } };
    a.best = { { "MAP_3", 27 } };
    a.crowns = { "MAP_1" };
    a.seen = { 0, 5, 13 };
    a.reduceFx = true;
    a.save();
    Progress b;
    b.file = PR;
    b.load();
    check(b.shards == 123 && std::equal(a.up, a.up + UP_COUNT, b.up) && b.stars == a.stars && b.best == a.best &&
              b.crowns == a.crowns && b.seen == a.seen && b.reduceFx,
          "10.luu roi tai giong nhau");
    auto from = [](const std::string& s) {
        write(PR, s);
        Progress p;
        p.file = PR;
        p.load();
        return p;
    };
    Progress p = from("shards -50\nup 9 -1 4 3 2 1 0 7\n");
    check(p.shards == 0, "10.manh am");
    bool in = true;
    for (int l : p.up) {
        in &= l >= 0 && l <= 3;
    }
    check(in, "10.bac nang cap ngoai [0,3]");
    p = from("stars MAP_1 99\nstars MAP_2 -4\n");
    check(p.stars["MAP_1"] <= 3 && p.stars["MAP_2"] >= 0, "10.sao ngoai [0,3] khong nhan nguyen xi (ra " +
                                                              std::to_string(p.stars["MAP_1"]) + ", " +
                                                              std::to_string(p.stars["MAP_2"]) + ")");
    p = from("best MAP_1 -7\n");
    check(p.best["MAP_1"] >= 0, "10.ky luc am (ra " + std::to_string(p.best["MAP_1"]) + ")");
    p = from("rac rac\nshards abc\nup x y\nstars MAP_1\ncrown MAP_77\nseen a b\nreducefx q\nstars MAP_2 2\n");
    check(p.shards == 0 && p.spent() == 0 && !p.stars.count("MAP_1") && p.stars["MAP_2"] == 2 && p.crowns.empty(),
          "10.dong hong bi bo qua, dong sau van doc");
    p = from("shards 77\nshards abc\n");
    check(p.shards == 77, "10.dong manh hong khong xoa so manh da doc (ra " + std::to_string(p.shards) + ")");
    std::mt19937 r(77);
    bool ok = true;
    static const char* w[] = { "shards",         "up",  "stars", "best", "crown", "seen", "reducefx", "MAP_1", "-9",
                               "99999999999999", "nan", "3",     "x",    "\n",    "\n",   "\xff" };
    for (int it = 0; it < 600; ++it) {
        std::string s;
        for (int i = int(r() % 40); i > 0; --i) {
            s += std::string(w[r() % 16]) + (r() % 8 ? " " : "");
        }
        try {
            Progress q = from(s);
            ok &= q.shards >= 0;
            for (int l : q.up) {
                ok &= l >= 0 && l <= 3;
            }
        } catch (...) {
            ok = false;
        }
    }
    check(ok, "10.fuzz 600: khong crash, manh va bac trong khoang");
}

// ---------------------------------------------------------------- 11. bang diem
static void board() {
    write(LB, "100 5 12.5 An\n900 40 300 Đỗ Ẩn Ưng\n500 20 60 Nguyễn Văn A\n");
    {
        Leaderboard b(LB);
        auto& s = b.getScores();
        check(s.size() == 3 && s[0].score == 900 && s[0].playerName == "Đỗ Ẩn Ưng" && s[1].score == 500 &&
                  s[2].playerName == "An" && s[0].mode == 0 && s[2].enemiesDefeated == 5,
              "11.tep cu khong co cot che do, sap giam dan");
    }
    write(LB, "900 40 300 Một\nhong het ca\n500 abc 60 Hai\n100 5 12.5 Ba\n");
    {
        Leaderboard b(LB);
        b.addScore("Bốn", 50, 1, 1);
    }
    {
        Leaderboard b(LB);
        check(b.getScores().size() == 3 && b.getScores()[1].playerName == "Ba" && b.getScores()[2].playerName == "Bốn",
              "11.dong hong: chi mat dong do, cac dong sau con nguyen ca sau khi ghi them");
    }
    std::remove(LB);
    {
        Leaderboard b(LB);
        b.addScore("Trần  Thị Bé Ỗ", 10, 1, 1.5f, HARD);
        b.addScore("  dau cach ", 30, 2, 2, ENDLESS);
        b.addScore("", 20, 3, 3, CAMPAIGN);
        b.addScore("123 456", 30, 4, 4);
    }
    {
        Leaderboard b(LB);
        auto& s = b.getScores();
        auto has = [&](const std::string& n, long sc, int m) {
            return std::any_of(s.begin(), s.end(),
                               [&](const ScoreEntry& e) { return e.playerName == n && e.score == sc && e.mode == m; });
        };
        check(s.size() == 4 && has("Trần  Thị Bé Ỗ", 10, HARD) && has("  dau cach ", 30, ENDLESS) &&
                  has("", 20, CAMPAIGN) && has("123 456", 30, CAMPAIGN),
              "11.ten tieng Viet va khoang trang luu/tai dung, giu che do");
        bool sorted = true;
        for (size_t i = 1; i < s.size(); ++i) {
            sorted &= s[i - 1].score >= s[i].score;
        }
        check(sorted, "11.giam dan");
    }
    bool ok = true;
    std::mt19937 r(5);
    static const char* w[] = {
        "100", "-5", "abc", "1e39", "nan", "99999999999999999999", "\t", "\n", " ", "Ơ", "\xff"
    };
    for (int it = 0; it < 400; ++it) {
        std::string s;
        for (int i = int(r() % 40); i > 0; --i) {
            s += std::string(w[r() % 11]) + " ";
        }
        write(LB, s);
        try {
            Leaderboard b(LB);
            for (size_t i = 1; i < b.getScores().size(); ++i) {
                ok &= b.getScores()[i - 1].score >= b.getScores()[i].score;
            }
            b.addScore("x", 1, 1, 1);
        } catch (...) {
            ok = false;
        }
    }
    check(ok, "11.fuzz 400: dong hong khong lam crash, van sap xep");
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    std::cout.setstate(std::ios::failbit);
    std::cerr.setstate(std::ios::failbit);
    SoundManager::isGlobalSoundEnabled = false;
    fresh();
    sf::RenderWindow w;
    openHidden(w, 1920, 1080);
    applyLetterboxView(w);
    const std::pair<const char*, std::function<void()>> all[] = {
        { "1", Harness::bell },     { "2", Harness::armour },  { "3", Harness::economy }, { "4", Harness::harmony },
        { "5", Harness::forge },    { "6", Harness::rewards }, { "7", Harness::hard },    { "8", Harness::endless },
        { "9", Harness::saveLoad }, { "10", progressFile },    { "11", board },           { "12", Harness::timing },
        { "13", Harness::aim },     { "14", Harness::maps },
        { "15", Harness::keys },    { "16", Harness::zones },  { "17", Harness::monsters },
        { "18", Harness::arms },    { "19", Harness::data },   { "20", Harness::newSaves }
    };
    sf::Clock total;
    for (auto& s : all) {
        sf::Clock c;
        printf("== muc %s\n", s.first);
        try {
            s.second();
        } catch (const std::exception& e) {
            check(false, std::string("muc ") + s.first + " nem ngoai le: " + e.what());
        }
        printf("   (%.1f s)\n", c.getElapsedTime().asSeconds());
    }
    for (const char* f : { A, B, C, PR, LB }) {
        std::remove(f);
        std::remove((std::string(f) + ".tmp").c_str());
    }
    printf("%d dat, %d hong, %.1f s\n", passed, failed, total.getElapsedTime().asSeconds());
    return failed != 0;
}
