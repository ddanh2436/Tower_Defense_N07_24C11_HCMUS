// Kiem thu khong can nguoi choi: chay dung ma cua game tren cua so an. Thu muc lam viec phai la Tower/.
//   h test                                luat choi, luu/tai, phim chuot, tep thieu, ten asset
//   h audit                               soi moi man: nut du to, chu khong de nhau, khong tran khung
//   h app                                 choi that qua hang doi su kien: menu, tran, luu, thua, thang
//   h shots | shots768                    chup moi man vao shots/ (1920x1080 hoac 1366x768)
//   h bot <map 0-5> <0|1> <so van> [loai tru 0-5, -1 = tat ca] [hat giong goc] [che do 0 | 2]
//                                         1 = co dung ky nang; che do 2 = Thu thach (enum Mode)
//   h perf                                thoi gian ve va tinh
//   h thumbs                              ve lai anh nho bon map cu vao assets/new
// Ma thoat khac 0 khi co loi. Khong mode nao doc hay ghi savegame.txt, leaderboards.txt, progress.txt cua nguoi choi.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <regex>
#include <sstream>
#include <SFML/OpenGL.hpp>
#include <Windows.h>
#include "GameView.h"
#include "SoundManager.h"
#include "TextureManager.h"
#include "cnewtowers.h"
#include "screens.h"
#include "app.h"
#include "Leaderboard.h"
#include "cgame.h"
using V = sf::Vector2f;
static std::vector<MapInfo> MAPS = {
    { "MAP_1", "Ngoại Ô", "data/map1.txt" },    { "MAP_2", "Thị Trấn", "data/map2.txt" },
    { "MAP_3", "Đồng Quê", "data/map3.txt" },   { "MAP_4", "Dinh Thự", "data/map4.txt" },
    { "MAP_5", "Rừng Sương", "data/map5.txt" }, { "MAP_6", "Đỉnh Tuyết", "data/map6.txt" }
};

static const char* const SAVE = "data/_test_save.txt";
static int failed = 0; // so phep thu hong, so anh khong luu duoc

static void check(bool c, const char* s) {
    printf("%s %s\n", c ? "DAT  " : "HONG ", s);
    failed += !c;
}

// Tien trinh trang cho mode dang chay. Duong dan rong = khong ghi ra dia.
static Progress& freshProgress(const std::string& file = "") {
    progress() = Progress();
    progress().file = file;
    return progress();
}

static void grab(sf::RenderWindow& w, const std::string& f) {
    sf::Texture t;
    t.create(w.getSize().x, w.getSize().y);
    t.update(w);
    w.display();
    if (!t.copyToImage().saveToFile(f)) {
        puts(("KHONG LUU DUOC " + f).c_str());
        ++failed;
    }
}

struct Harness {
    static float cover(cgame& g, int r, int c, float R) {
        const V p = g._map->getPixelPosition((float)r, (float)c).toVector2f();
        float s = 0;
        auto& a = g._map->getEnemyPath();
        for (size_t i = 1; i < a.size(); ++i) {
            V u = a[i - 1].toVector2f(), v = a[i].toVector2f();
            const float L = std::hypot(v.x - u.x, v.y - u.y);
            const int n = std::max(1, int(L / 20));
            for (int k = 0; k < n; ++k) {
                const V q = u + (v - u) * ((k + .5f) / n);
                if (std::hypot(q.x - p.x, q.y - p.y) <= R) {
                    s += L / n;
                }
            }
        }
        return s;
    }

    // bot: strat 0..4 = chi mot loai tru, 5 = tron
    static void bot(cgame& g, int strat) {
        static const int MIX[] = { 0, 1, 2, 3, 4, 0, 3, 1 };
        for (int it = 0; it < 30; ++it) {
            const std::string ty = cgame::towerOrder()[strat < 5 ? strat : MIX[g._towers.size() % 8]];
            if (g._towers.size() >= 4) {
                cbasictower* up = nullptr;
                for (auto& t : g._towers) {
                    if (t->canUpgrade() && !t->isBusy() && (!up || t->getUpgradeCost() < up->getUpgradeCost())) {
                        up = t.get();
                    }
                }
                if (up && up->getUpgradeCost() < g.towerCost(ty) * 1.4f) {
                    if (g._money < up->getUpgradeCost()) {
                        return;
                    }
                    g._selected = up;
                    g.upgradeSelected();
                    g._selected = nullptr;
                    continue;
                }
            }
            if (g._money < g.towerCost(ty)) {
                return;
            }
            float best = 0;
            sf::Vector2i b(-1, -1);
            const float R = g._towerBlueprints[ty][0].range;
            for (int r = 0; r < 18; ++r) {
                for (int c = 0; c < 32; ++c) {
                    if (g.canBuildAt({ c, r })) {
                        const float s = cover(g, r, c, R);
                        if (s > best) {
                            best = s;
                            b = { c, r };
                        }
                    }
                }
            }
            if (b.x < 0 || !g.tryBuild(ty, b)) {
                return;
            }
        }
    }

    // Go chuong va goi lua vao con di dau khi no qua 55% duong.
    static void spells(cgame& g) {
        cenemy* lead = nullptr;
        for (auto& e : g._enemies) {
            if (e.isAlive() && (!lead || e.travelled() > lead->travelled())) {
                lead = &e;
            }
        }
        if (!lead) {
            return;
        }
        float L = 0;
        auto& a = g._map->getEnemyPath();
        for (size_t i = 1; i < a.size(); ++i) {
            L += std::hypot(a[i].x - a[i - 1].x, a[i].y - a[i - 1].y);
        }
        if (lead->travelled() > L * .55f) {
            if (g.castReady(cgame::FIRE)) {
                g.castAt(cgame::FIRE, lead->getPosition());
            }
            if (g.castReady(cgame::BELL)) {
                g.castAt(cgame::BELL, lead->getPosition());
            }
        }
    }

    static void step(cgame& g, float s) {
        for (int i = 0; i < int(s * 60); ++i) {
            g.update(sf::seconds(1 / 60.f));
        }
    }

    static void botRun(int map, int strat, int N, bool sp, int seed, int mode) {
        int win = 0, wave = 0;
        float lives = 0;
        double ms = 0;
        long fr = 0;
        for (int k = 0; k < N; ++k) {
            cgame g;
            g._rng.seed(seed + k + 1);
            g.setMode(mode);
            g.loadMap(MAPS[map].id, MAPS[map].dataFile);
            g.ensurePendingWave();
            g._instructionsDismissed = true;
            bot(g, strat);
            g.requestNextWave();
            const auto t0 = std::chrono::steady_clock::now();
            long f = 0;
            while (!g.isGameOver() && f < 30 * 60 * 40) {
                if (f % 15 == 0) {
                    g.chooseEvent(-1);
                    bot(g, strat);
                    if (sp) {
                        spells(g);
                    }
                }
                g.update(sf::seconds(1 / 30.f));
                ++f;
            }
            ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            fr += f;
            win += g.hasWon();
            wave += g._currentWave;
            lives += g._lives;
        }
        static const char* S[] = { "cung", "phao", "bang", "set", "no", "tron" };
        printf("%s %-5s %s thang %d/%d dot TB %.1f mang TB %.1f update %.3f ms\n", MAPS[map].id.c_str(), S[strat],
               sp ? "co chuong+lua" : "khong ky nang", win, N, wave / (float)N, lives / N, ms / fr);
        fflush(stdout);
    }

    static void shots(unsigned W, unsigned H, const std::string& sfx);
    static void test();
    static void testCombat();
    static void testInput(sf::RenderWindow& w);
    static void testSave(sf::RenderWindow& w);
    static void testFixes(sf::RenderWindow& w);
    static void testFeedback(sf::RenderWindow& w);
    static void testProgress();
    static void testHard(sf::RenderWindow& w);
    static void testMissingFiles(sf::RenderWindow& w);
    static void testFlash();
    static void testFrameRate();
    static void testNoAssets(sf::RenderWindow& w);
    static void testAssets();
    static void testScenery();
    static void audit();
    static void crowd(cgame& g, float at);
    static std::string floatsBad(cgame& g);
    static void app();
    static void perf();
    static void thumbs();
};

static sf::Event mouse(sf::RenderWindow& w, V p, bool click) {
    const sf::Vector2i q = w.mapCoordsToPixel(p);
    sf::Event e;
    if (click) {
        e.type = sf::Event::MouseButtonPressed;
        e.mouseButton = { sf::Mouse::Left, q.x, q.y };
    }
    else {
        e.type = sf::Event::MouseMoved;
        e.mouseMove = { q.x, q.y };
    }
    return e;
}

static sf::Event keyEv(sf::Keyboard::Key k) {
    sf::Event e;
    e.type = sf::Event::KeyPressed;
    e.key = {};
    e.key.code = k;
    return e;
}

static void frame(sf::RenderWindow& w, cgame& g, const std::string& f) {
    w.clear();
    g.render(w);
    grab(w, f);
}

