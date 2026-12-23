#include "meta.h"
#include "ui.h"
#include <algorithm>
#include <fstream>
#include <sstream>
const char* const MODE_NAME[MODE_COUNT] = { "Chiến dịch", "Vô tận", "Thử thách" };
const int UP_COST[3] = { 20, 40, 70 };
const UpInfo UPS[UP_COUNT] = {
    { "Kho Vàng", "Vàng đầu màn +%d", I_COIN, { 0, 20, 40, 60 } },
    { "Tường Dày", "Mạng tối đa +%d", I_HEART, { 0, 1, 2, 3 } },
    { "Thợ Tháo Dỡ", "Bán trụ hoàn %d%% vốn", I_ANVIL, { 75, 80, 85, 90 } },
    { "Mũi Tẩm Bạc", "Sát thương vào lưng +%d%%", I_DAGGER, { 0, 10, 20, 30 } },
    { "Chuông Lớn", "Bán kính Hồi Chuông +%d%%", I_BELL, { 0, 10, 20, 30 } },
    { "Dư Âm", "Âm đầu màn +%d", I_CLOCK, { 0, 10, 20, 30 } },
    { "Lò Sao Băng", "Mưa Lửa hồi nhanh hơn %d giây", I_METEOR, { 0, 2, 4, 6 } },
    { "Tù Và", "Gọi đợt sớm: %d vàng mỗi giây", I_FF, { 4, 5, 6, 7 } },
};

Progress& progress() {
    static Progress p;
    return p;
}

int Progress::reward(const std::string& map, int s) {
    int old = stars.count(map) ? stars[map] : 0, got = old == 0 ? 20 : 8;
    if (s > old) {
        got += (s - old) * 10;
        stars[map] = s;
    }
    shards += got;
    save();
    return got;
}

int Progress::rewardHard(const std::string& map) {
    const int got = crowns.insert(map).second ? 40 : 12;
    shards += got;
    save();
    return got;
}

void Progress::load() {
    std::ifstream f(file);
    std::string line;
    while (std::getline(f, line)) {
        std::stringstream s(line);
        std::string k;
        s >> k;
        if (k == "shards") {
            s >> shards;
        }
        else if (k == "up") {
            for (int& l : up) {
                if (!(s >> l)) {
                    l = 0;
                }
                l = std::max(0, std::min(3, l));
            }
        }
        else if (k == "stars" || k == "best") {
            std::string m;
            int v;
            if (s >> m >> v) {
                (k == "stars" ? stars : best)[m] = v;
            }
        }
        else if (k == "crown") {
            std::string m;
            if (s >> m && m.size() == 5 && m.compare(0, 4, "MAP_") == 0 && m[4] >= '1' && m[4] <= '6') {
                crowns.insert(m);
            }
        }
        else if (k == "seen") {
            int v;
            while (s >> v) {
                seen.insert(v);
            }
        }
        else if (k == "reducefx") {
            s >> reduceFx;
        }
    }
    shards = std::max(0, shards);
}

void Progress::save() const {
    std::ofstream f(file);
    f << "shards " << shards << "\nup";
    for (int l : up) {
        f << ' ' << l;
    }
    for (auto& [m, v] : stars) {
        f << "\nstars " << m << ' ' << v;
    }
    for (auto& [m, v] : best) {
        f << "\nbest " << m << ' ' << v;
    }
    for (auto& m : crowns) {
        f << "\ncrown " << m;
    }
    f << "\nseen";
    for (int v : seen) {
        f << ' ' << v;
    }
    f << "\nreducefx " << reduceFx << '\n';
}
