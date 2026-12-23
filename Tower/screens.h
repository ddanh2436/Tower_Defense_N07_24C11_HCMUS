#pragma once
// Cac man ngoai tran. Moi man la mot ham ve mot khung va tra ve ma hanh dong (0 = o lai), nen harness goi thang de chup
// va bam thu.
#include <functional>
#include "ui.h"
#include "Menu.h"
class cgame;

namespace scr {
    struct MapSel {
        int cur = 0;
        int mode = 0; // enum Mode
    };

    // GameState + 1; save = mo ta ban luu, rong = khong co.
    int menu(ui::RT& t, const ui::In& in, const std::string& save);
    // 1 = vao tran, 2 = quay lai, 3 = lo duc.
    int maps(ui::RT& t, const ui::In& in, const std::vector<MapInfo>& m, const cgame& g, MapSel& s);
    // Cac man chi co mot loi ra: 2 = quay lai.
    int shop(ui::RT& t, const ui::In& in);
    int book(ui::RT& t, const ui::In& in, const cgame& g, int& cur);
    int settings(ui::RT& t, const ui::In& in);
    int scores(ui::RT& t, const ui::In& in, const std::vector<ScoreEntry>& s);
    int about(ui::RT& t, const ui::In& in);
    // 1 = ghi.
    int askName(ui::RT& t, const ui::In& in, sf::String& name, long score);
    // Hop chon giua man, tra ve so thu tu + 1.
    int list(ui::RT& t, const ui::In& in, const std::string& title, const std::vector<std::string>& items, int& cur);
    // 1 = man ke, 2 = choi lai, 3 = menu, 4 = lo duc.
    int finish(ui::RT& t, const ui::In& in, const cgame& g, int shards, float time, int& cur);
    // Goi moi khung voi ten man dang chay. De trong khi choi that; harness gan vao de bom su kien qua hang doi cua so.
    extern std::function<void(const char* screen, sf::RenderWindow&)> onFrame;
    template <class F>
    int run(sf::RenderWindow& w, const char* id, F frame);
} // namespace scr