void Harness::shots(unsigned W, unsigned H, const std::string& sx) {
    sf::RenderWindow w(sf::VideoMode(W, H), "shot", sf::Style::None);
    w.setVisible(false);
    applyLetterboxView(w);
    const std::string D = "shots/";
    std::filesystem::create_directories(D);
    Progress& pr = freshProgress();
    for (int i = 0; i < 12; ++i) {
        pr.seen.insert(i);
    }
    pr.shards = 95;
    pr.up[UP_BACK] = 2;
    pr.up[UP_RADIUS] = 1;
    pr.up[UP_GOLD] = 3;
    pr.stars = { { "MAP_1", 3 }, { "MAP_2", 2 }, { "MAP_3", 1 } };
    pr.best["MAP_5"] = 14;
    cgame g;
    int shotMode = CAMPAIGN;
    // Mot tran dang o dot 'wave', bot da xay het tien, roi chay them t giay.
    auto fill = [&](int map, int wave, int money, float t) {
        g.setMode(shotMode);
        g.loadMap(MAPS[map].id, MAPS[map].dataFile);
        g._currentWave = wave - 1;
        g._levelIsActive = true;
        g._money = money;
        g.ensurePendingWave();
        g._instructionsDismissed = true;
        bot(g, 5);
        g._money = 236;
        g.fx.clear();
        step(g, 1.2f);
        if (t > 0) {
            g.requestNextWave();
            step(g, t);
        }
    };
    // Cho toi luc tru ban ro: it nhat k vien dan va 7 con tren man.
    auto busy = [&](size_t k) {
        for (int i = 0; i < 1500; ++i) {
            int on = 0;
            for (auto& e : g._enemies) {
                on += e.isAlive() && e.getPosition().x > 90;
            }
            if (g._bullets.size() >= k && on > 6) {
                break;
            }
            g.update(sf::seconds(1 / 60.f));
            if (g._enemies.empty() && !g._waveInProgress) {
                break;
            }
        }
    };

    // ---- man ngoai tran
    ui::In in;
    int cur = 11;
    scr::MapSel ms;
    ms.cur = 4;
    auto ui_ = [&](const char* n, auto fn) {
        for (int i = 0; i < 2; ++i) {
            w.clear();
            ui::begin(w);
            fn();
            if (!i) {
                w.display();
            }
        }
        grab(w, D + "ui_" + n + sx + ".png");
    };
    ui_("menu", [&] { scr::menu(w, in, "Rừng Sương, đợt 6"); });
    ui_("map", [&] { scr::maps(w, in, MAPS, g, ms); });
    in.m = { 1634, 825 };
    ui_("map_khoa", [&] { scr::maps(w, in, MAPS, g, ms); });
    in.m = {};
    pr.stars["MAP_4"] = 3;
    pr.crowns = { "MAP_1", "MAP_4" };
    ms.cur = 3;
    ms.mode = HARD;
    ui_("map_thuthach", [&] { scr::maps(w, in, MAPS, g, ms); });
    pr.crowns.clear();
    in.m = { 760, 240 };
    ui_("shop", [&] { scr::shop(w, in); });
    in.m = {};
    ui_("book", [&] { scr::book(w, in, g, cur); });

    // ---- tran o Rung Suong: dat tru, go chuong vao dam dong nhat, bang tru, the su kien, man thang
    fill(4, 6, 1700, 0);
    g._inIntermission = true;
    g._intermissionTimer = sf::seconds(9);
    g._eventDoneWave = 99;
    step(g, .3f);
    g.handleInput(keyEv(sf::Keyboard::Num5), w);
    g.handleInput(mouse(w, { 1110, 510 }, false), w);
    frame(w, g, D + "play_place" + sx + ".png");
    g.cancelPendingAction();
    fill(4, 8, 2300, 13);
    busy(5);
    g._bannerT = 0;
    frame(w, g, D + "play_mist" + sx + ".png");
    {
        cenemy* e = nullptr;
        int top = 0;
        for (auto& q : g._enemies) {
            if (q.isAlive()) {
                int n = 0;
                for (auto& o : g._enemies) {
                    const V d = o.getPosition() - q.getPosition();
                    n += o.isAlive() && o.getTypeIndex() != 12 && std::hypot(d.x, d.y) < 200;
                }
                if (n > top) {
                    top = n;
                    e = &q;
                }
            }
        }
        if (e) {
            g._am = 100;
            const V p = e->getPosition();
            g.castAt(cgame::BELL, p);
            step(g, .26f);
            g.handleInput(mouse(w, p, false), w);
            frame(w, g, D + "play_bell" + sx + ".png");
            g._selected = g._towers[4].get();
            frame(w, g, D + "ui_tower" + sx + ".png");
            g._selected = nullptr;
        }
    }
    g._eventChoices = { cgame::EV_RED, cgame::EV_MARKET };
    g.handleInput(mouse(w, { 700, 500 }, false), w);
    frame(w, g, D + "ui_event" + sx + ".png");
    g._eventChoices.clear();
    g._levelWon = true;
    g._lives = 15;
    g._levelTime = sf::seconds(431);
    int fc = 0;
    w.clear();
    g.render(w);
    ui::begin(w);
    scr::finish(w, in, g, 50, 3, fc);
    grab(w, D + "ui_win" + sx + ".png");

    // ---- cai dat, tam dung, thua, huong dan
    ui_("settings", [&] { scr::settings(w, in); });
    int lc = 0;
    w.clear();
    g._levelWon = false;
    g.render(w);
    scr::list(w, in, "Tạm dừng", { "Chơi tiếp", "Chơi lại màn này", "Thoát ra menu" }, lc);
    grab(w, D + "ui_pause" + sx + ".png");
    g._isGameOver = true;
    w.clear();
    g.render(w);
    scr::finish(w, in, g, 0, 3, lc);
    grab(w, D + "ui_lose" + sx + ".png");
    fill(4, 1, 320, 0);
    g._towers.clear();
    g._currentWave = 0;
    g._instructionsDismissed = false;
    frame(w, g, D + "ui_help" + sx + ".png");

    // ---- Dinh Tuyet: the quai moi, Mua Lua; trum dam dat; Giong To; bon map cu
    pr.seen.erase(9);
    fill(5, 8, 2600, 15);
    busy(5);
    g._bannerT = 0;
    frame(w, g, D + "play_snow" + sx + ".png");
    {
        g._fireCd = 0;
        cenemy* e = nullptr;
        for (auto& q : g._enemies) {
            if (q.isAlive() && (!e || q.travelled() > e->travelled())) {
                e = &q;
            }
        }
        if (e) {
            g.handleInput(mouse(w, { 1300, 700 }, false), w);
            g.castAt(cgame::FIRE, e->getPosition());
            step(g, .5f);
            frame(w, g, D + "play_fire" + sx + ".png");
        }
    }
    pr.seen.insert(9);
    fill(4, 10, 3600, 1);
    g._pendingSpawns.push_back({ 13, 1300, 1 });
    step(g, 14);
    g._bannerT = 0;
    for (auto& e : g._enemies) {
        if (e.getTypeIndex() == 13) {
            e.skill = 6.9f;
        }
    }
    step(g, .35f);
    frame(w, g, D + "play_boss" + sx + ".png");
    g._event = cgame::EV_STORM;
    g._bolt = 2.95f;
    step(g, .1f);
    frame(w, g, D + "play_storm" + sx + ".png");
    for (int m = 0; m < 4; ++m) {
        fill(m, 5, 1500, 11);
        g._bannerT = 0;
        frame(w, g, D + "old_map" + std::to_string(m + 1) + sx + ".png");
        // Dat tru tren nen moi: luoi, mui ten, tam ban phai doc ro.
        fill(m, 4, 900, 0);
        g.handleInput(keyEv(sf::Keyboard::Num1), w);
        g.handleInput(mouse(w, m == 1 ? V(750, 630) : m == 2 ? V(1050, 450) : V(630, 810), false), w);
        frame(w, g, D + "place_map" + std::to_string(m + 1) + sx + ".png");
        g.cancelPendingAction();
    }

    // ---- bang xep hang, gioi thieu, nhap ten, bang dot, ban tru, thieu vang, lot cong
    std::vector<ScoreEntry> sc;
    for (int i = 0; i < 7; ++i) {
        sc.push_back({ i % 2 ? "Bảo Hân" : "Người chơi", 14200 - i * 1370, 148 - i * 12, 512.f + i * 37,
                       i % 3 == 1 ? HARD : CAMPAIGN });
    }
    ui_("scores", [&] { scr::scores(w, in, sc); });
    ui_("about", [&] { scr::about(w, in); });
    fill(0, 5, 900, 6);
    g._levelWon = true;
    sf::String nm = L"H\u1EA1nh An";
    w.clear();
    g.render(w);
    ui::begin(w);
    scr::askName(w, in, nm, 14200);
    grab(w, D + "ui_name" + sx + ".png");
    fill(4, 9, 2400, 0);
    g._inIntermission = true;
    g._intermissionTimer = sf::seconds(9);
    g._eventDoneWave = 99;
    step(g, .3f);
    g.handleInput(mouse(w, { 905, 76 }, false), w);
    frame(w, g, D + "play_banner" + sx + ".png");
    g._selected = g._towers[1].get();
    g._money = 40;
    g._sellArm = 2;
    frame(w, g, D + "ui_sell" + sx + ".png");
    g._selected = nullptr;
    g._sellArm = 0;
    g.handleInput(mouse(w, { 850, 980 }, false), w);
    g.selectTowerToBuild("CannonTower");
    step(g, .1f);
    frame(w, g, D + "play_thieu_vang" + sx + ".png");
    g._denyT = 0;
    fill(5, 6, 1800, 9);
    g._bannerT = 0;
    g.addEnemy(5, 1, 99999);
    g.addEnemy(1, 1, 99999);
    g.handleInput(mouse(w, { 900, 640 }, false), w);
    g.update(sf::seconds(.05f));
    g.update(sf::seconds(.05f));
    frame(w, g, D + "play_lot_cong" + sx + ".png");
    g.fx.calm = true;
    g.fx.clear();
    step(g, 1);
    g.addEnemy(5, 1, 99999);
    g.update(sf::seconds(.05f));
    g.update(sf::seconds(.05f));
    frame(w, g, D + "play_lot_cong_diu" + sx + ".png");

    // ---- Thu thach: huong dan, trong tran, the Cho Rong, tam dung, thang, thua
    g.fx.calm = false;
    shotMode = HARD;
    fill(2, 1, 260, 0);
    g._towers.clear();
    g._currentWave = 0;
    g._instructionsDismissed = false;
    g.handleInput(mouse(w, { 900, 640 }, false), w);
    frame(w, g, D + "hard_help" + sx + ".png");
    fill(2, 8, 2000, 12);
    g._bannerT = 0;
    g._lives = 4;
    frame(w, g, D + "hard_play" + sx + ".png");
    g._eventChoices = { cgame::EV_MARKET, cgame::EV_STORM };
    frame(w, g, D + "hard_event" + sx + ".png");
    g._eventChoices.clear();
    w.clear();
    g.render(w);
    lc = 0;
    scr::list(w, in, "Thử thách: tạm dừng", { "Chơi tiếp", "Chơi lại màn này", "Thoát ra menu" }, lc);
    grab(w, D + "hard_pause" + sx + ".png");
    g._levelWon = true;
    w.clear();
    g.render(w);
    scr::finish(w, in, g, 40, 3, lc);
    grab(w, D + "hard_win" + sx + ".png");
    g._levelWon = false;
    g._isGameOver = true;
    w.clear();
    g.render(w);
    scr::finish(w, in, g, 0, 3, lc);
    grab(w, D + "hard_lose" + sx + ".png");
}

// Giap truoc/lung, chuong, tung loai quai, gia tru.
void Harness::testCombat() {
    cgame g;
    g.loadMap("MAP_5", "data/map5.txt");
    g.ensurePendingWave();
    g._instructionsDismissed = true;
    g._currentWave = 1;
    g._waveInProgress = true;
    g._enemiesPerWave = g._enemiesSpawnedThisWave = 1;
    g.addEnemy(8, 1, 600);
    cenemy* e = &g._enemies[0];
    const V p = e->getPosition(), ahead = p + e->heading() * 90.f, behind = p - e->heading() * 90.f;
    check(e->zoneFrom(ahead) == cenemy::FRONT && e->zoneFrom(behind) == cenemy::BACK,
          "huong: tru o truoc = FRONT, o sau = BACK");
    float h = e->getHealth();
    g.damageEnemy(*e, 18, &ahead);
    check(std::lround(h - e->getHealth()) == 4, "Linh Khien: 18 vao mat truoc con 4");
    h = e->getHealth();
    g.damageEnemy(*e, 18, &behind);
    check(std::lround(h - e->getHealth()) == 18, "Linh Khien: 18 vao lung du 18");
    const float t0 = e->travelled();
    g._am = 100;
    g.castAt(cgame::BELL, p);
    check(e->isReversed() && g._am == 0, "chuong: quay dau, tru 100 Am");
    check(e->zoneFrom(ahead) == cenemy::BACK, "sau chuong: tru phia truoc thanh ban vao lung");
    step(g, 2.9f);
    check(e->travelled() < t0 - 80, "di lui that");
    const float t1 = e->travelled();
    step(g, 1);
    check(e->travelled() > t1, "het 3 giay lai di toi");
    g._am = 100;
    g.castAt(cgame::BELL, e->getPosition());
    check(!e->isReversed(), "mien chuong 8 giay");
    g._enemies.clear();
    g.addEnemy(8, 1, 40);
    step(g, .1f);
    g._am = 100;
    g.castAt(cgame::BELL, g._enemies[0].getPosition());
    step(g, 2.5f);
    check(g._enemies[0].travelled() >= 0 && !g._enemies.empty(), "khong lui qua cong vao");
    g._enemies.clear();
    g.addEnemy(12, 1, 600);
    g._am = 100;
    g.castAt(cgame::BELL, g._enemies[0].getPosition());
    check(!g._enemies[0].isReversed(), "Nam mien chuong");
    g._enemies.clear();
    g.addEnemy(10, 1, 600);
    auto lone = [&](const char* ty) {
        g._towers.clear();
        auto d = g._towerBlueprints[ty][0];
        const V q = g._enemies[0].getPosition() + V(0, -60);
        g._towers.push_back(makeTower(&g, ty, d, cpoint(q), 900));
        g._towers[0]->_currentState = cbasictower::IDLE;
        return g._towers[0]->findTarget(g._enemies);
    };
    check(lone("CannonTower") == -1 && lone("ArcherTower") != -1, "Phao khong nham quai bay, Cung thi co");
    g._towers.clear();
    g._enemies.clear();
    for (int i = 0; i < 3; ++i) {
        g.addEnemy(0, 1, 600 + i * 40.f);
    }
    g.zapChain(p, p, &g._enemies[0], 24, 4, 1);
    const float full = g._enemies[0].getMaxHealth();
    check(g._enemies[0].getHealth() < full && g._enemies[1].getHealth() < full && g._enemies[2].getHealth() < full &&
              g._enemies[2].getHealth() > g._enemies[0].getHealth(),
          "set nhay chuoi, giam dan");
    g._enemies.clear();
    g.addEnemy(4, 1, 600);
    g.damageEnemy(g._enemies[0], 9999, nullptr, true);
    g.cleanupInactiveObjects();
    int s = 0;
    for (auto& q : g._enemies) {
        s += q.getTypeIndex() == 3;
    }
    check(s == 2, "Nhot Chua tach doi");
    g._enemies.clear();
    g.addEnemy(0, 1, 700);
    g.addEnemy(11, 1, 690);
    g._enemies[0].setHealth(50);
    step(g, 1.7f);
    check(g._enemies[0].getHealth() > 50, "Thay Qua hoi mau");
    g._towers.clear();
    g._money = 9999;
    const int c0 = g.towerCost("ArcherTower");
    int built = 0;
    for (int r = 0; r < 18 && !built; ++r) {
        for (int c = 0; c < 32 && !built; ++c) {
            built = g.tryBuild("ArcherTower", { c, r });
        }
    }
    check(built && c0 == 60 && g.towerCost("ArcherTower") == 75, "gia +25% moi tru cung loai (60 -> 75)");
}

void Harness::testInput(sf::RenderWindow& w) {
    cgame q;
    q.loadMap("MAP_1", "data/map1.txt");
    q.update(sf::seconds(.016f));
    w.clear();
    q.render(w);
    q.handleInput(keyEv(sf::Keyboard::Space), w);
    check(q._speedStep == 1, "Space doi toc do");
    q.handleInput(keyEv(sf::Keyboard::N), w);
    check(q._waveInProgress && q._currentWave == 1, "N goi dot");
    q.handleInput(keyEv(sf::Keyboard::R), w);
    check(q._cast == cgame::FIRE, "R nham Mua Lua");
    check(q.cancelPendingAction() && q._cast == cgame::NONE, "Esc huy viec dang lam");
    check(!q.cancelPendingAction(), "Esc lan nua nhuong cho menu tam dung");
    q._waveInProgress = false;
    q._inIntermission = true;
    q._intermissionTimer = sf::seconds(10);
    const int mm = q._money;
    q.requestNextWave();
    check(q._money == mm + 40, "goi dot som +4 vang/giay");
    q._instructionsDismissed = true;
    w.clear();
    q.render(w);
    q._money = 500;
    q.handleInput(mouse(w, { 730, 990 }, true), w);
    w.clear();
    q.render(w);
    check(q._placing == "ArcherTower", "bam o tru tren HUD");
    sf::Vector2i cell;
    for (int r = 4; r < 14 && !cell.x; ++r) {
        for (int c = 4; c < 28; ++c) {
            if (q.canBuildAt({ c, r })) {
                cell = { c, r };
                break;
            }
        }
    }
    q.handleInput(mouse(w, { cell.x * 60 + 30.f, cell.y * 60 + 30.f }, true), w);
    check(q._towers.size() == 1, "bam o dat de xay");
}

