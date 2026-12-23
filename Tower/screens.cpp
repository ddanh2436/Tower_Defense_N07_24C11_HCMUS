#include "screens.h"
#include "cgame.h"
#include "mapdata.h"
#include "GameView.h"
#include "Leaderboard.h"
#include "SoundManager.h"
#include <cmath>
using namespace ui;
using C = sf::Color;
using F = sf::FloatRect;

static float now() {
    static sf::Clock c;
    return c.getElapsedTime().asSeconds();
}

static bool key(const In& in, sf::Keyboard::Key k) {
    return in.key == k;
}

static void backdrop(RT& t, const char* p, C tint) {
    sf::Sprite s(tex(p, true));
    s.setScale(1920.f / s.getLocalBounds().width, 1080.f / s.getLocalBounds().height);
    s.setColor(tint);
    t.draw(s);
}

static void header(RT& t, const std::string& title, int ic) {
    panel(t, { 24, 20, 1872, 112 });
    icon(t, ic, 92, 75, 3);
    text(t, title, 140, 75, 72, YELLOW);
}

static void purse(RT& t, float right, float y) {
    const std::string s = std::to_string(progress().shards);
    const float w = ui::width(s, 48);
    text(t, s, right, y, 48, WHITE, R);
    icon(t, I_SHARD, right - w - 34, y, 2);
    text(t, "Mảnh đồng", right - w - 68, y, 32, DIM, R);
}

static void nav(const In& in, int& cur, int n) {
    if (key(in, sf::Keyboard::Up)) {
        cur = (cur + n - 1) % n;
    }
    if (key(in, sf::Keyboard::Down)) {
        cur = (cur + 1) % n;
    }
}

int scr::menu(RT& t, const In& in, const std::string& save) {
    static int cur = 0;
    backdrop(t, "assets/menu_background.png", C::White);
    rect(t, { 0, 0, 1920, 1080 }, C(10, 14, 40, 50));
    icon(t, I_BELL, 176, 176 + std::sin(now() * 2) * 4, 6);
    text(t, "Hồi Chuông", 266, 150, 144, YELLOW);
    text(t, "Giữ chuông cho vương quốc. Gõ một tiếng, cả đoàn quái quay đầu.", 272, 244, 38, WHITE);

    struct It {
        std::string s;
        int ic;
        GameState g;
    };

    const It I[] = { { "Chiến dịch", I_PLAY, GameState::ShowingMapSelection },
                     { save.empty() ? "Chưa có ván lưu" : "Chơi tiếp: " + save, I_CLOCK, GameState::LoadingGame },
                     { "Lò Đúc", I_ANVIL, GameState::ShowingShop },
                     { "Sổ Quái", I_BOOK, GameState::ShowingBook },
                     { "Bảng xếp hạng", I_STAR, GameState::ShowingLeaderboard },
                     { "Cài đặt", I_GEAR, GameState::SettingsScreen },
                     { "Giới thiệu", I_HEART, GameState::ShowingAboutUs },
                     { "Thoát", I_NONE, GameState::Exiting } };
    nav(in, cur, 8);
    int out = key(in, sf::Keyboard::Return) && (cur != 1 || !save.empty()) ? int(I[cur].g) + 1 : 0;
    for (int i = 0; i < 8; ++i) {
        const F r(120, 300 + i * 92.f, 620, 80);
        if (r.contains(in.m)) {
            cur = i;
        }
        if (button(t, in, r, I[i].s, I[i].ic, i == 0 ? PRIMARY : NORMAL, i != 1 || !save.empty(), cur == i, 42)) {
            out = int(I[i].g) + 1;
        }
    }
    purse(t, 1880, 1036);
    return out;
}

int scr::scores(RT& t, const In& in, const std::vector<ScoreEntry>& s) {
    backdrop(t, "assets/valley_edit.png", C(120, 110, 150));
    header(t, "Bảng xếp hạng", I_STAR);
    const F r(160, 160, 1600, 776);
    panel(t, r, C(24, 28, 58, 240));
    static const char* H[] = { "Hạng", "Tên", "Chế độ", "Điểm", "Quái hạ", "Thời gian" };
    static const float X[] = { 220, 400, 700, 1100, 1370, 1710 };
    for (int k = 0; k < 6; ++k) {
        text(t, H[k], X[k], 206, 36, DIM, k < 3 ? L : R);
    }
    rect(t, { 200, 234, 1520, 2 }, C(222, 159, 71, 120));
    if (s.empty()) {
        text(t, "Chưa có ai. Thắng một màn để ghi tên đầu tiên.", 960, 540, 44, CREAM, M);
    }
    for (size_t i = 0; i < s.size() && i < 10; ++i) {
        const float y = 272 + i * 66;
        const C c = i == 0 ? YELLOW : i == 1 ? C(213, 222, 236) : i == 2 ? C(240, 170, 120) : WHITE;
        if (i % 2 == 0) {
            rect(t, { 200, y - 30, 1520, 60 }, C(38, 45, 86, 190));
        }
        if (i < 3) {
            icon(t, I_STAR, 238, y, 1.5f, i == 0 ? C::White : i == 1 ? C(190, 210, 240) : C(230, 150, 110));
        }
        text(t, std::to_string(i + 1), 290, y, 40, c, R);
        text(t, s[i].playerName, 400, y, 42, c);
        text(t, MODE_NAME[s[i].mode], 700, y, 36, s[i].mode == CAMPAIGN ? DIM : YELLOW);
        if (s[i].mode != CAMPAIGN) {
            icon(t, s[i].mode == HARD ? I_CROWN : I_INFINITY, 672, y, 1.5f);
        }
        text(t, std::to_string(s[i].score), 1100, y, 42, c, R);
        text(t, std::to_string(s[i].enemiesDefeated), 1370, y, 40, CREAM, R);
        const int sec = int(s[i].timeTaken);
        text(t, std::to_string(sec / 60) + " phút " + std::to_string(sec % 60) + " giây", 1710, y, 36, CREAM, R);
    }
    return button(t, in, { 24, 956, 280, 88 }, "Quay lại", I_NONE) || key(in, sf::Keyboard::Escape) ? 2 : 0;
}

