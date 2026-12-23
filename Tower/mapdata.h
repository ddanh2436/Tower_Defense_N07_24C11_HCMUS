#pragma once
// Bang so lieu cua tung ban do. Them ban do moi = them mot dong o day, mot dong trong data/maps_index.txt va tep
// data/mapN.txt; khong noi nao khac so sanh chuoi "MAP_x".
#include <SFML/System/Vector2.hpp>
#include <string>
#include <utility>
#include <vector>

using WaveDef = std::vector<std::pair<int, int>>; // (loai quai, so luong)

// Chi so quai trong bang quai; 0..13 la quai vuong quoc (gamedata.cpp). Duoc ghi vao tep luu: chi them vao cuoi.
namespace foe {
    enum { TROOPER = 14, DRONE, TANK, APC, JAMMER, FORTRESS, MOTHERSHIP, // Doan May Cam (arms.cpp)
           CROC, LEECH, LEECHLET, TOAD, LIZARD, CRAB, TURTLE,            // quai hoang da (wild.cpp)
           COUNT };
}

enum Kit { KIT_ROYAL, KIT_ARMS }; // bo 5 tru: vuong quoc / khi tai

struct MapDef {
    const char* id;
    float hp, hard; // he so mau quai: Chien dich, nhan them o Thu thach
    int gold, waves;
    int guest = -1;     // quai moi chen vao dot ngau nhien (map khong co script)
    int lateGuest = -1; // chen them tu dot 7
    int kit = KIT_ROYAL;
    int page = 0;     // trang ban do o man chon map: 0 Vuong Quoc, 1 Ngoai Bien Ai
    sf::Vector2f pin; // vi tri tren anh ban do (trang 0)
    const char* thumb;
    const char* desc;
    std::vector<WaveDef> script; // rong = dot ngau nhien kieu cu
    // Luat rieng cua map, hien o man chon map va the mo man.
    int ruleIcon = -1;
    const char* rule = nullptr;
    const char* ruleTip = nullptr;
};

const std::vector<MapDef>& mapDefs();
int mapIndex(const std::string& id);         // -1 neu khong co trong bang
const MapDef& mapDef(const std::string& id); // map la thi dung so lieu map dau
