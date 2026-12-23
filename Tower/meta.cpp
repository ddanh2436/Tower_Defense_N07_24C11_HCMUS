#include "meta.h"
#include "mapdata.h"
#include "SoundManager.h"
#include "ui.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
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
            if (int v; s >> v) {
                shards = std::max(0, std::min(9999999, v));
            }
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
            if (s >> m >> v && v >= 0 && v <= (k == "stars" ? 3 : 9999)) {
                (k == "stars" ? stars : best)[m] = v;
            }
        }
        else if (k == "crown") {
            std::string m;
            if (s >> m && mapIndex(m) >= 0) {
                crowns.insert(m);
            }
        }
        else if (k == "seen") {
            int v;
            while (s >> v) {
                seen.insert(v);
            }
        }
        else if (k == "reducefx" || k == "sound" || k == "music") {
            if (bool v; s >> v) { // dong hong thi giu mac dinh
                (k == "sound" ? soundOn : k == "music" ? musicOn : reduceFx) = v;
            }
        }
        else if (k == "volume") {
            if (int v; s >> v) {
                volume = std::max(0, std::min(100, v));
            }
        }
    }
}

void Progress::keepSound() {
    soundOn = SoundManager::getGlobalSoundState();
    musicOn = SoundManager::getGameMusicState();
    volume = int(SoundManager::getMasterVolumeSetting());
    save();
}

void Progress::applySound() const {
    if (SoundManager::getGlobalSoundState() != soundOn) {
        SoundManager::toggleGlobalSound();
    }
    if (SoundManager::getGameMusicState() != musicOn) {
        SoundManager::toggleGameMusic();
    }
    SoundManager::adjustMasterVolume(volume - SoundManager::getMasterVolumeSetting());
}

bool replaceFile(const std::string& tmp, const std::string& file, bool written) {
    std::error_code ec;
    if (written) {
        std::filesystem::rename(tmp, file, ec);
    }
    if (!written || ec) {
        std::cerr << "Khong ghi duoc: " << file << std::endl;
        std::filesystem::remove(tmp, ec);
        return false;
    }
    return true;
}

void Progress::save() const {
    if (file.empty()) {
        return;
    }
    const std::string tmp = file + ".tmp";
    std::ofstream f(tmp);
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
    f << "\nreducefx " << reduceFx << "\nsound " << soundOn << "\nmusic " << musicOn << "\nvolume " << volume
      << '\n';
    f.close();
    replaceFile(tmp, file, bool(f));
}