int scr::about(RT& t, const In& in) {
    backdrop(t, "assets/about_us.png", C(96, 84, 120));
    rect(t, { 0, 0, 1920, 1080 }, C(14, 16, 40, 150));
    header(t, "Giới thiệu", I_HEART);
    panel(t, { 24, 152, 1872, 784 }, C(24, 28, 58, 240));
    text(t, "Nhóm 07, Trường Đại học Khoa học Tự nhiên, ĐHQG-HCM", 960, 212, 48, YELLOW, M);

    static const struct {
        const char* n;
        float x, y;
    } P[] = { { "Loch Kien", 200, 480 },
              { "Tien Phat", 613, 480 },
              { "Duy Anh", 998, 486 },
              { "Quoc Khanh", 1367, 480 },
              { "Manh Dat", 1746, 486 } };

    static sf::Texture& a = tex("assets/about_us.png", true);
    const float k = a.getSize().x / 1920.f;
    for (int i = 0; i < 5; ++i) {
        const float cx = 236 + i * 362.f, R0 = 148;
        panel(t, { cx - 164, 270, 328, 430 }, NAVY2, C(108, 129, 161));
        sf::CircleShape c(R0, 48);
        c.setOrigin(R0, R0);
        c.setPosition(cx, 446);
        c.setTexture(&a);
        c.setTextureRect(sf::IntRect((P[i].x - 146) * k, (P[i].y - 146) * k, 292 * k, 292 * k));
        c.setOutlineThickness(6);
        c.setOutlineColor(GOLD);
        t.draw(c);
        text(t, P[i].n, cx, 650, 48, CREAM, M);
    }
    para(t,
         "Hồi Chuông là game thủ thành làm bằng C++17 và SFML 2.6. Font chữ VT323 theo giấy phép OFL. Quái mới, trụ "
         "mới, bản đồ và biểu tượng tự vẽ bằng Python.",
         960, 748, 38, 1640, WHITE, M);
    return button(t, in, { 24, 956, 280, 88 }, "Quay lại", I_NONE) || key(in, sf::Keyboard::Escape) ? 2 : 0;
}

int scr::askName(RT& t, const In& in, sf::String& name, long score) {
    for (sf::Uint32 u : in.typed) {
        if (u == 8) {
            if (!name.isEmpty()) {
                name.erase(name.getSize() - 1);
            }
        }
        else if (u >= 32 && u != 127 && name.getSize() < 12 && (u == 32 ? !name.isEmpty() : font().hasGlyph(u))) {
            name += u;
        }
    }
    modal();
    rect(t, { 0, 0, 1920, 1080 }, C(8, 10, 30, 175));
    panel(t, { 560, 330, 800, 420 });
    text(t, "Thắng rồi! Tên bạn là gì?", 960, 396, 60, YELLOW, M);
    text(t, "Điểm " + std::to_string(score), 960, 452, 40, CREAM, M);
    panel(t, { 640, 490, 640, 96 }, INK);
    const auto u = name.toUtf8();
    const std::string s(u.begin(), u.end());
    const float w = s.empty() ? 0 : text(t, s, 672, 536, 56);
    if (std::fmod(now(), 1.f) < .55f) {
        rect(t, { 676 + w, 512, 5, 48 }, YELLOW);
    }
    if (s.empty()) {
        text(t, "Người chơi", 690, 536, 56, C(90, 98, 140));
    }
    return button(t, in, { 760, 616, 400, 88 }, "Ghi tên (Enter)", I_NONE, PRIMARY) || key(in, sf::Keyboard::Return) ||
                   key(in, sf::Keyboard::Escape)
               ? 1
               : 0;
}

static const char* const PAGE_NAME[] = { "Vương Quốc", "Ngoài Biên Ải" }; // theo MapDef::page

