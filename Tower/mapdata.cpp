#include "mapdata.h"
#include "ui.h"

// clang-format off: bang so lieu, giu cot
const std::vector<MapDef>& mapDefs() {
    static const std::vector<MapDef> v = {
        { "MAP_1", 1.4f, 1.18f, 260, 8, -1, -1, KIT_ROYAL, 0, { 232, 300 }, "assets/new/thumb_map1.png",
          "Ngoại ô yên ả, đường gấp khúc ngắn. Hợp để học cách bắn vào lưng.", {} },
        { "MAP_2", 2.f, 1.75f, 260, 8, 8, -1, KIT_ROYAL, 0, { 336, 520 }, "assets/new/thumb_map2.png",
          "Phố lên đèn lúc hoàng hôn, đường dài nhất chiến dịch. Lính Khiên lần đầu xuất hiện.", {} },
        // Dong Que: hai dot cuoi them Chuot Cong, de suc ep nam o ca dam chu khong don het vao trum.
        { "MAP_3", 2.2f, 1.12f, 260, 8, 9, 6, KIT_ROYAL, 0, { 214, 860 }, "assets/new/thumb_map3.png",
          "Mưa trên ruộng bậc thang, đường bùn đổ dốc. Coi chừng Ốc Thạch.", {} },
        { "MAP_4", .84f, 1.07f, 400, 10, 10, -1, KIT_ROYAL, 0, { 900, 760 }, "assets/new/thumb_map4.png",
          "Vườn dinh thự đêm trăng. Hai nhánh đường, mũi tên báo trước nhánh của đợt kế.", {} },
        { "MAP_5", 2.f, 1.22f, 320, 10, -1, -1, KIT_ROYAL, 0, { 700, 420 }, "assets/new/thumb_mist.png",
          "Rừng thu trong sương đêm. Dơi Nến bay thẳng qua đầu Pháo.",
          { { { 0, 8 } },
            { { 8, 3 }, { 0, 6 } },
            { { 10, 8 }, { 0, 4 } },
            { { 9, 3 }, { 8, 6 } },
            { { 1, 8 }, { 9, 5 } },
            { { 8, 5 }, { 11, 2 }, { 0, 6 } },
            { { 12, 6 }, { 10, 8 } },
            { { 9, 5 }, { 11, 3 }, { 12, 5 } },
            { { 8, 8 }, { 10, 6 }, { 11, 3 }, { 5, 2 } },
            { { 8, 6 }, { 11, 2 }, { 12, 4 }, { 13, 1 } } } },
        { "MAP_6", 2.64f, 1.28f, 320, 10, -1, -1, KIT_ROYAL, 0, { 1130, 230 }, "assets/new/thumb_snow.png",
          "Đường tự cắt nhau trong tuyết. Gõ chuông đúng chỗ thì trúng cả hai lần.",
          { { { 1, 8 } },
            { { 8, 4 }, { 3, 6 } },
            { { 10, 7 }, { 2, 3 } },
            { { 9, 5 }, { 4, 4 } },
            { { 8, 6 }, { 11, 2 }, { 1, 6 } },
            { { 5, 5 }, { 12, 5 } },
            { { 1, 14 }, { 10, 8 }, { 11, 2 } },
            { { 8, 7 }, { 3, 12 }, { 4, 4 } },
            { { 5, 4 }, { 1, 12 }, { 12, 6 }, { 11, 3 } },
            { { 8, 6 }, { 3, 10 }, { 13, 1 }, { 11, 2 } } } },

        // ---- ngoai bien ai: Doan May Cam (7, 8), dam lay va nui lua (9, 10)
        { "MAP_7", 2.16f, 1.3f, 360, 10, -1, -1, KIT_ARMS, 1, {}, "assets/new/thumb_outpost.png",
          "Hoang mạc nắng cháy. Đoàn Máy Câm theo quốc lộ chui qua hầm.",
          { { { foe::TROOPER, 8 } },
            { { foe::TROOPER, 7 }, { foe::DRONE, 4 } },
            { { foe::APC, 3 }, { foe::TROOPER, 6 } },
            { { foe::TANK, 2 }, { foe::TROOPER, 8 } },
            { { foe::DRONE, 9 }, { foe::APC, 3 } },
            { { foe::TANK, 3 }, { foe::JAMMER, 1 }, { foe::TROOPER, 8 } },
            { { foe::APC, 5 }, { foe::DRONE, 7 }, { foe::JAMMER, 1 } },
            { { foe::TANK, 5 }, { foe::TROOPER, 12 } },
            { { foe::APC, 4 }, { foe::TANK, 3 }, { foe::JAMMER, 2 }, { foe::DRONE, 6 } },
            { { foe::TANK, 3 }, { foe::JAMMER, 2 }, { foe::TROOPER, 8 }, { foe::FORTRESS, 1 } } },
          I_TUNNEL, "Hầm bê tông",
          "Máy đi trong hầm thì không trụ nào bắn trúng. Chuông vẫn vang vào hầm và lôi chúng quay ngược ra." },
        { "MAP_8", 1.18f, 1.25f, 380, 10, -1, -1, KIT_ARMS, 1, {}, "assets/new/thumb_port.png",
          "Cảng container nửa đêm. Xe đi vòng, máy bay thì bay thẳng.",
          { { { foe::TROOPER, 8 } },
            { { foe::DRONE, 8 }, { foe::TROOPER, 4 } },
            { { foe::APC, 4 }, { foe::DRONE, 5 } },
            { { foe::TANK, 3 }, { foe::JAMMER, 1 }, { foe::TROOPER, 6 } },
            { { foe::DRONE, 14 }, { foe::APC, 3 } },
            { { foe::TANK, 4 }, { foe::JAMMER, 2 }, { foe::DRONE, 6 } },
            { { foe::APC, 6 }, { foe::TROOPER, 10 }, { foe::JAMMER, 1 } },
            { { foe::DRONE, 14 }, { foe::TANK, 4 } },
            { { foe::TANK, 5 }, { foe::APC, 5 }, { foe::JAMMER, 2 }, { foe::DRONE, 6 } },
            { { foe::TANK, 4 }, { foe::JAMMER, 2 }, { foe::DRONE, 8 }, { foe::MOTHERSHIP, 1 } } },
          I_WING, "Đường bay riêng",
          "Quái bay không theo đường bộ mà bay thẳng theo mũi tên xanh lơ. Chừa Bệ Tên Lửa cho hướng đó." },
        { "MAP_9", 1.4f, 1.72f, 340, 10, -1, -1, KIT_ROYAL, 1, {}, "assets/new/thumb_swamp.png",
          "Ba khúc đường chìm trong bùn. Cá Sấu lặn mất dưới đó.",
          { { { 0, 8 } },
            { { foe::LEECH, 5 }, { 3, 4 } },
            { { foe::CROC, 3 }, { 0, 6 } },
            { { 10, 6 }, { foe::LEECH, 6 } },
            { { foe::CROC, 5 }, { 9, 2 } },
            { { 3, 12 }, { 11, 2 }, { foe::LEECH, 4 } },
            { { foe::CROC, 6 }, { 2, 6 } },
            { { foe::LEECH, 8 }, { 8, 5 }, { 11, 2 } },
            { { foe::CROC, 7 }, { 5, 3 }, { 10, 8 } },
            { { foe::CROC, 5 }, { foe::LEECH, 6 }, { foe::TOAD, 1 }, { 11, 2 } } },
          I_MUD, "Vũng lún",
          "Quái lội bùn đi chậm lại, bị chuông đẩy lùi thì mắc kẹt tại chỗ. Cá Sấu lặn dưới bùn không trụ nào bắn trúng, "
          "gõ chuông là nó phải nổi lên." },
        { "MAP_10", 2.34f, 1.5f, 340, 10, -1, -1, KIT_ROYAL, 1, {}, "assets/new/thumb_volcano.png",
          "Sườn núi phủ tro. Ba khúc đường nứt toác, lộ khe dung nham.",
          { { { 0, 8 } },
            { { foe::LIZARD, 5 }, { 0, 4 } },
            { { foe::CRAB, 3 }, { 2, 3 } },
            { { foe::LIZARD, 7 }, { 10, 5 } },
            { { foe::CRAB, 4 }, { 8, 5 } },
            { { 6, 8 }, { foe::LIZARD, 8 } },
            { { foe::CRAB, 5 }, { 12, 4 }, { 10, 5 } },
            { { 5, 4 }, { foe::LIZARD, 8 }, { 11, 3 } },
            { { foe::CRAB, 7 }, { 6, 10 }, { 8, 6 } },
            { { foe::LIZARD, 8 }, { foe::CRAB, 4 }, { foe::TURTLE, 1 }, { 11, 2 } } },
          I_LAVA, "Khe dung nham",
          "Cứ 16 giây khe sáng dần lên rồi phun 3 giây, đốt mọi con đang đứng trong đó. Mưa Lửa rơi trúng khe thì khe phun "
          "ngay. Trụ đặt sát khe không hề hấn gì." },
    };
    return v;
}
// clang-format on

int mapIndex(const std::string& id) {
    const auto& v = mapDefs();
    for (size_t i = 0; i < v.size(); ++i) {
        if (id == v[i].id) {
            return (int)i;
        }
    }
    return -1;
}

const MapDef& mapDef(const std::string& id) {
    return mapDefs()[std::max(0, mapIndex(id))];
}