void Harness::testSave(sf::RenderWindow& w) {
    cgame g;
    g.loadMap("MAP_5", "data/map5.txt");
    g._instructionsDismissed = true;
    g._currentWave = 1;
    g._waveInProgress = true;
    g._enemiesPerWave = g._enemiesSpawnedThisWave = 1;
    g._money = 9999;
    bool built = false;
    for (int r = 0; r < 18 && !built; ++r) {
        for (int c = 0; c < 32 && !built; ++c) {
            built = g.tryBuild("ArcherTower", { c, r });
        }
    }
    g._enemies.clear();
    g.addEnemy(9, 1, 1234);
    g._am = 37;
    g._towers[0]->aim = 2;
    g._event = cgame::EV_FOG;
    g._lives = 11;
    g.saveGame(SAVE);
    cgame k;
    k.loadMap("MAP_5", "data/map5.txt");
    check(k.loadGame(SAVE) && k._lives == 11 && k._towers.size() == 1 && k._towers[0]->aim == 2 &&
              k._enemies.size() == 1 && std::abs(k._enemies[0].travelled() - 1234) < 2 && k._am == 37 &&
              k._event == cgame::EV_FOG,
          "luu/tai: mang, tru, nham, quai dung vi tri, Am, su kien");
    {
        cgame o;
        o.loadMap("MAP_4", "data/map4.txt");
        check(o.loadGame("../tests/fixtures/savegame_cu.txt") && o._money == 1000 && o._lives == 1,
              "doc duoc tep luu ban cu");
    }
    // Giua luc chuong dang ngan.
    cgame a;
    a.loadMap("MAP_1", "data/map1.txt");
    a._currentWave = 1;
    a._waveInProgress = true;
    a.addEnemy(8, 1, 600);
    a.addEnemy(4, 1, 900);
    a._enemies[0].ring(3);
    a._enemies[1].slow(.4f, 2);
    step(a, 1);
    a.saveGame(SAVE);
    cgame c;
    c.loadMap("MAP_1", "data/map1.txt");
    c.loadGame(SAVE);
    check(c._enemies.size() == 2 && c._enemies[0].isReversed() && c._enemies[1].isSlowed() &&
              std::abs(c._enemies[0].travelled() - a._enemies[0].travelled()) < .5f,
          "luu/tai giua luc chuong dang ngan: van di lui, van cham");
}

// Sau loi cua game goc, moi loi mot khoi.
void Harness::testFixes(sf::RenderWindow& w) {
    // a. Tai lai o map hai nhanh thi quai doi nhanh.
    {
        bool all = true;
        for (int i = 0; i < 40; ++i) {
            cgame a;
            a.loadMap("MAP_4", "data/map4.txt");
            a.ensurePendingWave();
            a.requestNextWave();
            step(a, 3);
            const int b = a._map->branch;
            a.saveGame(SAVE);
            cgame c;
            c.loadMap("MAP_4", "data/map4.txt");
            all &= c.loadGame(SAVE) && c._map->branch == b && !c._enemies.empty() &&
                   std::abs(c._enemies[0].getPosition().y - a._enemies[0].getPosition().y) < 1;
            step(c, .2f);
            all &= c._map->branch == b;
        }
        check(all, "a1. Dinh Thu: luu giua dot, tai lai van dung nhanh (40/40)");
    }
    {
        bool all = true;
        for (int i = 0; i < 40; ++i) {
            cgame a;
            a.loadMap("MAP_4", "data/map4.txt");
            a._currentWave = 3;
            a._inIntermission = true;
            a._intermissionTimer = sf::seconds(9);
            a.ensurePendingWave();
            a._instructionsDismissed = true;
            a.saveGame(SAVE);
            cgame c;
            c.loadMap("MAP_4", "data/map4.txt");
            all &= c.loadGame(SAVE);
            step(c, .2f);
            all &= c._map->branch == a._map->branch && c._pendingWaveQueue == a._pendingWaveQueue;
        }
        check(all, "a2. Luu luc nghi: nhanh va doan quai da bao truoc khong doi (40/40)");
    }
    // b. Tru chon muc tieu theo thu tu mang thay vi theo quang duong.
    {
        cgame a;
        a.loadMap("MAP_1", "data/map1.txt");
        a._currentWave = 1;
        a._waveInProgress = true;
        a.addEnemy(0, 1, 1250);
        a.addEnemy(0, 1, 1330);
        const V q = (a._enemies[0].getPosition() + a._enemies[1].getPosition()) / 2.f + V(60, 0);
        a._towers.push_back(makeTower(&a, "ArcherTower", a._towerBlueprints["ArcherTower"][0], cpoint(q), 900));
        check(a._enemies[0].getPathIndex() == a._enemies[1].getPathIndex() &&
                  a._towers[0]->findTarget(a._enemies) == a._enemies[1].getId(),
              "b. cung doan duong: ngam con di truoc");
        std::swap(a._enemies[0], a._enemies[1]);
        check(a._towers[0]->findTarget(a._enemies) == a._enemies[0].getId(),
              "b. doi thu tu trong mang van ngam con di truoc");
    }
    // c. Luu duoc van da thua.
    {
        cgame a;
        a.loadMap("MAP_1", "data/map1.txt");
        a.requestNextWave();
        a.saveGame(SAVE);
        a._lives = 1;
        a._enemies.clear();
        a.addEnemy(0, 1, 99999);
        step(a, .1f);
        check(a.isGameOver() && !a.saveGame("data/_test_lost.txt") && !std::ifstream("data/_test_lost.txt"),
              "c. thua roi thi khong luu duoc");
        std::ifstream f(SAVE);
        std::stringstream s;
        s << f.rdbuf();
        std::string x = s.str();
        const auto at = x.find("\nlives 15");
        x.replace(at, 9, "\nlives 0");
        {
            std::ofstream o(SAVE);
            o << x;
        }
        cgame c;
        c.loadMap("MAP_1", "data/map1.txt");
        cgame::SaveInfo si;
        check(!cgame::peekSave(SAVE, si) && !c.loadGame(SAVE) && c._lives == 15 && c._currentWave == 0,
              "c. ban luu 0 mang bi tu choi, van moi nguyen ven");
    }
    // d. Tai lai thi Mua Lua hoi ngay.
    {
        cgame a;
        a.loadMap("MAP_1", "data/map1.txt");
        a.requestNextWave();
        step(a, 2);
        a.castAt(cgame::FIRE, { 400, 400 });
        step(a, 5);
        const float cd = a._fireCd;
        a.saveGame(SAVE);
        cgame c;
        c.loadMap("MAP_1", "data/map1.txt");
        c.loadGame(SAVE);
        check(cd > 15 && std::abs(c._fireCd - cd) < .1f && !c.castReady(cgame::FIRE),
              "d. tai lai giu nguyen thoi gian hoi Mua Lua");
    }
    // e. Hang doi quai hong trong tep luu lam van.
    {
        bool all = true;
        for (const char* broken :
             { "spawn_queue 5 -1 -1 0 99 -7", "spawn_queue 999999999999 0 1", "spawn_queue 2000000000 0 -1",
               "spawn_queue x y z", "spawn_queue -5", "spawn_queue 3 0 1" }) {
            cgame a;
            a.loadMap("MAP_1", "data/map1.txt");
            a.requestNextWave();
            a.saveGame(SAVE);
            std::ifstream f(SAVE);
            std::string out, l;
            while (std::getline(f, l)) {
                out += (l.compare(0, 11, "spawn_queue") ? l : std::string(broken)) + "\n";
            }
            f.close();
            {
                std::ofstream o(SAVE);
                o << out
                  << "tower ArcherTower 9 -5000 nan\ntower Bogus 1 0 0\nenemy -3 5 5 5 5\nenemy 0 50 100 540 "
                     "9999\nenemies_on_map_count 99999999999\nevent_choices 3 7 -1 2\n";
            }
            cgame c;
            c.loadMap("MAP_1", "data/map1.txt");
            c.loadGame(SAVE);
            for (int t : c._spawnQueue) {
                all &= t >= 0 && t < 14;
            }
            c._eventChoices.clear();
            w.clear();
            c.render(w);
            step(c, 30);
            w.clear();
            c.render(w);
            all &= c._towers.empty();
        }
        check(all, "e. spawn_queue hong (6 kieu) khong lam hong tran");
    }
    // f. Khung hinh dai lam quai nhay coc.
    {
        cgame a;
        a.loadMap("MAP_1", "data/map1.txt");
        a._currentWave = 5;
        a._waveInProgress = true;
        a._speedStep = 2;
        a.addEnemy(1, 1, 300);
        step(a, .1f);
        const float s0 = a._enemies[0].travelled();
        a.update(sf::seconds(3));
        const float jump = a._enemies[0].travelled() - s0;
        a._speedStep = 0;
        const float s1 = a._enemies[0].travelled();
        a.update(sf::seconds(3));
        const float j1 = a._enemies[0].travelled() - s1;
        printf("      khung 3 giay: Soi nhay %.1f px o x1, %.1f px o x3 (ban goc 120 px)\n", j1, jump);
        check(j1 < 12 && jump < 36, "f. khung ve bi khung 3 giay: quai khong nhay coc");
    }
    std::remove("data/_test_lost.txt");
}

// Hoa am, ban hai buoc, loi bao, goi y cuoi tran, chuot phai.
void Harness::testFeedback(sf::RenderWindow& w) {
    {
        cgame a;
        a.loadMap("MAP_1", "data/map1.txt");
        a._instructionsDismissed = true;
        a._money = 9999;
        std::vector<sf::Vector2i> cs;
        for (int r = 6; r < 12 && cs.size() < 3; ++r) {
            for (int c = 14; c < 18 && cs.size() < 3; ++c) {
                if (a.canBuildAt({ c, r })) {
                    cs.push_back({ c, r });
                }
            }
        }
        a.tryBuild("ArcherTower", cs[0]);
        a.tryBuild("ArcherTower", cs[1]);
        check(std::abs(a._towers[0]->harm - 1) < .01f, "Hoa am: hai tru cung loai khong cong");
        a.tryBuild("IceTower", cs[2]);
        check(std::abs(a._towers[0]->harm - 1 - cgame::HARM_K) < .01f && a._towers[0]->damage() == 18,
              "Hoa am: them loai khac thi cong sat thuong");
        a._towers[2]->_currentState = cbasictower::IDLE;
        a._selected = a._towers[2].get();
        const int m0 = a._money;
        a.handleInput(keyEv(sf::Keyboard::X), w);
        check(a._money == m0 && a._towers.size() == 3, "ban: bam lan dau chi hoi");
        a.handleInput(keyEv(sf::Keyboard::X), w);
        step(a, .4f);
        check(a._money > m0 && a._towers.size() == 2 && std::abs(a._towers[0]->harm - 1) < .01f,
              "ban: bam lan hai moi ban, Hoa am tinh lai");
        a._money = 10;
        a.selectTowerToBuild("CannonTower");
        check(a._deny == "Thiếu 100 vàng" && a._placing.empty(), "bao thieu bao nhieu vang");
        a._leaks[10] = 2;
        check(a.hint() == "2 Dơi Nến lọt cổng. Thử: Cung, Cột Băng, Cột Sét", "goi y cuoi tran theo con da lot");
        a._leaks.clear();
        a._isGameOver = true;
        const std::string lost = a.hint();
        a._isGameOver = false;
        a._levelWon = true;
        check(!lost.empty() && lost.find("Không con nào lọt") == std::string::npos &&
                  lost.find("Vô tận") == std::string::npos && a.hint().find("Không con nào lọt") == 0,
              "goi y khi thua ma khong co thong ke lot: khong lay cau cua nguoi thang");
    }
    // Mua Lua trung sau con mot luc: mot so sat thuong "×6", mot so vang cong don.
    {
        cgame a;
        a.loadMap("MAP_6", "data/map6.txt");
        a._waveInProgress = true;
        a._currentWave = 1;
        int gold = 0;
        for (int i = 0; i < 6; ++i) {
            a.addEnemy(1, 1, 900 + i * 12.f);
            gold += a._enemies.back().getMoneyValue();
        }
        a.applySplashDamage(a._enemies[3].getPosition(), 300, 9999, -1, true, true);
        std::string all;
        for (auto& f : a._floats) {
            all += "[" + f.s + "]";
        }
        check(a._floats.size() == 2 && all.find("9999 ×6]") != std::string::npos &&
                  all.find("[+" + std::to_string(gold) + "]") != std::string::npos,
              ("Mua Lua trung 6 con: gop so " + all).c_str());
    }
    // Dong xu dang bay ngang so vang: cac diem anh cua so vang khong doi.
    {
        cgame a;
        a.loadMap("MAP_1", "data/map1.txt");
        a._instructionsDismissed = true;
        auto purse = [&] {
            w.clear();
            a.render(w);
            sf::Texture t;
            t.create(w.getSize().x, w.getSize().y);
            t.update(w);
            const sf::Image im = t.copyToImage();
            std::vector<sf::Uint32> px;
            for (int y = 30; y < 82; ++y) {
                for (int x = 290; x < 400; ++x) {
                    px.push_back(im.getPixel(x, y).toInteger());
                }
            }
            return px;
        };
        const auto before = purse();
        a.fx.coin({ 320, 56 });
        check(purse() == before, "dong xu bay ve khong che so vang");
    }
    {
        cgame a;
        a.loadMap("MAP_1", "data/map1.txt");
        a._instructionsDismissed = true;
        a._money = 9999;
        a._placing = "ArcherTower";
        sf::Event e = mouse(w, { 700, 700 }, true);
        e.mouseButton.button = sf::Mouse::Right;
        a.handleInput(e, w);
        check(a._placing.empty() && std::abs(a._in.m.x - 700) < 2 && std::abs(a._in.m.y - 700) < 2,
              "chuot phai huy dat tru, lay toa do trong su kien");
    }
}