int scr::maps(RT& t, const In& in, const std::vector<MapInfo>& m, const cgame& g, MapSel& s) {
    const int n = (int)m.size();
    s.cur = std::max(0, std::min(n - 1, s.cur));
    const int page = mapDef(m[s.cur].id).page;
    int pages = 1;
    int got[2] = {}, all[2] = {}; // sao tung trang
    for (auto& q : m) {
        const int k = mapDef(q.id).page;
        pages = std::max(pages, k + 1);
        got[k] += progress().stars.count(q.id) ? progress().stars.at(q.id) : 0;
        all[k] += 3;
    }
    Progress& pr = progress();
    backdrop(t, page ? "assets/new/bg_outpost.png" : "assets/mapSelectingScreen.png", page ? C(120, 104, 120) : C::White);
    panel(t, { 24, 20, 760, 100 });
    icon(t, I_BELL, 88, 68, 3);
    text(t, PAGE_NAME[page], 132, 68, 64, YELLOW);
    for (int i = 0; !page && i + 1 < n && !mapDef(m[i + 1].id).page; ++i) {
        const sf::Vector2f at = mapDef(m[i].id).pin, d = mapDef(m[i + 1].id).pin - at;
        const int k = int(std::hypot(d.x, d.y) / 26);
        for (int j = 2; j < k - 1; ++j) {
            const sf::Vector2f q = at + d * (float(j) / k) + sf::Vector2f(0, std::sin(3.14f * j / k) * 26);
            rect(t, { std::round(q.x) - 5, std::round(q.y) - 5, 10, 10 }, C(70, 36, 30));
            rect(t, { std::round(q.x) - 3, std::round(q.y) - 3, 6, 6 }, C(201, 65, 60));
        }
    }
    for (int i = 0; i < n; ++i) {
        const MapDef& md = mapDef(m[i].id);
        if (md.page || page) {
            continue;
        }
        const sf::Vector2f at = md.pin;
        const F r(at.x - 46, at.y - 46, 92, 92);
        const bool hov = r.contains(in.m), sel = s.cur == i;
        if (hov && in.click) {
            s.cur = i;
        }
        hot(r);
        panel(t, r, sel ? C(150, 48, 52) : hov ? C(80, 58, 80) : NAVY, sel || hov ? YELLOW : GOLD);
        text(t, std::to_string(i + 1), at.x, at.y - 2, 64, WHITE, M);
        const int st = pr.stars.count(m[i].id) ? pr.stars.at(m[i].id) : 0;
        const float w = ui::width(m[i].name, 36) + 36;
        rect(t, { at.x - w / 2, at.y + 47, w, 51 }, C(24, 28, 58, 225));
        text(t, m[i].name, at.x, at.y + 74, 36, sel ? YELLOW : CREAM, M);
        for (int k = 0; k < 3; ++k) {
            icon(t, k < st ? I_STAR : I_STAR0, at.x + (k - 1) * 34, at.y - 66, 1.4f);
        }
        if (pr.crowns.count(m[i].id)) {
            icon(t, I_CROWN, at.x, at.y - 104, 2);
        }
    }
    if (page) { // cac trang sau: the lon co anh, luat rieng va ten
        int slot = 0;
        for (int i = 0; i < n; ++i) {
            const MapDef& md = mapDef(m[i].id);
            if (md.page != page) {
                continue;
            }
            const F r(48 + (slot % 2) * 652.f, 152 + (slot / 2) * 408.f, 628, 384);
            ++slot;
            const bool hov = r.contains(in.m), sel = s.cur == i;
            if (hov && in.click) {
                s.cur = i;
            }
            hot(r);
            panel(t, r, sel ? C(96, 50, 66) : hov ? C(56, 66, 116) : NAVY, sel || hov ? YELLOW : GOLD);
            rect(t, { r.left + 18, r.top + 18, 592, 240 }, INK);
            sf::Sprite th(tex(md.thumb), { 12, 48, 296, 120 });
            th.setScale(2, 2);
            th.setPosition(r.left + 18, r.top + 18);
            t.draw(th);
            text(t, std::to_string(i + 1) + ". " + m[i].name, r.left + 26, r.top + 290, 48, sel ? YELLOW : CREAM);
            const int st = pr.stars.count(m[i].id) ? pr.stars.at(m[i].id) : 0;
            for (int k = 0; k < 3; ++k) {
                icon(t, k < st ? I_STAR : I_STAR0, r.left + 480 + k * 46, r.top + 288, 2);
            }
            if (pr.crowns.count(m[i].id)) {
                icon(t, I_CROWN, r.left + 428, r.top + 288, 2);
            }
            if (md.rule) {
                icon(t, md.ruleIcon, r.left + 44, r.top + 341, 1.5f);
                text(t, md.rule, r.left + 74, r.top + 340, 34, CREAM);
            }
        }
    }
    if (key(in, sf::Keyboard::Right) || key(in, sf::Keyboard::Down)) {
        s.cur = (s.cur + 1) % n;
    }
    if (key(in, sf::Keyboard::Left) || key(in, sf::Keyboard::Up)) {
        s.cur = (s.cur + n - 1) % n;
    }
    // Bang ben phai: thong tin vung dang chon.
    const MapInfo& mi = m[s.cur];
    const bool open = pr.hardOpen(mi.id);
    if (s.mode == HARD && !open) {
        s.mode = CAMPAIGN; // vua doi sang map con khoa
    }
    const F p(1372, 20, 524, 1040);
    panel(t, p, C(24, 28, 58, 244));
    const float x = p.left + 24, W = p.width - 48;
    panel(t, { x, 44, W, 246 }, INK);
    const MapDef& def = mapDef(mi.id);
    sprite(t, def.thumb, { 0, 42, 230, 116 }, x + W / 2, 166, 2);
    text(t, mi.name, x, 330, 60, YELLOW);
    const int st = pr.stars.count(mi.id) ? pr.stars.at(mi.id) : 0;
    for (int k = 0; k < 3; ++k) {
        icon(t, k < st ? I_STAR : I_STAR0, x + W - 110 + k * 46, 328, 2);
    }
    if (pr.crowns.count(mi.id)) {
        icon(t, I_CROWN, x + W - 160, 328, 2);
    }
    para(t, def.desc, x, 368, 32, W, CREAM);
    text(t, "Quái ở đây", x, 492, 30, DIM);
    std::vector<int> es;
    cgame::unlockMapEnemies(mi.id, es);
    const int row = es.size() > 10 ? 6 : 5; // hai hang
    const float cw = W / row;
    for (size_t i = 0; i < es.size() && i < size_t(row) * 2; ++i) {
        const auto& e = g.enemyTypes()[es[i]];
        const bool seen = pr.seen.count(es[i]);
        const float cx = x + cw * (i % row + .5f), cy = 544 + (i / row) * 84;
        rect(t, { cx - cw / 2 + 4, cy - 38, cw - 8, 76 }, NAVY2);
        const int f = e.frameSize.x;
        sprite(t, e.texturePaths.at(WALKING).at(SIDE),
               f > 64   ? sf::IntRect(8, 6, 80, 72)
               : f > 48 ? sf::IntRect(0, 0, 64, 64)
                        : sf::IntRect(0, 0, 48, 48),
               cx, cy, f > 64 ? (row > 5 ? .8f : 1.f) : f > 48 ? (row > 5 ? 1.f : 1.25f) : row > 5 ? 1.5f : 2.f, seen ? C::White : C(10, 12, 32));
    }
    text(t, "Chế độ", x, 694, 30, DIM);
    if (button(t, in, { x, 712, W / 2 - 6, 70 }, MODE_NAME[CAMPAIGN], I_NONE, NORMAL, true, s.mode == CAMPAIGN, 36)) {
        s.mode = CAMPAIGN;
    }
    if (button(t, in, { x + W / 2 + 6, 712, W / 2 - 6, 70 }, MODE_NAME[ENDLESS], I_INFINITY, NORMAL, true,
               s.mode == ENDLESS, 36)) {
        s.mode = ENDLESS;
    }
    const F hr(x, 790, W, 70);
    if (button(t, in, hr, MODE_NAME[HARD], open ? I_CROWN : I_LOCK, NORMAL, open, s.mode == HARD, 36)) {
        s.mode = HARD;
    }
    const int best = pr.best.count(mi.id) ? pr.best.at(mi.id) : 0;
    const bool why = !open && hr.contains(in.m); // re hay bam vao nut khoa deu thay ly do
    para(t,
         why              ? "Cần 3 sao ở màn này để mở Thử thách. Hiện có " + std::to_string(st) + " sao."
         : s.mode == HARD ? "Quái trâu hơn. Tối đa 5 mạng, kể cả khi có Tường Dày. Gọi đợt sớm được vàng gấp đôi. " +
                                (pr.crowns.count(mi.id) ? std::string("Thắng +12 mảnh.") : "Thắng lần đầu +40 mảnh.")
         : s.mode == ENDLESS
             ? (best ? "Xa nhất: đợt " + std::to_string(best) + ". " : std::string("Chưa có kỷ lục. ")) +
                   "Mỗi đợt được 2 mảnh đồng."
             : "Thắng lần đầu +20 mảnh, mỗi sao +10.",
         x, 870, 28, W, why ? YELLOW : CREAM);
    int out = 0;
    if (button(t, in, { x, 966, W, 78 }, "Vào trận (Enter)", I_PLAY, PRIMARY, true, false, 48) ||
        key(in, sf::Keyboard::Return)) {
        out = 1;
    }
    if (button(t, in, { 24, 976, 240, 80 }, "Quay lại", I_NONE) || key(in, sf::Keyboard::Escape)) {
        out = 2;
    }
    if (button(t, in, { 280, 976, 240, 80 }, "Lò Đúc", I_ANVIL)) {
        out = 3;
    }
    const int to = (page + 1) % pages;
    if (pages > 1 && button(t, in, { 536, 976, 480, 80 },
                            std::string(PAGE_NAME[to]) + "  " + std::to_string(got[to]) + "/" + std::to_string(all[to]),
                            I_STAR, PRIMARY, true, false, 40)) {
        for (int i = n - 1; i >= 0; --i) { // map dau cua trang kia
            s.cur = mapDef(m[i].id).page == to ? i : s.cur;
        }
    }
    return out;
}

