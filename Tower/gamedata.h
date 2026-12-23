#pragma once
// Khuon tao so lieu tru va quai cho hinh trong assets/new, dung chung cho moi tep du lieu.
#include "cgame.h"

// Tru: assets/new/<art><cap>.png va _idle.png, khung 70x130.
TowerLevelData artTower(const std::string& art, int lv, int cost, float range, float rate, int dmg, float speed,
                        const char* shot, float muzzleY);
// Quai: assets/new/{U,D,S}_<art>_{Walk,Death}.png, 6 khung vuong canh frame.
EnemyType artFoe(const std::string& art, int frame, const char* name, int hp, float speed, int gold, int front, int back,
                 int lives, const char* tip);

struct FoeRow { // mot dong bang quai cua arms.cpp, wild.cpp
    const char* art;
    int frame; // canh khung; > 64 la trum
    const char* name;
    int hp;
    float speed;
    int gold, front, back, lives, kind;
    float lane;
    const char* counter;
    unsigned color;
    const char* tip;
};

EnemyType makeFoe(const FoeRow& r);