void Harness::testProgress() {
    const std::string file = "data/_test_progress.txt";
    Progress& pr = freshProgress(file);
    pr.shards = 100;
    pr.buy(UP_BACK);
    check(pr.up[UP_BACK] == 1 && pr.shards == 80, "mua nang cap");
    pr.refund();
    check(pr.shards == 100 && pr.up[UP_BACK] == 0, "hoan diem");
    check(pr.reward("MAP_1", 3) == 50 && pr.reward("MAP_1", 3) == 8, "thuong 50 lan dau 3 sao, 8 khi choi lai");
    pr.save();
    Progress z;
    z.file = file;
    z.load();
    check(z.shards == pr.shards && z.stars["MAP_1"] == 3, "luu tien trinh");
    std::remove(file.c_str());
}

// Thu thach: khoa theo sao, tran 5 mang, thuong, luu/tai, bang diem.
void Harness::testHard(sf::RenderWindow& w) {
    Progress& pr = freshProgress();
    cgame g;
    // --- khoa
    scr::MapSel s;
    ui::In in;
    auto screen = [&] {
        ui::audit = {};
        ui::audit.on = true;
        w.clear();
        ui::begin(w);
        const int r = scr::maps(w, in, MAPS, g, s);
        ui::audit.on = false;
        return r;
    };
    auto shows = [](const std::string& t) {
        return std::any_of(ui::audit.labs.begin(), ui::audit.labs.end(),
                           [&](const ui::Audit::Lab& l) { return l.s.find(t) == 0; });
    };
    pr.stars["MAP_1"] = 2;
    in.m = { 1634, 825 };
    screen();
    const bool why = shows("Cần 3 sao ở màn này");
    in.click = true;
    screen();
    check(why && shows("Cần 3 sao ở màn này") && s.mode == CAMPAIGN,
          "Thu thach khoa khi moi 2 sao: re, bam deu noi ro");
    pr.stars["MAP_1"] = 3;
    screen();
    in = {};
    screen();
    check(s.mode == HARD && !shows("Cần 3 sao"), "du 3 sao thi bam vao duoc");
    in.key = sf::Keyboard::Right;
    screen();
    check(s.cur == 1 && s.mode == CAMPAIGN, "dang chon Thu thach, phim mui ten sang map khoa: ve Chien dich");
    s.cur = 0;
    s.mode = HARD;
    in = {};
    in.m = { 336, 520 };
    in.click = true;
    screen();
    check(s.cur == 1 && s.mode == CAMPAIGN, "dang chon Thu thach, bam sang map khoa: ve Chien dich");
    s.mode = HARD;
    in = {};
    in.key = sf::Keyboard::Return;
    check(screen() == 1 && s.mode == CAMPAIGN, "Enter o map khoa: vao Chien dich");
    ui::audit = {};

    // --- luat
    pr.up[UP_LIVES] = 3;
    bool tough = true;
    for (auto& m : MAPS) {
        g.setMode(CAMPAIGN);
        g.loadMap(m.id, m.dataFile);
        const float hp = g.hpScale(g._totalWaves), hp1 = g.hpScale(1);
        const int waves = g._totalWaves;
        tough &= g._lives == 18;
        g.setMode(HARD);
        g.loadMap(m.id, m.dataFile);
        tough &= g.hpScale(waves) > hp * 1.04f && g.hpScale(1) > hp1 && g._totalWaves == waves && g._lives == 5 &&
                 g._maxLives == 5;
    }
    check(tough, "6 map: quai trau hon, cung so dot, 5 mang du Tuong Day bac 3");
    g._money = 1000;
    g._lives = 3;
    g._eventChoices = { cgame::EV_MARKET, cgame::EV_RED };
    g.chooseEvent(0);
    check(g._lives == 5 && g._maxLives == 5 && g._money == 850 && g._floats.back().s == "+2",
          "Cho Rong: 3 mang len 5, khong vuot tran");
    g._eventChoices = { cgame::EV_MARKET, cgame::EV_RED };
    g.chooseEvent(0);
    check(g._lives == 5 && g._money == 850 && g._eventChoices.size() == 2 && g._denyT > 0,
          "Cho Rong khi du 5 mang: bao ly do, khong lay vang");
    g._eventChoices.clear();
    g._inIntermission = true;
    g._intermissionTimer = sf::seconds(10);
    check(g.callBonus() == 80, "goi dot som: vang gap doi (80 thay vi 40)");

    // --- thuong
    auto finish = [&](bool won) {
        g.loadMap("MAP_1", "data/map1.txt");
        (won ? g._levelWon : g._isGameOver) = true;
        return g.settle();
    };
    pr.shards = 0;
    check(finish(false) == 0 && pr.shards == 0 && pr.crowns.empty(), "thua Thu thach: khong duoc gi");
    check(finish(true) == 40 && g.settle() == 0 && pr.crowns.count("MAP_1") && finish(true) == 12 && pr.shards == 52,
          "thang lan dau 40 manh va vuong mien, lan sau 12");
    pr.stars["MAP_1"] = 1;
    finish(true);
    check(pr.stars["MAP_1"] == 1 && pr.stars.size() == 1, "thang Thu thach khong doi sao Chien dich");

    // --- tep tien trinh
    const std::string file = "data/_test_progress.txt";
    pr.file = file;
    pr.save();
    Progress a;
    a.file = file;
    a.load();
    check(a.crowns == pr.crowns && a.stars == pr.stars && a.shards == pr.shards, "vuong mien luu vao tep tien trinh");
    std::ofstream(file) << "shards 9\nup 1 0 0 0 0 0 0 0\nstars MAP_2 3\nseen 1 2\nreducefx 1\n";
    Progress b;
    b.file = file;
    b.load();
    check(b.crowns.empty() && b.shards == 9 && b.hardOpen("MAP_2") && !b.hardOpen("MAP_1") && b.reduceFx,
          "tep tien trinh cu: doc duoc, chua co vuong mien");
    std::ofstream(file) << "crown\ncrown MAP_9\ncrown xyz\ncrown MAP_12\ncrown 1\ncrown MAP_4\nshards 5\n";
    Progress c;
    c.file = file;
    c.load();
    check(c.crowns == std::set<std::string>{ "MAP_4" } && c.shards == 5, "vuong mien la bi bo qua");
    std::remove(file.c_str());

    // --- luu/tai van. Tien trinh trang: map chua mo khoa van choi tiep duoc.
    freshProgress();
    g.loadMap("MAP_1", "data/map1.txt");
    g.requestNextWave();
    step(g, 2);
    g._lives = 4;
    g.saveGame(SAVE);
    std::ifstream f(SAVE);
    const std::string raw(std::istreambuf_iterator<char>(f), {});
    f.close();
    auto load = [&](const std::string& from, const std::string& to, cgame& k) {
        std::string x = raw;
        const auto at = x.find(from);
        x.replace(at, at == std::string::npos ? 0 : from.size(), to);
        std::ofstream(SAVE) << x;
        k.loadMap("MAP_1", "data/map1.txt");
        return k.loadGame(SAVE);
    };
    cgame::SaveInfo si;
    {
        cgame k;
        check(load("\nmode 2", "\nmode 2", k) && k.mode() == HARD && k._lives == 4 && k._maxLives == 5 &&
                  !k._enemies.empty() && k._enemies[0].getMaxHealth() == g._enemies[0].getMaxHealth() &&
                  cgame::peekSave(SAVE, si) && si.mode == HARD,
              "luu/tai giu Thu thach, ke ca khi map chua mo khoa");
        k.loadMap("MAP_1", "data/map1.txt");
        check(k.mode() == HARD && k._lives == 5, "choi lai van la Thu thach");
    }
    {
        cgame k;
        check(load("\nlives 4\nmax_lives 5", "\nlives 99\nmax_lives 99", k) && k._lives == 5 && k._maxLives == 5,
              "ban luu Thu thach sua 99 mang: cat con 5");
    }
    {
        cgame k0, k1, k2;
        check(load("\nmode 2", "\nendless 0", k0) && k0.mode() == CAMPAIGN && load("\nmode 2", "\nendless 1", k1) &&
                  k1.mode() == ENDLESS && load("\nmode 2", "", k2) && k2.mode() == CAMPAIGN,
              "ban luu cu: endless 0, endless 1, khong co khoa");
    }
    bool refused = true;
    for (const char* bad : { "\nmode 3", "\nmode -1", "\nmode x", "\nmode", "\nmode 2x", "\nmode 1 1", "\nendless 2",
                             "\nendless -1", "\nendless x", "\nmode 99999999999" }) {
        cgame k;
        refused &= !load("\nmode 2", bad, k) && !cgame::peekSave(SAVE, si) && k.mode() == CAMPAIGN && k._lives == 15 &&
                   k._currentWave == 0;
    }
    check(refused, "che do hong (10 kieu): tu choi tep, van moi nguyen ven");

    // --- bang diem
    const std::string scores = "data/_test_scores.txt";
    std::ofstream(scores) << "500 12 34.5 Hạnh An\n400 9 20 B\t9\n300 9 20 C\tx\n";
    {
        Leaderboard l(scores);
        l.addScore("Thử thách", 450, 1, 2, HARD);
        const Leaderboard z(scores);
        const auto& v = z.getScores();
        check(v.size() == 4 && v[0].playerName == "Hạnh An" && v[0].mode == CAMPAIGN && v[1].mode == HARD &&
                  v[1].playerName == "Thử thách" && v[2].mode == CAMPAIGN && v[2].playerName == "B" &&
                  v[3].mode == CAMPAIGN && v[3].playerName == "C",
              "bang diem: tep cu doc duoc, nhan che do luu va nap dung");
    }
    std::remove(scores.c_str());
}

// Nguoi choi moi: chua co ban luu, bang diem, tien trinh. Game phai chay va tu tao tep khi can.
void Harness::testMissingFiles(sf::RenderWindow& w) {
    const std::string scores = "data/_test_scores.txt", prog = "data/_test_progress.txt";
    for (const std::string& f : { std::string(SAVE), scores, prog }) {
        std::remove(f.c_str());
    }
    cgame::SaveInfo si;
    cgame g;
    g.loadMap("MAP_1", "data/map1.txt");
    check(!cgame::peekSave(SAVE, si) && !g.loadGame(SAVE) && g._lives == 15 && g._currentWave == 0,
          "chua co ban luu: nap tra ve false, van moi nguyen ven");
    // Bam giua nut thu hai cua menu.
    ui::In in;
    in.m = { 430, 432 };
    in.click = true;
    ui::begin(w);
    check(scr::menu(w, in, "") == 0 && scr::menu(w, in, "Ngoại Ô, đợt 1") == int(GameState::LoadingGame) + 1,
          "menu: chua co ban luu thi khong bam duoc 'Choi tiep'");
    {
        Leaderboard l(scores);
        const bool empty = l.getScores().empty();
        l.addScore("Hạnh An", 500, 12, 34.5f);
        const Leaderboard again(scores);
        check(empty && again.getScores().size() == 1 && again.getScores()[0].playerName == "Hạnh An" &&
                  again.getScores()[0].score == 500,
              "chua co bang diem: danh sach rong, ghi diem moi thi tu tao tep");
    }
    auto isDefault = [](const Progress& p) {
        return p.shards == 0 && p.spent() == 0 && p.stars.empty() && p.best.empty() && p.seen.empty() && !p.reduceFx;
    };
    Progress p;
    p.file = prog;
    p.load();
    const bool fresh = isDefault(p);
    p.shards = 7;
    p.save();
    Progress q;
    q.file = prog;
    q.load();
    check(fresh && q.shards == 7, "chua co tep tien trinh: ve mac dinh, luu thi tu tao tep");
    Progress none;
    none.file = "data/_test_khong_co/progress.txt";
    none.load();
    none.save();
    check(isDefault(none), "chua co thu muc tien trinh: ve mac dinh, luu khong lam hong game");
    std::remove(scores.c_str());
    std::remove(prog.c_str());
}

// Chop man va vien do: khong qua 3 lan sang len trong mot giay that, o moi toc do; che do diu thi lot cong khong chop.
void Harness::testFlash() {
    int worst = 0;
    float calmLeak = 0, calmStorm = 0;
    for (int calm = 0; calm < 2; ++calm) {
        for (int speed : { 0, 2 }) {
            for (int every : { 3, 6, 13, 19, 26, 40 }) { // so khung giua hai lan
                for (int storm = 0; storm < 2; ++storm) {
                    cgame g;
                    g.loadMap("MAP_1", "data/map1.txt");
                    g.fx.calm = calm;
                    g._speedStep = speed;
                    g._waveInProgress = true;
                    g._lives = g._maxLives = 9999;
                    std::vector<int> up[2]; // khung ma chop / vien sang len
                    float was[2] = {};
                    for (int f = 0; f < 240; ++f) {
                        if (f % every == 0) {
                            g.addEnemy(7, 1, storm ? 600.f : 99999.f);
                            if (storm) {
                                g.stormStrike();
                                g._enemies.clear();
                            }
                        }
                        g.update(sf::seconds(1 / 60.f));
                        const float now[] = { g.fx.flash * g.fx.flashColor.a / 255, std::min(1.f, g._leakT / .5f) };
                        for (int k = 0; k < 2; ++k) {
                            if (now[k] > was[k] + .02f) {
                                up[k].push_back(f);
                            }
                            was[k] = now[k];
                        }
                        if (calm) {
                            (storm ? calmStorm : calmLeak) = std::max(storm ? calmStorm : calmLeak, now[0]);
                        }
                    }
                    for (auto& u : up) {
                        for (size_t i = 0; i < u.size(); ++i) {
                            const int n = int(std::count_if(u.begin() + i, u.end(), [&](int f) { return f < u[i] + 60; }));
                            worst = std::max(worst, n);
                        }
                    }
                }
            }
        }
    }
    printf("      nhieu nhat %d lan sang len trong mot giay\n", worst);
    check(worst > 0 && worst <= 3, "lot cong va set lien tiep: khong nhay qua 3 lan moi giay");
    check(calmLeak == 0 && calmStorm > 0 && calmStorm < .1f, "che do diu: lot cong khong chop, set chi chop nhe");
}