int scr::shop(RT& t, const In& in) {
    Progress& p = progress();
    backdrop(t, "assets/new/bg_snow.png", C(86, 62, 92));
    for (int i = 0; i < 3; ++i) {
        Fx::drawLight(t, { 300 + i * 660.f, 1080 }, 620 + 30 * std::sin(now() * 3 + i), C(255, 120, 50, 90),
                      sf::BlendAdd);
    }
    header(t, "Lò Đúc", I_ANVIL);
    purse(t, 1860, 75);
    for (int i = 0; i < UP_COUNT; ++i) {
        const F r(24 + (i % 2) * 944.f, 152 + (i / 2) * 196.f, 928, 180);
        const int lv = p.up[i];
        const UpInfo& u = UPS[i];
        panel(t, r, C(24, 28, 58, 240), lv == 3 ? YELLOW : GOLD);
        panel(t, { r.left + 22, r.top + 26, 124, 124 }, INK, C(108, 129, 161));
        icon(t, u.icon, r.left + 84, r.top + 87, 4);
        text(t, u.name, r.left + 170, r.top + 44, 48, YELLOW);
        text(t, lv ? fmt(u.desc, u.v[lv]) : std::string("Chưa nâng"), r.left + 170, r.top + 88, 32, lv ? WHITE : DIM);
        if (lv < 3) {
            icon(t, I_ARROW, r.left + 182, r.top + 130, 1);
            text(t, fmt(u.desc, u.v[lv + 1]), r.left + 206, r.top + 130, 32, GREEN);
        }
        else {
            text(t, "Đã đúc hết bậc", r.left + 170, r.top + 130, 32, GREEN);
        }
        for (int k = 0; k < 3; ++k) {
            icon(t, I_BELL, r.left + 720 + k * 60, r.top + 46, 2, k < lv ? C::White : C(46, 52, 96));
        }
        if (lv < 3) {
            if (button(t, in, { r.left + 690, r.top + 84, 212, 72 }, std::to_string(UP_COST[lv]), I_SHARD, PRIMARY,
                       p.canBuy(i), false, 44)) {
                p.buy(i);
                SoundManager::playSoundEffect("assets/new/sfx_clang.wav");
            }
        }
    }
    int out = 0;
    if (button(t, in, { 24, 956, 280, 88 }, "Quay lại", I_NONE) || key(in, sf::Keyboard::Escape)) {
        out = 2;
    }
    if (button(t, in, { 324, 956, 420, 88 }, "Hoàn hết " + std::to_string(p.spent()) + " mảnh", I_NONE, DANGER,
               p.spent() > 0)) {
        p.refund();
    }
    text(t, "Hoàn điểm miễn phí, thử kiểu nào cũng được.", 1890, 1000, 34, CREAM, R);
    return out;
}

int scr::book(RT& t, const In& in, const cgame& g, int& cur) {
    const auto& E = g.enemyTypes();
    const Progress& p = progress();
    backdrop(t, "assets/new/bg_mist.png", C(82, 72, 110));
    header(t, "Sổ Quái", I_BOOK);
    int n = 0;
    for (int s : p.seen) {
        n += s >= 0 && s < (int)E.size();
    }
    text(t, "Đã gặp " + std::to_string(n) + "/" + std::to_string(E.size()), 1860, 75, 44, CREAM, R);
    if (key(in, sf::Keyboard::Right)) {
        cur = (cur + 1) % E.size();
    }
    if (key(in, sf::Keyboard::Left)) {
        cur = (cur + E.size() - 1) % E.size();
    }
    if (key(in, sf::Keyboard::Down)) {
        cur = std::min<int>(cur + 5, E.size() - 1);
    }
    if (key(in, sf::Keyboard::Up)) {
        cur = std::max(cur - 5, 0);
    }
    panel(t, { 24, 152, 1000, 784 }, C(24, 28, 58, 236));
    const int fr = int(now() * 6) % 6, PER = 15, page = cur / PER, pages = ((int)E.size() + PER - 1) / PER;
    if (pages > 1) {
        if (button(t, in, { 324, 956, 88, 88 }, "<", I_NONE, NORMAL, page > 0)) {
            cur = (page - 1) * PER;
        }
        text(t, "Trang " + std::to_string(page + 1) + "/" + std::to_string(pages), 516, 999, 40, CREAM, M);
        if (button(t, in, { 620, 956, 88, 88 }, ">", I_NONE, NORMAL, page + 1 < pages)) {
            cur = (page + 1) * PER;
        }
    }
    for (int i = page * PER; i < std::min((int)E.size(), (page + 1) * PER); ++i) {
        const int cell = i % PER;
        const F r(52 + (cell % 5) * 190.f, 180 + (cell / 5) * 246.f, 180, 232);
        const bool hov = r.contains(in.m), seen = p.seen.count(i);
        if (hov && in.click) {
            cur = i;
        }
        hot(r);
        panel(t, r, cur == i ? C(80, 58, 100) : hov ? C(56, 66, 116) : NAVY2, cur == i ? YELLOW : C(108, 129, 161));
        const int f = E[i].frameSize.x;
        sprite(t, E[i].texturePaths.at(WALKING).at(DOWN), { cur == i ? fr * f : 0, 0, f, f }, r.left + 90, r.top + 96,
               f > 64 ? 1.5f : f > 48 ? 2.25f : 3.f, seen ? C::White : C(10, 12, 32));
        const std::string nm = seen ? E[i].name : "???";
        text(t, nm, r.left + 90, r.top + 200, ui::width(nm, 32) > 156 ? 28 : 32, seen ? CREAM : DIM, M);
    }
    // Trang ben phai: con dang chon.
    const EnemyType& e = E[cur];
    const bool seen = p.seen.count(cur);
    panel(t, { 1044, 152, 852, 784 }, C(24, 28, 58, 236));
    const int f = e.frameSize.x;
    const char* nm[] = { "Trước", "Lưng", "Ngang" };
    const MovementDirection dd[] = { DOWN, UP, SIDE };
    for (int k = 0; k < 3; ++k) {
        const float cx = 1194 + k * 276;
        panel(t, { cx - 126, 176, 252, 236 }, C(66, 88, 72), C(108, 129, 161));
        sprite(t, e.texturePaths.at(WALKING).at(dd[k]), { fr * f, 0, f, f }, cx, 288, f > 64 ? 2.f : f > 48 ? 3.f : 4.f,
               seen ? C::White : C(16, 22, 30));
        text(t, nm[k], cx - 108, 202, 28, CREAM);
    }
    text(t, seen ? e.name : "Chưa gặp", 1076, 462, 64, YELLOW);
    if (!seen) {
        para(t, "Gặp nó trong trận một lần thì trang này sẽ mở.", 1076, 510, 36, 780, DIM);
    }
    else {
        float bx = 1868;
        auto tag = [&](int ic, const char* s) {
            const float w = ui::width(s, 30) + 66;
            bx -= w;
            rect(t, { bx, 435, w - 10, 50 }, C(80, 58, 100));
            icon(t, ic, bx + 24, 461, 1.2f);
            text(t, s, bx + 44, 460, 30, WHITE);
        };
        if (e.flying) {
            tag(I_WING, "Bay");
        }
        if (e.bellProof) {
            tag(I_MUTE, "Miễn chuông");
        }
        if (e.kind == EnemyType::HEALER) {
            tag(I_HEAL, "Hồi máu");
        }
        if (e.kind == EnemyType::GOLEM) {
            tag(I_ROOT, "Dậm đất");
        }
        if (e.kind == EnemyType::SPLITTER) {
            tag(I_BLAST, "Tách đôi");
        }
        if (e.kind == EnemyType::CARRIER) {
            tag(I_BLAST, "Chở quân");
        }
        if (e.kind == EnemyType::JAMMER) {
            tag(I_JAM, "Nhiễu chuông");
        }
        if (e.kind == EnemyType::FORTRESS) {
            tag(I_TARGET, "Khóa trụ");
        }
        if (e.kind == EnemyType::MOTHERSHIP) {
            tag(I_WING, "Thả máy bay");
        }
        if (e.kind == EnemyType::LURKER) {
            tag(I_MUD, "Lặn bùn");
        }
        if (e.kind == EnemyType::SPAWNER) {
            tag(I_BLAST, "Phun con");
        }
        if (e.kind == EnemyType::LAVAPROOF) {
            tag(I_LAVA, "Chịu lửa");
        }
        if (e.kind == EnemyType::CRUST) {
            tag(I_LAVA, "Nứt mai");
        }
        if (e.kind == EnemyType::TURTLE) {
            tag(I_SHIELD, "Rút mai");
        }
        const int back = e.armourBack < 0 ? e.armour / 2 : e.armourBack;

        struct Rw {
            int ic;
            const char* n;
            float k;
            std::string v;
            C c;
        };

        const Rw rw[] = { { I_HEART, "Máu gốc", std::sqrt(e.health / 2600.f), std::to_string(e.health), RED },
                          { I_FF, "Tốc độ", e.speed / 36, std::to_string(int(e.speed)), CYAN },
                          { I_SHIELD, "Giáp trước", std::min(1.f, e.armour / 20.f), std::to_string(e.armour), C(148, 163, 187) },
                          { I_DAGGER, "Giáp lưng", std::min(1.f, back / 20.f), std::to_string(back), YELLOW },
                          { I_SKULL, "Mất mạng khi lọt", std::min(1.f, e.livesCost / 5.f), std::to_string(e.livesCost), GOLD } };
        for (int k = 0; k < 5; ++k) {
            const float y = 528 + k * 52;
            icon(t, rw[k].ic, 1096, y, 1.5f);
            text(t, rw[k].n, 1126, y, 34, DIM);
            bar(t, { 1380, y - 14, 400, 28 }, rw[k].k, rw[k].c);
            text(t, rw[k].v, 1864, y, 40, WHITE, R);
        }
        rect(t, { 1076, 786, 788, 2 }, C(222, 159, 71, 120));
        para(t, e.tip, 1076, 802, 38, 788, CREAM);
    }
    return button(t, in, { 24, 956, 280, 88 }, "Quay lại", I_NONE) || key(in, sf::Keyboard::Escape) ? 2 : 0;
}