// Cung mot tran o 60 va 144 khung moi giay: quai o cung cho, luong hat nhu nhau, vet no lien net.
void Harness::testFrameRate() {
    std::vector<float> at[2];
    float ps[2] = {}, beams[2] = {};
    bool joined = true;
    size_t links = 0;
    for (int k = 0; k < 2; ++k) {
        const int hz = k ? 144 : 60;
        cgame g;
        g._rng.seed(5);
        g.loadMap("MAP_1", "data/map1.txt");
        g._money = 6000;
        g.ensurePendingWave();
        bot(g, 5);
        g._waveInProgress = true;
        g._lives = g._maxLives = 9999;
        g._enemiesSpawnedThisWave = g._enemiesPerWave;
        for (int i = 0; i < 12; ++i) {
            g.addEnemy(0, 9999, 100 + i * 60.f); // khong chet, de so tung con
        }
        for (int f = 0; f < hz * 10; ++f) {
            g.update(sf::seconds(1.f / hz));
            ps[k] += g.fx._ps.size() / (hz * 10.f);
            beams[k] += g.fx._beams.size() / (hz * 10.f);
        }
        for (auto& e : g._enemies) {
            at[k].push_back(e.travelled());
        }
        // Mot mui no bay tren man trong.
        g._enemies.clear();
        g._towers.clear();
        g._bullets.clear();
        g.fx.clear();
        g._bullets.emplace_back("assets/new/shot_bolt.png", cpoint(300, 500), V(1, .3f), 1100.f, 1, -1, 0.f);
        g._bullets.back().kind = cbullet::BOLT;
        V end(300, 500);
        for (int f = 0; f < hz * 2 && !g._bullets.empty(); ++f) {
            const size_t had = g.fx._beams.size();
            g.fx.update(0);
            g.updateBullets(sf::seconds(1.f / hz));
            for (size_t i = had; i < g.fx._beams.size(); i += 2) {
                joined &= g.fx._beams[i].a == end;
                end = g.fx._beams[i].b;
                ++links;
            }
            joined &= g._bullets[0].isActive() || end == g._bullets[0].getPosition();
            g.cleanupInactiveObjects();
        }
    }
    float off = 0;
    for (size_t i = 0; i < std::min(at[0].size(), at[1].size()); ++i) {
        off = std::max(off, std::abs(at[0][i] - at[1][i]));
    }
    printf("      60/144 Hz: quai lech nhieu nhat %.1f px, hat TB %.0f/%.0f, vet TB %.1f/%.1f, %zu doan vet no\n", off,
           ps[0], ps[1], beams[0], beams[1], links);
    check(at[0].size() == 12 && at[1].size() == 12 && off < 15, "60 va 144 Hz: sau 10 giay quai o cung cho");
    check(ps[0] > 20 && ps[0] < 600 && std::abs(ps[1] / ps[0] - 1) < .2f && std::abs(beams[1] / beams[0] - 1) < .2f,
          "60 va 144 Hz: so hat va vet dan nhu nhau");
    check(links > 20 && joined, "vet no lien net o ca hai tan so");
}

// Mat het anh va am thanh (chi con phong chu va du lieu): game van chay, ve anh thay the, moi tep bao mot dong.
void Harness::testNoAssets(sf::RenderWindow& w) {
    namespace fs = std::filesystem;
    const fs::path home = fs::current_path(), root = home / "data/_test_root";
    fs::remove_all(root);
    fs::create_directories(root / "repo/build");
    fs::create_directories(root / "repo/Tower/assets");
    fs::create_directories(root / "repo/Tower/data");
    fs::create_directories(root / "xa");
    fs::copy_file("assets/VT323-Regular.ttf", root / "repo/Tower/assets/VT323-Regular.ttf");
    for (auto& m : MAPS) {
        fs::copy_file(m.dataFile, root / "repo/Tower" / m.dataFile);
    }
    auto same = [](const fs::path& a, const fs::path& b) { return !a.empty() && fs::equivalent(a, b); };
    const fs::path T = root / "repo/Tower", B = root / "repo/build";
    check(same(findRoot(T, root), T) && same(findRoot(root / "xa", T), T) && same(findRoot(root / "xa", B), T) &&
              same(findRoot(B, B), T) && findRoot(root / "xa", root / "xa").empty(),
          "tim assets: thu muc lam viec, canh exe, Tower cua repo; khong thay thi tra ve rong");

    TextureManager::s_Textures.clear();
    std::stringstream log;
    std::streambuf *cerr0 = std::cerr.rdbuf(log.rdbuf()), *sf0 = sf::err().rdbuf(nullptr);
    fs::current_path(T);
    SoundManager::isGlobalSoundEnabled = true;
    for (int i = 0; i < 2; ++i) {
        check(!SoundManager::loadSoundEffect("assets/menu_click.ogg", "assets/menu_click.ogg") &&
                  !SoundManager::playBackgroundMusic("assets/menu_music.ogg"),
              "thieu tep am thanh: bao that bai, khong hong game");
        SoundManager::playSoundEffect("assets/menu_click.ogg");
    }
    bool drawn = true;
    for (int m : { 0, 4, 5 }) {
        cgame g;
        g._rng.seed(3);
        g.loadMap(MAPS[m].id, MAPS[m].dataFile);
        g._money = 9000;
        g.ensurePendingWave();
        bot(g, 5);
        g._currentWave = 9;
        for (int i = 0; i < 14; ++i) {
            g.addEnemy(i, 1, 300 + i * 60.f);
        }
        g._waveInProgress = true;
        for (int i = 0; i < 6; ++i) {
            step(g, .5f);
            w.clear();
            g.render(w);
        }
        for (auto& e : g.enemyTypes()) {
            drawn &= g.getTexture(e.texturePaths.at(WALKING).at(SIDE)).getSize().x > 0;
        }
        ui::In in;
        scr::MapSel s;
        int cur = 0;
        scr::menu(w, in, "");
        scr::maps(w, in, MAPS, g, s);
        scr::shop(w, in);
        scr::book(w, in, g, cur);
    }
    drawn &= ui::tex("assets/new/icons.png").getSize().x > 0 && ui::tex("assets/new/bg_mist.png").getSize().x == 960;
    SoundManager::isGlobalSoundEnabled = false;
    fs::current_path(home);
    std::cerr.rdbuf(cerr0);
    sf::err().rdbuf(sf0);
    TextureManager::s_Textures.clear();
    fs::remove_all(root);
    std::map<std::string, int> said;
    for (std::string l; std::getline(log, l);) {
        ++said[l];
    }
    const std::string pre = "Thieu hoac hong tep: ";
    bool once = true;
    for (const char* p : { "assets/menu_click.ogg", "assets/menu_music.ogg", "assets/new/icons.png",
                           "assets/new/bg_mist.png", "assets/D_Walk.png", "assets/new/shot_arrow.png" }) {
        once &= said[pre + p] == 1;
    }
    check(drawn, "thieu anh: moi hinh co anh ca ro thay the");
    check(once, "thieu tep: moi tep bao dung mot dong ra stderr");
}

// Moi duong dan asset ma game dung phai co tren dia, dung ca hoa/thuong (Windows bo qua, Linux va git thi khong).
void Harness::testAssets() {
    namespace fs = std::filesystem;
    std::set<std::string> disk, used;
    for (auto& f : fs::recursive_directory_iterator("assets")) {
        disk.insert(f.path().generic_string());
    }
    // Duong dan viet thang trong ma nguon va trong tep ban do.
    const std::regex path("[\" ](assets/[\\w./-]+\\.(png|jpg|ogg|wav|ttf))");
    for (const char* dir : { ".", "data" }) {
        for (auto& f : fs::directory_iterator(dir)) {
            const std::string ext = f.path().extension().string();
            if (ext != ".cpp" && ext != ".h" && ext != ".txt") {
                continue;
            }
            std::ifstream in(f.path());
            const std::string raw(std::istreambuf_iterator<char>(in), {});
            const std::string text = std::regex_replace(raw, std::regex("//[^\n]*"), ""); // bo chu thich
            for (std::sregex_iterator m(text.begin(), text.end(), path), end; m != end; ++m) {
                used.insert((*m)[1]);
            }
        }
    }
    const size_t literal = used.size();
    // Duong dan ghep luc chay: lay tu chinh bang tru va bang quai.
    cgame g;
    for (auto& [id, levels] : g._towerBlueprints) {
        for (auto& d : levels) {
            used.insert({ d.build_texturePath, d.attack_texturePath, d.idle_texturePath, d.bulletTexturePath });
        }
    }
    for (auto& e : g.enemyTypes()) {
        for (auto& [state, dirs] : e.texturePaths) {
            for (auto& [dir, p] : dirs) {
                used.insert(p);
            }
        }
    }
    for (int lv = 1; lv <= 3; ++lv) {
        used.insert("assets/new/bow" + std::to_string(lv) + ".png");
    }
    used.erase(""); // Cot Set khong co anh dan
    int missing = 0;
    for (auto& p : used) {
        if (!disk.count(p)) {
            printf("      khong co tren dia (hoac sai hoa/thuong): %s\n", p.c_str());
            ++missing;
        }
    }
    printf("      %zu duong dan, %zu viet thang trong ma\n", used.size(), literal);
    check(literal > 100 && used.size() > literal && !missing, "moi asset co that, dung hoa/thuong");
    const std::vector<MapInfo> maps = loadMapInfos("data/maps_index.txt");
    const bool all = std::all_of(maps.begin(), maps.end(), [](const MapInfo& m) { return fs::exists(m.dataFile); });
    check(maps.size() == 6 && all, "maps_index.txt: moi tep ban do co that");
}

// ============================================== boi canh rieng cho map cu: chi doi hinh, khong doi luat
// Luoi 18x32 ('#' duong, 'x' bi chan, '.' xay duoc) va diem re, dung khuon cua tests/fixtures/luoi_map_cu.txt.
// tools/make_maps.py cung doc tep do de ve vat trang tri dung o bi chan.
static std::string gridText(const std::string& id, const cmap& m) {
    std::ostringstream o;
    o << id << "/" << m.branch << "\n";
    for (int r = 0; r < m.getMapHeightTiles(); ++r) {
        for (int c = 0; c < m.getMapWidthTiles(); ++c) {
            const TileType t = m.getTileType(r, c);
            o << (m.isBuildable(r, c) ? '.' : t == TileType::GRASS || t == TileType::EMPTY ? 'x' : '#');
        }
        o << "\n";
    }
    for (auto& p : m.getEnemyPath()) {
        o << p.x << "," << p.y << " ";
    }
    o << "\n";
    return o.str();
}

void Harness::testScenery() {
    std::string now;
    for (int i = 0; i < 4; ++i) {
        cmap m(MAPS[i].dataFile, MAPS[i].id);
        now += gridText(MAPS[i].id, m);
        if (i == 3) {
            m.forceBranch = 1;
            m.calculateEnemyPath(MAPS[i].id);
            now += gridText(MAPS[i].id, m);
        }
    }
    std::ifstream f("../tests/fixtures/luoi_map_cu.txt");
    std::string want, l;
    while (std::getline(f, l)) {
        want += l.substr(0, l.find('\r')) + "\n";
    }
    check(now == want, "MAP_1..4: o xay duoc, o chan, duong di (ca hai nhanh MAP_4) y het truoc khi doi boi canh");

    cgame g;
    bool all = true;
    const int sky[] = { Fx::CLEAR, Fx::CLEAR, Fx::RAIN, Fx::CLEAR, Fx::LEAVES, Fx::SNOW };
    for (int i = 0; i < 6; ++i) {
        g.loadMap(MAPS[i].id, MAPS[i].dataFile);
        all &= g.fx.weather == sky[i] && g._map->night == (i > 0);
    }
    check(all, "thoi tiet va anh sang cua sau map lay tu tep du lieu");

    const std::string tmp = "data/_test_map.txt";
    auto load = [&](const std::string& extra) {
        std::ofstream(tmp) << "[MAP_1]\nlayout\n1 1\n0 0\nendlayout\n" << extra << "[/MAP_1]\n";
        g.loadMap("MAP_1", tmp);
        return g.fx.weather;
    };
    check(load("weather rain\n") == Fx::RAIN && load("") == Fx::CLEAR && load("weather bao cat\n") == Fx::CLEAR &&
              load("weather\n") == Fx::CLEAR,
          "khoa weather thieu, la hoac de trong: troi quang");
    std::ostringstream err;
    auto* old = std::cerr.rdbuf(err.rdbuf());
    load("background assets/new/khong_co.png\nambient 101010\nfog ffffff 99\nsoil ff0000\nlight 1 1 9 ffffff\n");
    g.renderWorld();
    std::cerr.rdbuf(old);
    const sf::Color px = g._ground.getTexture().copyToImage().getPixel(30, 90);
    check(px.g > px.b + 60 && !g._map->night && !g._map->fog.a && !g._map->soil.a && g._map->lights.empty() &&
              err.str().find("khong_co.png") != std::string::npos,
          "thieu anh nen: ve co o vuong nhu cu, ghi loi ra stderr");
    std::remove(tmp.c_str());
}

void Harness::test() {
    freshProgress("data/_test_progress.txt");
    sf::RenderWindow w(sf::VideoMode(1920, 1080), "t", sf::Style::None);
    w.setVisible(false);
    applyLetterboxView(w);
    testCombat();
    testInput(w);
    testSave(w);
    testFixes(w);
    testFeedback(w);
    testFlash();
    testFrameRate();
    testNoAssets(w);
    testProgress();
    testHard(w);
    testMissingFiles(w);
    testAssets();
    testScenery();
    std::remove(SAVE);
    printf("%d loi\n", failed);
}

// ===================================================================== kiem giao dien
// Dam 24 quai quanh diem 'at' cua duong: go chuong, goi lua, ban truoc va sau lung cung mot luc.
void Harness::crowd(cgame& g, float at) {
    g._floats.clear();
    g._enemies.clear();
    for (int i = 0; i < 24; ++i) {
        static const int T[] = { 12, 8, 3, 12, 0, 9, 4, 5 };
        g.addEnemy(T[i % 8], 1, at + i * 14.f);
        if (i % 3 == 0) {
            g._enemies.back().setHealth(20);
        }
    }
    g._am = 100;
    g._fireCd = 0;
    const V p = g._enemies[12].getPosition();
    g.castAt(cgame::BELL, p);
    for (size_t i = 0; i < g._enemies.size(); ++i) {
        const V h = g._enemies[i].heading() * (i % 2 ? 90.f : -90.f), from = g._enemies[i].getPosition() + h;
        g.damageEnemy(g._enemies[i], 30 + int(i) * 7, &from);
    }
    g.castAt(cgame::FIRE, p);
}

// Chu bay dang ve: hai chu de nhau, hoac chu bi HUD che. Rong = dat. Goi ngay sau g.render() voi audit dang bat.
std::string Harness::floatsBad(cgame& g) {
    std::vector<ui::Audit::Lab> L;
    size_t at = 0;
    for (auto& f : g._floats) { // chu bay ve lien mach, dung thu tu _floats, truoc HUD
        for (size_t i = at; i < ui::audit.labs.size(); ++i) {
            if (ui::audit.labs[i].s == f.s) {
                L.push_back(ui::audit.labs[i]);
                at = i + 1;
                break;
            }
        }
    }
    for (size_t i = 0; i < L.size(); ++i) {
        for (size_t j = i + 1; j < L.size(); ++j) {
            if (L[i].r.intersects(L[j].r)) {
                return "hai chu bay de nhau: '" + L[i].s + "' va '" + L[j].s + "'";
            }
        }
        for (auto& h : g._hud) {
            if (L[i].r.intersects(h)) {
                return "chu bay bi HUD che: '" + L[i].s + "'";
            }
        }
    }
    return "";
}

void Harness::audit() {
    sf::RenderWindow w(sf::VideoMode(1920, 1080), "a", sf::Style::None);
    w.setVisible(false);
    applyLetterboxView(w);
    Progress& pr = freshProgress();
    for (int i = 0; i < 14; ++i) {
        pr.seen.insert(i);
    }
    pr.shards = 1234;
    pr.stars = { { "MAP_1", 3 }, { "MAP_2", 2 } };
    pr.best["MAP_5"] = 114;
    pr.crowns = { "MAP_1", "MAP_6" };
    int states = 0, hots = 0, labs = 0;
    std::set<std::string> said;
    // Ve mot khung voi bo ghi bat, roi soi: moi loi in mot lan.
    auto chk = [&](const std::string& n, auto fn) {
        ui::audit = {};
        ui::audit.on = true;
        w.clear();
        ui::begin(w);
        fn();
        ++states;
        hots += ui::audit.hots.size();
        labs += ui::audit.labs.size();
        for (auto& s : ui::auditReport()) {
            ++failed;
            if (said.insert(s).second) {
                printf("FAIL %-26s %s\n", n.c_str(), s.c_str());
            }
        }
        ui::audit.on = false;
    };

    // ---- man ngoai tran
    ui::In in;
    cgame g;
    g.loadMap("MAP_1", "data/map1.txt");
    int c = 0;
    chk("menu", [&] { scr::menu(w, in, "Rừng Sương, đợt 10"); });
    chk("menu khong ban luu", [&] { scr::menu(w, in, ""); });
    for (int m = 0; m < 6; ++m) {
        for (int st : { 0, 2, 3 }) {
            pr.stars[MAPS[m].id] = st;
            for (int e = 0; e < MODE_COUNT; ++e) {
                for (V at : { V(-1, -1), V(1634, 825) }) { // o ngoai, tren nut Thu thach
                    scr::MapSel s;
                    s.cur = m;
                    s.mode = e;
                    in.m = at;
                    chk("ban do " + std::to_string(m + 1) + (st < 3 ? " khoa " : " mo ") + MODE_NAME[e],
                        [&] { scr::maps(w, in, MAPS, g, s); });
                }
            }
        }
        in = {};
    }
    for (int l = 0; l < 4; ++l) {
        for (int& u : pr.up) {
            u = l;
        }
        chk("lo duc bac " + std::to_string(l), [&] { scr::shop(w, in); });
    }
    for (int& u : pr.up) {
        u = 0;
    }
    for (int i = 0; i < 14; ++i) {
        c = i;
        chk("so quai " + std::to_string(i), [&] { scr::book(w, in, g, c); });
    }
    pr.seen.clear();
    c = 3;
    chk("so quai chua gap", [&] { scr::book(w, in, g, c); });
    for (int i = 0; i < 14; ++i) {
        pr.seen.insert(i);
    }
    chk("cai dat", [&] { scr::settings(w, in); });
    std::vector<ScoreEntry> sc;
    chk("bang xep hang trong", [&] { scr::scores(w, in, sc); });
    for (int i = 0; i < 10; ++i) {
        sc.push_back({ "WWWWWWWWWWWW", 9999999, 9999, 35999, i % MODE_COUNT });
    }
    chk("bang xep hang day", [&] { scr::scores(w, in, sc); });
    chk("gioi thieu", [&] { scr::about(w, in); });
    sf::String nm;
    chk("nhap ten trong", [&] { scr::askName(w, in, nm, 999999); });
    nm = "WWWWWWWWWWWW";
    chk("nhap ten dai", [&] { scr::askName(w, in, nm, 999999); });
    c = 0;
    chk("tam dung", [&] { scr::list(w, in, "Tạm dừng", { "Chơi tiếp", "Chơi lại màn này", "Thoát ra menu" }, c); });
    for (int e : { ENDLESS, HARD }) {
        chk("tam dung che do khac", [&] {
            scr::list(w, in, MODE_NAME[e] + std::string(": tạm dừng"),
                      { "Chơi tiếp", "Chơi lại màn này", "Thoát ra menu" }, c);
        });
    }
    chk("menu ban luu Thu thach", [&] { scr::menu(w, in, "Rừng Sương, Thử thách, đợt 10"); });
    chk("roi tran", [&] { scr::list(w, in, "Rời trận?", { "Lưu rồi thoát", "Thoát, không lưu", "Ở lại" }, c); });

    // ---- man ket thuc voi moi cau goi y
    for (int t = -1; t < 14; ++t) {
        g._leaks.clear();
        if (t >= 0) {
            g._leaks[t] = 12;
        }
        g._enemiesDefeated = 1234;
        g._levelTime = sf::seconds(3599);
        for (int e : { HARD, CAMPAIGN }) {
            g._mode = e;
            g._isGameOver = false;
            g._levelWon = true;
            c = 0;
            chk("thang, goi y " + std::to_string(t), [&] { scr::finish(w, in, g, 50, 3, c); });
            g._levelWon = false;
            g._isGameOver = true;
            chk("thua, goi y " + std::to_string(t), [&] { scr::finish(w, in, g, 0, 3, c); });
        }
        g._mode = ENDLESS;
        g._currentWave = 114;
        chk("vo tan " + std::to_string(t), [&] { scr::finish(w, in, g, 228, 3, c); });
        g._mode = CAMPAIGN;
    }

    // ---- trong tran: con tro dat o 'at'
    auto play = [&](const std::string& n, V at) {
        g._in.m = at;
        g._floats.clear();
        chk(n, [&] { g.render(w); });
    };
    g.loadMap("MAP_1", "data/map1.txt");
    g.ensurePendingWave();
    play("huong dan", {});
    g._instructionsDismissed = true;
    for (int e = 0; e < cgame::EV_COUNT; ++e) {
        g._eventChoices = { e, (e + 1) % cgame::EV_COUNT };
        g._currentWave = 11;
        play("su kien", { 700, 500 });
    }
    g._eventChoices.clear();
    // Thu thach: huong dan co luat rieng, the Cho Rong ghi tran mang, HUD moi dot luc nghi va luc danh.
    g.setMode(HARD);
    g.loadMap("MAP_1", "data/map1.txt");
    g.ensurePendingWave();
    play("Thu thach: huong dan", {});
    g._instructionsDismissed = true;
    g._eventChoices = { cgame::EV_MARKET, cgame::EV_FOG };
    play("Thu thach: Cho Rong", { 700, 700 });
    g._money = 9999;
    g.chooseEvent(0);
    play("Thu thach: da du mang", { 700, 700 });
    g._denyT = 0;
    g._eventChoices.clear();
    for (int m = 0; m < 6; ++m) {
        g.loadMap(MAPS[m].id, MAPS[m].dataFile);
        for (int wv = 0; wv < g._totalWaves; ++wv) {
            for (int run = 0; run < 2; ++run) {
                g._enemies.clear();
                g._waveInProgress = false;
                g._currentWave = wv;
                g._instructionsDismissed = true;
                g._money = 99999;
                g._lives = 5;
                g._inIntermission = wv > 0;
                g._intermissionTimer = sf::seconds(11);
                g.ensurePendingWave();
                if (run) {
                    g.requestNextWave();
                    step(g, 3);
                    g._bannerT = g._toastT = 0;
                }
                play("Thu thach " + MAPS[m].id + " dot " + std::to_string(wv + 1), { 700, 70 });
            }
        }
    }
    g.setMode(CAMPAIGN);
    // Moi dot cua moi map, luc nghi va luc danh, re chuot doc bang dot.
    for (int m = 0; m < 6; ++m) {
        for (int wv = 0; wv < 10; ++wv) {
            for (int run = 0; run < 2; ++run) {
                g.loadMap(MAPS[m].id, MAPS[m].dataFile);
                if (wv >= g._totalWaves) {
                    continue;
                }
                g._currentWave = wv;
                g._instructionsDismissed = true;
                g._money = 99999;
                g._lives = 15;
                g.ensurePendingWave();
                g._inIntermission = wv > 0;
                g._intermissionTimer = sf::seconds(11);
                if (run) {
                    g._event = wv % 2 ? wv / 2 : -1;
                    if (g._event == cgame::EV_MARKET) {
                        g._event = 0;
                    }
                    g.requestNextWave();
                    step(g, 4);
                    g._bannerT = 0;
                    g._toastT = 0;
                }
                const std::string nme = MAPS[m].id + " dot " + std::to_string(wv + 1) + (run ? " dang danh" : " nghi");
                play(nme, { 900, 600 });
                for (float x = 700; x < 1720; x += 66) {
                    play(nme + " re bang dot", { x, 70 });
                }
            }
        }
    }
    // Chu thich ky nang, chu thich tru, the quai moi.
    for (int s = 0; s < 3; ++s) {
        play("chu thich ky nang", { 84 + s * 110.f, 996 });
    }
    for (int i = 0; i < 5; ++i) {
        play("chu thich tru", { 730 + i * 116.f, 990 });
    }
    for (int i = 0; i < 14; ++i) {
        g._toast = i;
        g._toastT = 4;
        play("the quai moi", { 900, 600 });
    }
    g._toastT = 0;
    g.loadMap("MAP_1", "data/map1.txt");
    g._instructionsDismissed = true;
    g.ensurePendingWave();
    g._money = 999999;
    // Dat tru va bang tru o cac o dau, giua, cuoi ban do.
    std::vector<sf::Vector2i> all;
    for (int r = 0; r < 18; ++r) {
        for (int q = 0; q < 32; ++q) {
            if (g.canBuildAt({ q, r })) {
                all.push_back({ q, r });
            }
        }
    }
    for (int i = 0; i < 5; ++i) {
        for (size_t k : { size_t(0), all.size() / 3, all.size() / 2, all.size() - 1 }) {
            g._placing = cgame::towerOrder()[i];
            play("dang dat tru", V(all[k].x * 60 + 30.f, all[k].y * 60 + 30.f));
            g._placing.clear();
        }
    }
    for (int i = 0; i < 5; ++i) {
        for (int lv = 0; lv < 3; ++lv) {
            for (size_t k : { size_t(0), all.size() / 3, all.size() / 2, all.size() - 1 }) {
                for (int st = 0; st < 3; ++st) {
                    g._towers.clear();
                    const auto& ty = cgame::towerOrder()[i];
                    g._towers.push_back(makeTower(
                        &g, ty, g._towerBlueprints[ty][lv],
                        g._map->getPixelPosition((float)all[k].y, (float)all[k].x, PositionContext::TowerPlacement),
                        900));
                    if (st != 2) {
                        g._towers[0]->_currentState = cbasictower::IDLE;
                    }
                    g._towers[0]->harm = st ? 1.48f : 1;
                    g._towers[0]->restoreInvestment(st ? 999 : 60);
                    g._selected = g._towers[0].get();
                    g._money = st ? 999999 : 0;
                    g._sellArm = st == 1 ? 2.f : 0;
                    play("bang tru " + ty + " cap " + std::to_string(lv + 1), {});
                }
            }
        }
    }
    g._selected = nullptr;
    g._sellArm = 0;
    // Loi bao, vong nham ky nang, thanh mau trum.
    for (const char* s : { "Thiếu 100000 vàng", "Không xây được ở đây", "Đêm Lặng: không gõ được chuông" }) {
        for (float x : { 10.f, 900.f, 1910.f }) {
            g.deny(s, { x, 800 });
            play("bao loi", {});
        }
    }
    g._denyT = 0;
    for (auto cs : { cgame::BELL, cgame::HUM, cgame::FIRE }) {
        for (V p : { V(300, 300), V(900, 850), V(1800, 500) }) {
            g._cast = cs;
            play("nham ky nang", p);
        }
    }
    g._cast = cgame::NONE;
    g._currentWave = 10;
    g._waveInProgress = true;
    for (int b : { 7, 13 }) {
        g._enemies.clear();
        g.addEnemy(b, 1, 800);
        g._toastT = 0;
        play("thanh mau trum", { 900, 600 });
    }
    g._waveInProgress = false;

    auto bad = [&](const std::string& s) {
        ++failed;
        if (said.insert(s).second) {
            printf("FAIL %s\n", s.c_str());
        }
    };
    // Khung cua bang chua dong chu bat dau bang 's'.
    auto panelOf = [&](const std::string& s) {
        for (auto& l : ui::audit.labs) {
            if (!l.s.compare(0, s.size(), s)) {
                return l.box;
            }
        }
        return sf::FloatRect();
    };
    auto fresh = [&] {
        ui::audit = {};
        ui::audit.on = true;
        ++states;
    };
    // The xem truoc dot va bang tru: moi vi tri tru x moi o quai, bang dot 1 den 9 loai.
    g.loadMap("MAP_5", "data/map5.txt");
    g._instructionsDismissed = true;
    int pairs = 0;
    for (int n : { 1, 3, 6, 9 }) {
        g._selected = nullptr;
        g._towers.clear();
        g._in.m = {};
        g._pendingWaveNumber = 1;
        g._pendingWaveQueue.clear();
        for (int i = 0; i < n; ++i) {
            g._pendingWaveQueue.push_back((8 + i) % 14); // Linh Khien co chu thich dai nhat
        }
        fresh();
        g.hudWave(w);
        std::vector<V> cells;
        for (auto& b : ui::audit.boxes) {
            if (b.height == 98) {
                cells.push_back({ b.left + b.width / 2, b.top + b.height / 2 });
            }
        }
        if ((int)cells.size() != n) {
            bad("bang dot: khong thay du o quai");
        }
        for (int k = 0; k < 18 * 32; ++k) {
            g._towers.clear();
            g._towers.push_back(
                makeTower(&g, "ArcherTower", g._towerBlueprints["ArcherTower"][0],
                          g._map->getPixelPosition(float(k / 32), float(k % 32), PositionContext::TowerPlacement), 900));
            g._selected = g._towers[0].get();
            fresh();
            g.hudTower(w);
            const sf::FloatRect tower = panelOf("Nhắm con nào");
            for (V m : cells) {
                g._in.m = m;
                fresh();
                g.hudWave(w);
                const sf::FloatRect tip = panelOf("Thử:");
                ++pairs;
                if (!tower.width || !tip.width || tower.intersects(tip)) {
                    bad("the xem truoc dot de len bang tru");
                }
            }
        }
    }
    g._selected = nullptr;
    g._towers.clear();
    // Thanh mau trum khong che o xay duoc nao.
    for (auto& m : MAPS) {
        for (int b : { 7, 13 }) {
            g.loadMap(m.id, m.dataFile);
            g._instructionsDismissed = true;
            g._currentWave = 10;
            g._waveInProgress = true;
            g.addEnemy(b, 1, 800);
            g._toastT = 0;
            fresh();
            g.render(w);
            const sf::FloatRect bar = panelOf(g.enemyTypes()[b].name);
            for (int k = 0; k < 18 * 32; ++k) {
                if (g.canBuildAt({ k % 32, k / 32 }) &&
                    (!bar.width || bar.intersects({ k % 32 * 60.f, k / 32 * 60.f, 60, 60 }))) {
                    bad("thanh mau trum che o xay duoc o " + m.id);
                }
            }
        }
    }
    // Quai don cuc doc moi con duong: chu bay khong de nhau, khong bi HUD che.
    int crowds = 0, words = 0;
    for (auto& m : MAPS) {
        g.loadMap(m.id, m.dataFile);
        g._instructionsDismissed = true;
        g._currentWave = 8;
        g._waveInProgress = true;
        g._lives = g._maxLives = 9999;
        for (float at = 60; at < 3600; at += 220) {
            crowd(g, at);
            g.render(w); // co HUD roi moi goi lai, nhu trong tran that
            crowd(g, at);
            g._toastT = 0;
            for (int f = 0; f < 50; ++f) {
                if (f % 5 == 0) {
                    fresh();
                    g.render(w);
                    words += int(g._floats.size());
                    const std::string s = floatsBad(g);
                    if (!s.empty()) {
                        bad(s);
                    }
                }
                g.update(sf::seconds(1 / 60.f));
            }
            ++crowds;
        }
    }
    ui::audit = {};
    if (words < crowds * 20) {
        bad("dam dong ma gan nhu khong co chu bay nao");
    }
    printf("%d cap bang tru x o quai, %d dam dong, %d chu bay\n", pairs, crowds, words);
    printf("Kiem %d trang thai, %d nut, %d nhan: %d FAIL\n", states, hots, labs, failed);
}