int scr::settings(RT& t, const In& in) {
    Progress& p = progress();
    backdrop(t, "assets/new/bg_mist.png", C(82, 72, 110));
    header(t, "Cài đặt", I_GEAR);
    panel(t, { 460, 220, 1000, 520 }, C(24, 28, 58, 240));
    const char *on = "Bật", *off = "Tắt";
    const bool snd = SoundManager::getGlobalSoundState(), mus = SoundManager::getGameMusicState();
    auto row = [&](int i, const char* s) {
        text(t, s, 510, 286 + i * 120.f, 48, WHITE);
        return 246 + i * 120.f;
    };
    if (button(t, in, { 1180, row(0, "Âm thanh"), 230, 80 }, snd ? on : off, I_NONE, snd ? PRIMARY : NORMAL)) {
        SoundManager::toggleGlobalSound();
        p.keepSound();
    }
    if (button(t, in, { 1180, row(1, "Nhạc trong trận"), 230, 80 }, mus ? on : off, I_NONE, mus ? PRIMARY : NORMAL)) {
        SoundManager::toggleGameMusic();
        p.keepSound();
    }
    const float y = row(2, "Âm lượng");
    if (button(t, in, { 1000, y, 80, 80 }, "-")) {
        SoundManager::adjustMasterVolume(-10);
        p.keepSound();
    }
    bar(t, { 1096, y + 24, 218, 32 }, SoundManager::getMasterVolumeSetting() / 100, YELLOW);
    if (button(t, in, { 1330, y, 80, 80 }, "+")) {
        SoundManager::adjustMasterVolume(10);
        p.keepSound();
    }
    if (button(t, in, { 1180, row(3, "Giảm hạt và rung màn"), 230, 80 }, p.reduceFx ? on : off, I_NONE,
               p.reduceFx ? PRIMARY : NORMAL)) {
        p.reduceFx = !p.reduceFx;
        p.save();
    }
    return button(t, in, { 24, 956, 280, 88 }, "Quay lại", I_NONE) || key(in, sf::Keyboard::Escape) ? 2 : 0;
}