// ============================================== chay ca vong game qua hang doi su kien cua cua so an
void Harness::app() {
    const std::string save = "data/_app_save.txt", scores = "data/_app_scores.txt";
    std::remove(save.c_str());
    std::remove(scores.c_str());
    Progress& pr = freshProgress();
    for (int i = 0; i < 14; ++i) {
        pr.seen.insert(i);
    }
    sf::RenderWindow w(sf::VideoMode(1366, 768), "app", sf::Style::None);
    w.setVisible(false);
    w.setFramerateLimit(120);
    applyLetterboxView(w);
    const HWND h = w.getSystemHandle();
    cgame g;
    auto px = [&](V p) {
        const sf::Vector2i q = w.mapCoordsToPixel(p);
        return MAKELPARAM(q.x, q.y);
    };
    auto click = [&](V p) {
        PostMessageW(h, WM_MOUSEMOVE, 0, px(p));
        PostMessageW(h, WM_LBUTTONDOWN, MK_LBUTTON, px(p));
        PostMessageW(h, WM_LBUTTONUP, 0, px(p));
    };
    auto rclick = [&](V p) {
        PostMessageW(h, WM_RBUTTONDOWN, MK_RBUTTON, px(p));
        PostMessageW(h, WM_RBUTTONUP, 0, px(p));
    };
    auto key = [&](int vk) {
        const LPARAM l = 1 | LPARAM(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC)) << 16;
        PostMessageW(h, WM_KEYDOWN, vk, l);
        PostMessageW(h, WM_KEYUP, vk, l | 0xC0000000);
    };
    // Bam nut bang chu dang hien tren man.
    auto label = [&](const std::string& s) {
        for (auto& l : ui::audit.labs) {
            if (l.s == s) {
                click({ l.r.left + l.r.width / 2, l.r.top + l.r.height / 2 });
                return true;
            }
        }
        return false;
    };
    sf::Vector2i cell;
    auto findCell = [&] {
        for (int r = 5; r < 14; ++r) {
            for (int c = 13; c < 18; ++c) {
                if (g.canBuildAt({ c, r })) {
                    return sf::Vector2i(c, r);
                }
            }
        }
        return sf::Vector2i();
    };
    auto mid = [&](sf::Vector2i c) { return V(c.x * 60 + 30.f, c.y * 60 + 30.f); };
    auto win = [&] {
        g._currentWave = g._totalWaves;
        g._waveInProgress = true;
        g._enemiesSpawnedThisWave = g._enemiesPerWave;
        g._enemies.clear();
        g._pendingSpawns.clear();
        return true;
    };

    // Moi buoc: man phai dang chay, ten, viec lam (tra ve false = chua san sang, thu lai khung sau).
    struct Step {
        const char* on;
        const char* what;
        std::function<bool()> go;
    };

    const std::vector<Step> S = {
        { "menu", "bam 'Chien dich'", [&] { return label("Chiến dịch"); } },
        { "maps", "bam nut vung 2", [&] { return label("2"); } },
        { "maps", "bam nut vung 1", [&] { return label("1"); } },
        { "maps", "Thu thach con khoa, bam vao", [&] { return label("Thử thách"); } },
        { "maps", "hien 'Can 3 sao'; bam 'Vao tran'",
          [&] {
              return std::any_of(ui::audit.labs.begin(), ui::audit.labs.end(),
                                 [](const ui::Audit::Lab& l) { return !l.s.find("Cần 3 sao ở màn này"); }) &&
                     label("Vào trận (Enter)");
          } },
        { "play", "bam chuot dong huong dan",
          [&] {
              if (g._instructionsDismissed || g.mode() != CAMPAIGN) {
                  return false;
              }
              click({ 960, 540 });
              return true;
          } },
        { "play", "phim 1 chon Cung",
          [&] {
              if (!g._instructionsDismissed) {
                  return false;
              }
              key('1');
              return true;
          } },
        { "play", "bam o dat",
          [&] {
              if (g._placing != "ArcherTower") {
                  return false;
              }
              cell = findCell();
              click(mid(cell));
              return true;
          } },
        { "play", "da co 1 tru; phim 1 lan nua",
          [&] {
              if (g._towers.size() != 1 || !g._placing.empty()) {
                  return false;
              }
              key('1');
              return true;
          } },
        { "play", "chuot phai huy dat tru",
          [&] {
              if (g._placing.empty()) {
                  return false;
              }
              rclick({ 1000, 600 });
              return true;
          } },
        { "play", "da huy; phim N goi dot",
          [&] {
              if (!g._placing.empty()) {
                  return false;
              }
              key('N');
              return true;
          } },
        { "play", "dot 1 dang chay; phim Esc",
          [&] {
              if (!g._waveInProgress || g._enemies.empty()) {
                  return false;
              }
              key(VK_ESCAPE);
              return true;
          } },
        { "pause", "bam 'Choi tiep'", [&] { return label("Chơi tiếp"); } },
        { "play", "tran chay lai; phim Space",
          [&] {
              if (g.isPaused()) {
                  return false;
              }
              key(VK_SPACE);
              return true;
          } },
        { "play", "toc do x2; Esc",
          [&] {
              if (g._speedStep != 1) {
                  return false;
              }
              key(VK_ESCAPE);
              return true;
          } },
        { "pause", "bam 'Thoat ra menu'", [&] { return label("Thoát ra menu"); } },
        { "confirm", "khong ghi duoc tep; bam 'Luu roi thoat'",
          [&] {
              std::filesystem::create_directory(save + ".tmp");
              return label("Lưu rồi thoát");
          } },
        { "play", "van con do va co bao loi; ghi lai duoc; Esc",
          [&] {
              if (g._denyT <= 0 || g._deny != "Không ghi được bản lưu") {
                  return false;
              }
              std::filesystem::remove(save + ".tmp");
              key(VK_ESCAPE);
              return true;
          } },
        { "pause", "bam 'Thoat ra menu'", [&] { return label("Thoát ra menu"); } },
        { "confirm", "bam 'Luu roi thoat'", [&] { return label("Lưu rồi thoát"); } },
        { "menu", "bam 'Choi tiep: Ngoai O, dot 1'", [&] { return label("Chơi tiếp: Ngoại Ô, đợt 1"); } },
        { "play", "ban luu dung (1 tru, dot 1); cho thang",
          [&] { return g._towers.size() == 1 && g._currentWave == 1 && g._waveInProgress && win(); } },
        { "name", "go ten 'Hạnh' roi xoa, go lai",
          [&] {
              for (wchar_t c : std::wstring(L"H\u1EA1nhx\b An")) {
                  PostMessageW(h, WM_CHAR, c, 1);
              }
              return true;
          } },
        { "name", "Enter",
          [&] {
              for (auto& l : ui::audit.labs) {
                  if (l.s == "Hạnh An") {
                      key(VK_RETURN);
                      return true;
                  }
              }
              return false;
          } },
        { "finish", "bam 'Lo Duc'", [&] { return label("Lò Đúc"); } },
        { "shop", "bam 'Quay lai'", [&] { return label("Quay lại"); } },
        { "finish", "bam 'Man ke'", [&] { return label("Màn kế"); } },
        { "play", "man 2; dong huong dan, goi dot",
          [&] {
              if (g._currentMapId != "MAP_2") {
                  return false;
              }
              click({ 960, 540 });
              key('N');
              return true;
          } },
        { "play", "cho quai lot het mang",
          [&] {
              if (!g._waveInProgress) {
                  return false;
              }
              g._lives = 1;
              g._enemies.clear();
              g.addEnemy(10, 1, 99999);
              return true;
          } },
        { "finish", "thua; bam 'Choi lai'", [&] { return g._isGameOver && label("Chơi lại"); } },
        { "play", "van moi 15 mang; Esc dong huong dan",
          [&] {
              if (g._lives != 15 || g._currentWave) {
                  return false;
              }
              key(VK_ESCAPE);
              return true;
          } },
        { "play", "Esc lan nua mo tam dung",
          [&] {
              if (!g._instructionsDismissed) {
                  return false;
              }
              key(VK_ESCAPE);
              return true;
          } },
        { "pause", "bam 'Thoat ra menu'", [&] { return label("Thoát ra menu"); } },
        { "confirm", "bam 'Thoat, khong luu'", [&] { return label("Thoát, không lưu"); } },
        { "menu", "bam 'So Quai'", [&] { return label("Sổ Quái"); } },
        { "book", "chuot phai quay lai",
          [&] {
              rclick({ 900, 600 });
              return true;
          } },
        { "menu", "bam 'Bang xep hang'", [&] { return label("Bảng xếp hạng"); } },
        { "scores", "co ten 'Hạnh An'; quay lai",
          [&] {
              bool f = false;
              for (auto& l : ui::audit.labs) {
                  f |= l.s == "Hạnh An";
              }
              return f && label("Quay lại");
          } },
        { "menu", "bam 'Gioi thieu'", [&] { return label("Giới thiệu"); } },
        { "about", "Esc",
          [&] {
              key(VK_ESCAPE);
              return true;
          } },
        { "menu", "bam 'Cai dat'", [&] { return label("Cài đặt"); } },
        { "settings", "Esc",
          [&] {
              key(VK_ESCAPE);
              return true;
          } },
        { "menu", "bam 'Chien dich'", [&] { return label("Chiến dịch"); } },
        // Van dau thang du 15 mang nen Ngoai O co 3 sao: Thu thach da mo.
        { "maps", "bam nut vung 1", [&] { return label("1"); } },
        { "maps", "bam 'Thu thach'", [&] { return label("Thử thách"); } },
        { "maps", "bam sang vung 2 (con khoa)", [&] { return label("2"); } },
        { "maps", "ve vung 1: Thu thach da tu bo chon", [&] { return label("1"); } },
        { "maps", "bam lai 'Thu thach'",
          [&] {
              return std::any_of(ui::audit.labs.begin(), ui::audit.labs.end(),
                                 [](const ui::Audit::Lab& l) { return !l.s.find("Thắng lần đầu +20"); }) &&
                     label("Thử thách");
          } },
        { "maps", "bam 'Vao tran'", [&] { return label("Vào trận (Enter)"); } },
        { "play", "Thu thach 5 mang; dong huong dan, goi dot",
          [&] {
              if (g.mode() != HARD || g._lives != 5 || g._currentMapId != "MAP_1") {
                  return false;
              }
              click({ 960, 540 });
              key('N');
              return true;
          } },
        { "play", "Esc tam dung",
          [&] {
              if (!g._waveInProgress) {
                  return false;
              }
              key(VK_ESCAPE);
              return true;
          } },
        { "pause", "ten hop ghi Thu thach; bam 'Thoat ra menu'",
          [&] {
              return std::any_of(ui::audit.labs.begin(), ui::audit.labs.end(),
                                 [](const ui::Audit::Lab& l) { return l.s == "Thử thách: tạm dừng"; }) &&
                     label("Thoát ra menu");
          } },
        { "confirm", "bam 'Luu roi thoat'", [&] { return label("Lưu rồi thoát"); } },
        { "menu", "bam 'Choi tiep' van Thu thach", [&] { return label("Chơi tiếp: Ngoại Ô, Thử thách, đợt 1"); } },
        { "play", "van la Thu thach; cho quai lot het mang",
          [&] {
              if (g.mode() != HARD || !g._waveInProgress) {
                  return false;
              }
              g._lives = 1;
              g._enemies.clear();
              g.addEnemy(10, 1, 99999);
              return true;
          } },
        { "finish", "thua Thu thach; bam 'Choi lai'", [&] { return g._isGameOver && label("Chơi lại"); } },
        { "play", "choi lai van la Thu thach; cho thang",
          [&] { return g.mode() == HARD && g._lives == 5 && !g._currentWave && win(); } },
        { "name", "Enter",
          [&] {
              key(VK_RETURN);
              return true;
          } },
        { "finish", "duoc vuong mien, sao giu nguyen; bam 'Man ke'",
          [&] { return pr.crowns.count("MAP_1") && pr.stars["MAP_1"] == 3 && label("Màn kế"); } },
        { "play", "man 2 con khoa: ve Chien dich; cho thang",
          [&] { return g._currentMapId == "MAP_2" && g.mode() == CAMPAIGN && g._lives == 15 && win(); } },
        { "name", "Enter",
          [&] {
              key(VK_RETURN);
              return true;
          } },
        { "finish", "bam 'Ve menu'", [&] { return label("Về menu"); } },
        { "menu", "bam 'Chien dich'", [&] { return label("Chiến dịch"); } },
        { "maps", "bam 'Thu thach'", [&] { return label("Thử thách"); } },
        { "maps", "bam 'Vao tran'", [&] { return label("Vào trận (Enter)"); } },
        { "play", "cho thang",
          [&] { return g._currentMapId == "MAP_1" && g.mode() == HARD && !g._currentWave && win(); } },
        { "name", "Enter",
          [&] {
              key(VK_RETURN);
              return true;
          } },
        { "finish", "bam 'Man ke'", [&] { return label("Màn kế"); } },
        { "play", "man 2 da 3 sao: la Thu thach; Esc hai lan",
          [&] {
              if (g._currentMapId != "MAP_2" || g.mode() != HARD) {
                  return false;
              }
              key(VK_ESCAPE);
              key(VK_ESCAPE);
              return true;
          } },
        { "pause", "bam 'Thoat ra menu'", [&] { return label("Thoát ra menu"); } },
        { "confirm", "bam 'Thoat, khong luu'", [&] { return label("Thoát, không lưu"); } },
        { "menu", "bam 'Bang xep hang'", [&] { return label("Bảng xếp hạng"); } },
        { "scores", "bang diem co nhan Thu thach; quay lai",
          [&] {
              return std::any_of(ui::audit.labs.begin(), ui::audit.labs.end(),
                                 [](const ui::Audit::Lab& l) { return l.s == "Thử thách"; }) &&
                     label("Quay lại");
          } },
        { "menu", "bam 'Chien dich'", [&] { return label("Chiến dịch"); } },
        { "maps", "chuot phai quay lai",
          [&] {
              rclick({ 900, 600 });
              return true;
          } },
        { "menu", "bam 'Thoat'", [&] { return label("Thoát"); } }
    };
    size_t at = 0;
    int wait = 0, settleF = 0;
    std::string last;
    bool dead = false;
    ui::audit = {};
    ui::audit.on = true;
    scr::onFrame = [&](const char* id, sf::RenderWindow& win_) {
        if (last != id) {
            printf("  [%s]\n", id);
            last = id;
            settleF = 0;
        }
        ++settleF;
        ++wait;
        if (at < S.size() && settleF > 3 && !std::strcmp(id, S[at].on) && S[at].go()) {
            printf("    %2d. %s\n", int(at + 1), S[at].what);
            ++at;
            wait = 0;
            settleF = 0;
        }
        ui::audit.boxes.clear();
        ui::audit.hots.clear();
        ui::audit.labs.clear();
        if (wait > 900 && !dead) {
            dead = true;
            printf("HONG  ket o man '%s', dang cho buoc %d: %s\n", id, int(at + 1),
                   at < S.size() ? S[at].what : "(het)");
            win_.close();
        }
    };
    runApp(w, loadMapInfos("data/maps_index.txt"), g, save, scores);
    scr::onFrame = nullptr;
    ui::audit = {};
    const bool ok = !dead && at == S.size();
    std::remove(save.c_str());
    std::remove(scores.c_str());
    check(ok, ("vong game that: " + std::to_string(at) + "/" + std::to_string(S.size()) + " buoc").c_str());
}