int scr::list(RT& t, const In& in, const std::string& title, const std::vector<std::string>& it, int& cur) {
    const float H = 190 + it.size() * 100.f;
    const F r(660, 540 - H / 2, 600, H);
    modal();
    rect(t, { 0, 0, 1920, 1080 }, C(8, 10, 30, 165));
    panel(t, r);
    text(t, title, 960, r.top + 74, 68, YELLOW, M);
    nav(in, cur, it.size());
    int out = key(in, sf::Keyboard::Return) ? cur + 1 : 0;
    for (int i = 0; i < (int)it.size(); ++i) {
        const F b(r.left + 50, r.top + 140 + i * 100, 500, 84);
        if (b.contains(in.m)) {
            cur = i;
        }
        if (button(t, in, b, it[i], I_NONE, i == 0 ? PRIMARY : NORMAL, true, cur == i, 44)) {
            out = i + 1;
        }
    }
    return out;
}

int scr::finish(RT& t, const In& in, const cgame& g, int shards, float tm, int& cur) {
    const bool win = g.hasWon(), en = g.mode() == ENDLESS, hard = g.mode() == HARD;
    modal();
    rect(t, { 0, 0, 1920, 1080 }, C(8, 10, 30, sf::Uint8(std::min(1.f, tm * 3) * 175)));
    const F r(500, 130, 920, 850);
    panel(t, r, C(24, 28, 58, 250), win ? YELLOW : en ? GOLD : RED);
    text(t,
         win    ? hard ? "Vượt Thử thách!" : "Chiến thắng!"
         : en   ? "Dừng ở đợt " + std::to_string(g.getWave())
         : hard ? "Thua Thử thách"
                : "Chuông đã tắt",
         960, 212, 100, win || en ? YELLOW : RED, M);
    if (win && hard) {
        icon(t, I_CROWN, 960, 344, 6); // sao la cua Chien dich, Thu thach chi co vuong mien
    }
    else if (win) {
        for (int i = 0; i < 3; ++i) {
            const float k = std::max(0.f, std::min(1.f, (tm - .3f - i * .3f) * 4));
            icon(t, I_STAR0, 960 + (i - 1) * 150, 344 - (i == 1) * 14, 6);
            if (i < g.stars() && k > 0) {
                icon(t, I_STAR, 960 + (i - 1) * 150, 344 - (i == 1) * 14, k < 1 ? 6 + 4 * (1 - k) : 6,
                     C(255, 255, 255, sf::Uint8(255 * k)));
            }
        }
    }
    else {
        icon(t, en ? I_INFINITY : I_BELL, 960, 344, 6);
        if (!en) {
            icon(t, I_MUTE, 960, 344, 6);
        }
    }
    const int s = int(g.getLevelTime().asSeconds());

    struct Rw {
        int ic;
        const char* n;
        std::string v;
    };

    const Rw rw[] = { { I_SKULL, "Quái đã hạ", std::to_string(g.getEnemiesDefeated()) },
                      { I_CLOCK, "Thời gian", std::to_string(s / 60) + " phút " + std::to_string(s % 60) + " giây" },
                      { I_STAR, "Điểm", std::to_string(g.calculateScore()) },
                      { I_SHARD, "Mảnh đồng", "+" + std::to_string(shards) } };
    for (int i = 0; i < 4; ++i) {
        const float y = 456 + i * 50;
        icon(t, rw[i].ic, 634, y, 1.5f);
        text(t, rw[i].n, 666, y, 40, DIM);
        text(t, rw[i].v, 1286, y, 40, i == 3 ? YELLOW : WHITE, R);
    }
    const std::string hint = g.hint();
    rect(t, { 536, 646, 848, 78 }, C(38, 58, 70));
    const auto hl = wrap(hint, 30, 800);
    for (size_t i = 0; i < hl.size() && i < 2; ++i) {
        text(t, hl[i], 960, hl.size() == 1 ? 685 : 669 + i * 32.f, 30, C(190, 240, 170), M);
    }
    std::vector<std::pair<std::string, int>> B = { { "Chơi lại", 2 }, { "Lò Đúc", 4 }, { "Về menu", 3 } };
    if (win) {
        B.insert(B.begin(), { "Màn kế", 1 });
    }
    nav(in, cur, B.size());
    cur = std::min<int>(cur, B.size() - 1);
    int out = key(in, sf::Keyboard::Return) ? B[cur].second : 0;
    for (int i = 0; i < (int)B.size(); ++i) {
        const bool w = !win && i == 0;
        const float bx = win ? 610 + (i % 2) * 356.f
                         : i ? 610 + (i - 1) * 356.f
                             : 610,
                    by = win ? 744 + (i / 2) * 108.f
                         : i ? 852.f
                             : 744.f;
        const F b(bx, by, w ? 700 : 344, 92);
        if (b.contains(in.m)) {
            cur = i;
        }
        if (button(t, in, b, B[i].first, B[i].second == 4 ? I_ANVIL : I_NONE, i == 0 ? PRIMARY : NORMAL, true, cur == i,
                   46)) {
            out = B[i].second;
        }
    }
    return out;
}

// ------------------------------------------------------------------ vong lap that
std::function<void(const char*, sf::RenderWindow&)> scr::onFrame;