// ===================================================================== thoi gian ve
void Harness::perf() {
    sf::RenderWindow w(sf::VideoMode(1920, 1080), "p", sf::Style::None);
    w.setVisible(false);
    w.setVerticalSyncEnabled(false);
    applyLetterboxView(w);
    freshProgress();
    for (int i = 0; i < 14; ++i) {
        progress().seen.insert(i);
    }
    printf("GPU: %s\n", (const char*)glGetString(GL_RENDERER));
    for (int m = 0; m < 6; ++m) {
        cgame g;
        g._rng.seed(7);
        g.loadMap(MAPS[m].id, MAPS[m].dataFile);
        g._currentWave = 9;
        g._mode = ENDLESS;
        g._instructionsDismissed = true;
        g._money = 26000;
        for (int i = 0; i < 8; ++i) {
            bot(g, 5);
        }
        step(g, 2);
        g._event = cgame::EV_STORM;
        g.requestNextWave();
        g._event = cgame::EV_STORM;
        g._lives = 99999;
        g._maxLives = 99999;
        g._speedStep = 0;
        std::vector<double> all, up;
        size_t top = 0, fx = 0;
        double foes = 0;
        const float L = 2400;
        for (int f = 0; f < 1260; ++f) {
            int alive = 0;
            for (auto& e : g._enemies) {
                alive += e.isAlive();
            }
            while (alive < 60) {
                g.addEnemy(int(g._rng() % 14), 1, 40 + float(g._rng() % int(L)));
                ++alive;
            }
            if (f % 90 == 0) {
                g._fireCd = 0;
                g._am = 100;
                g.castAt(cgame::FIRE, g._enemies[0].getPosition());
                g.castAt(cgame::BELL, g._enemies.back().getPosition());
            }
            const auto a = std::chrono::steady_clock::now();
            g.update(sf::seconds(1 / 60.f));
            const auto b = std::chrono::steady_clock::now();
            w.clear();
            g.render(w);
            w.display();
            glFinish();
            const auto c = std::chrono::steady_clock::now();
            if (f < 60) {
                continue;
            }
            up.push_back(std::chrono::duration<double, std::milli>(b - a).count());
            all.push_back(std::chrono::duration<double, std::milli>(c - b).count());
            top = std::max(top, g._enemies.size());
            fx = std::max(fx, g.fx.count());
            foes += alive;
        }
        auto st = [](std::vector<double> v) {
            double s = 0;
            for (double x : v) {
                s += x;
            }
            std::sort(v.begin(), v.end());
            char b[96];
            std::snprintf(b, sizeof b, "TB %.2f  p99 %.2f  max %.2f ms", s / v.size(), v[v.size() * 99 / 100],
                          v.back());
            return std::string(b);
        };
        printf("%s: %zu tru, TB %.0f quai (nhieu nhat %zu), nhieu nhat %zu hat, %zu khung\n  ve    %s\n  tinh  %s\n",
               MAPS[m].id.c_str(), g._towers.size(), foes / all.size(), top, fx, all.size(), st(all).c_str(),
               st(up).c_str());
    }
}

// Anh nho 320x270 cua bon map cu: nen kem den va suong, thu nho phan giua, moi diem la trung binh 4x4.
void Harness::thumbs() {
    for (int i = 0; i < 4; ++i) {
        cgame g;
        g.loadMap(MAPS[i].id, MAPS[i].dataFile);
        g.renderWorld(); // tao san cac lop ve
        g._map->render(g._world);
        g.renderLight();
        g.renderFog();
        g._world.display();
        sf::Image a = g._world.getTexture().copyToImage(), o;
        o.create(320, 270);
        for (int y = 0; y < 270; ++y) {
            for (int x = 0; x < 320; ++x) {
                int s[3] = {};
                for (int q = 0; q < 16; ++q) {
                    auto c = a.getPixel(384 + x * 4 + q % 4, y * 4 + q / 4);
                    s[0] += c.r;
                    s[1] += c.g;
                    s[2] += c.b;
                }
                o.setPixel(x, y, sf::Color(s[0] / 16, s[1] / 16, s[2] / 16));
            }
        }
        failed += !o.saveToFile("assets/new/thumb_map" + std::to_string(i + 1) + ".png");
    }
}

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    std::cout.setstate(std::ios::failbit);
    SoundManager::isGlobalSoundEnabled = false;
    const std::string m = argc > 1 ? argv[1] : "test";
    if (m == "test") {
        Harness::test();
    }
    else if (m == "audit") {
        Harness::audit();
    }
    else if (m == "app") {
        Harness::app();
    }
    else if (m == "perf") {
        Harness::perf();
    }
    else if (m == "thumbs") {
        Harness::thumbs();
    }
    else if (m == "shots") {
        Harness::shots(1920, 1080, "");
    }
    else if (m == "shots768") {
        Harness::shots(1366, 768, "_768");
    }
    else if (m == "bot" && argc > 2) {
        sf::RenderWindow w(sf::VideoMode(64, 64), "b", sf::Style::None);
        w.setVisible(false);
        freshProgress();
        const int map = std::clamp(atoi(argv[2]), 0, 5);
        const bool sp = argc > 3 && argv[3][0] == '1';
        const int N = argc > 4 ? atoi(argv[4]) : 4, strat = argc > 5 ? atoi(argv[5]) : -1;
        const int seed = argc > 6 ? atoi(argv[6]) : 1000 * map, mode = argc > 7 ? atoi(argv[7]) : CAMPAIGN;
        for (int s = 0; s < 6; ++s) {
            if (strat < 0 || strat == s) {
                Harness::botRun(map, s, N, sp, seed, mode);
            }
        }
    }
    else {
        puts("Mode: test | audit | app | shots | shots768 | bot <map> <0|1> <so van> [tru] [hat giong] [che do] | perf "
             "| thumbs");
        return 2;
    }
    return failed != 0;
}