template <class Fn>
int scr::run(sf::RenderWindow& w, const char* id, Fn frame) {
    In in;
    w.setKeyRepeatEnabled(true);
    // Chi de to sang nut duoi con tro; cu bam lay toa do trong su kien.
    in.m = w.mapPixelToCoords(sf::Mouse::getPosition(w));
    while (w.isOpen()) {
        sf::Event e;
        SoundManager::update();
        if (onFrame) {
            onFrame(id, w);
        }
        while (w.pollEvent(e)) {
            if (e.type == sf::Event::Resized) {
                applyLetterboxView(w);
            }
            if (e.type == sf::Event::Closed) {
                return -1;
            }
            if (e.type == sf::Event::MouseMoved) {
                in.m = w.mapPixelToCoords({ e.mouseMove.x, e.mouseMove.y });
            }
            if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
                in.m = w.mapPixelToCoords({ e.mouseButton.x, e.mouseButton.y });
                in.click = true;
            }
            if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Right) {
                in.key = sf::Keyboard::Escape; // chuot phai = quay lai
            }
            if (e.type == sf::Event::KeyPressed) {
                in.key = e.key.code;
            }
            if (e.type == sf::Event::TextEntered) {
                in.typed.push_back(e.text.unicode);
            }
            if (in.click || in.key != -1) {
                break; // moi khung mot thao tac: hai cu bam lien khong nuot nhau
            }
        }
        w.clear();
        ui::begin(w);
        const int r = frame(in);
        w.display();
        in.click = false;
        in.key = -1;
        in.typed.clear();
        if (r) {
            SoundManager::playSoundEffect("assets/menu_click.ogg");
            return r;
        }
    }
    return -1;
}

static GameState back(int r) {
    return r < 0 ? GameState::Exiting : GameState::ShowingMenu;
}

GameState showMenu(sf::RenderWindow& w, const std::string& save) {
    const int r = scr::run(w, "menu", [&](In& i) { return scr::menu(w, i, save); });
    return r < 0 ? GameState::Exiting : GameState(r - 1);
}

GameState showShop(sf::RenderWindow& w) {
    return back(scr::run(w, "shop", [&](In& i) { return scr::shop(w, i); }));
}

GameState showBook(sf::RenderWindow& w, const cgame& g) {
    static int cur = 0;
    return back(scr::run(w, "book", [&](In& i) { return scr::book(w, i, g, cur); }));
}

GameState showSettingsScreen(sf::RenderWindow& w) {
    return back(scr::run(w, "settings", [&](In& i) { return scr::settings(w, i); }));
}

GameState showLeaderboardScreen(sf::RenderWindow& w, Leaderboard& l) {
    return back(scr::run(w, "scores", [&](In& i) { return scr::scores(w, i, l.getScores()); }));
}

GameState showAboutUsScreen(sf::RenderWindow& w) {
    return back(scr::run(w, "about", [&](In& i) { return scr::about(w, i); }));
}

std::string showNameInput(sf::RenderWindow& w, cgame& g) {
    sf::String name;
    scr::run(w, "name", [&](In& i) {
        g.render(w);
        return scr::askName(w, i, name, g.calculateScore());
    });
    while (!name.isEmpty() && name[name.getSize() - 1] == ' ') {
        name.erase(name.getSize() - 1);
    }
    const auto u = name.toUtf8();
    return name.isEmpty() ? "Người chơi" : std::string(u.begin(), u.end());
}

std::string showMapSelectionScreen(sf::RenderWindow& w, const std::vector<MapInfo>& m, const cgame& g, int& mode) {
    static scr::MapSel s;
    for (;;) {
        const int r = scr::run(w, "maps", [&](In& i) { return scr::maps(w, i, m, g, s); });
        if (r == 3) {
            if (showShop(w) == GameState::Exiting) {
                return "";
            }
            continue;
        }
        mode = s.mode;
        return r == 1 ? m[s.cur].id : "";
    }
}

// Hop chon phu len khung tran dang dung.
static int overlay(sf::RenderWindow& w, const char* id, const std::string& title,
                   const std::vector<std::string>& items) {
    sf::Texture snap;
    snap.create(w.getSize().x, w.getSize().y);
    snap.update(w);
    int cur = 0;
    return scr::run(w, id, [&](In& i) {
        const sf::View v = w.getView();
        w.setView(sf::View(sf::FloatRect(0, 0, (float)snap.getSize().x, (float)snap.getSize().y)));
        w.draw(sf::Sprite(snap));
        w.setView(v);
        return i.key == sf::Keyboard::Escape ? 99 : scr::list(w, i, title, items, cur);
    });
}

GameState showPauseMenu(sf::RenderWindow& w, int mode) {
    const int r = overlay(w, "pause", mode == CAMPAIGN ? "Tạm dừng" : MODE_NAME[mode] + std::string(": tạm dừng"),
                          { "Chơi tiếp", "Chơi lại màn này", "Thoát ra menu" });
    return r == 2 ? GameState::Restarting : r == 3 || r < 0 ? GameState::ConfirmExit : GameState::Playing;
}

GameState showConfirmExitScreen(sf::RenderWindow& w) {
    const int r = overlay(w, "confirm", "Rời trận?", { "Lưu rồi thoát", "Thoát, không lưu", "Ở lại" });
    return r == 1 ? GameState::ExitWithSave : r == 2 || r < 0 ? GameState::Exiting : GameState::Playing;
}

int showFinish(sf::RenderWindow& w, cgame& g, int shards) {
    int cur = 0;
    sf::Clock c;
    return scr::run(w, "finish", [&](In& i) {
        g.render(w);
        return scr::finish(w, i, g, shards, c.getElapsedTime().asSeconds(), cur);
    });
}
