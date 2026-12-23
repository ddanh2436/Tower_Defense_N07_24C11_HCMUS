#pragma once
// Bo ve giao dien kieu tuc thi: moi ham vua ve vua tra ve ket qua bam. Toa do canvas 1920x1080, chuoi UTF-8.
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// Thu tu khop voi assets/new/icons.png (tools/make_icons.py).
enum Icon {
    I_BELL,
    I_METEOR,
    I_SHARD,
    I_SHIELD,
    I_WING,
    I_HEAL,
    I_MUTE,
    I_HEART,
    I_COIN,
    I_SKULL,
    I_CLOCK,
    I_TARGET,
    I_PLAY,
    I_BOOK,
    I_ANVIL,
    I_MOON,
    I_FOG,
    I_STORM,
    I_CART,
    I_STAR,
    I_STAR0,
    I_LOCK,
    I_SNOW,
    I_ARROW,
    I_PAUSE,
    I_FF,
    I_DAGGER,
    I_INFINITY,
    I_UP,
    I_BOLT,
    I_PIERCE,
    I_BLAST,
    I_ROOT,
    I_NOTE,
    I_CROWN,
    I_TUNNEL,
    I_JAM,
    I_ECHO,
    I_MINE,
    I_GEAR,
    I_HUM,
    I_MUD,
    I_LAVA,
    I_NONE = -1
};

namespace ui {
    using RT = sf::RenderTarget;
    const sf::Color INK(12, 15, 42), NAVY(24, 28, 58), NAVY2(38, 45, 86), GOLD(222, 159, 71), CREAM(254, 225, 184),
        WHITE(241, 246, 240), DIM(154, 166, 200), RED(240, 92, 84), GREEN(166, 206, 90), CYAN(164, 226, 244),
        YELLOW(253, 209, 121);

    enum Align { L, M, R };

    struct In {
        sf::Vector2f m{ -1, -1 };
        bool click = false;
        int key = -1;
        std::vector<sf::Uint32> typed;
    };

    sf::Font& font();
    void begin(const sf::RenderTarget& t); // chinh do net chu theo ti le cua so
    float width(const std::string& s, int size);
    // yMid = giua chu hoa; tra ve be ngang.
    float text(RT& t, const std::string& s, float x, float yMid, int size, sf::Color c = WHITE, Align a = L,
               bool shadow = true, float outline = 0);
    std::vector<std::string> wrap(const std::string& s, int size, float maxW);
    // Doan van tu xuong dong; tra ve y ket thuc.
    float para(RT& t, const std::string& s, float x, float y, int size, float maxW, sf::Color c, Align a = L);
    void rect(RT& t, sf::FloatRect r, sf::Color c);
    void panel(RT& t, sf::FloatRect r, sf::Color fill = NAVY, sf::Color edge = GOLD);
    void icon(RT& t, int i, float cx, float cy, float scale = 2, sf::Color c = sf::Color::White);
    void bar(RT& t, sf::FloatRect r, float k, sf::Color c);

    enum Style { NORMAL, PRIMARY, DANGER, GHOST };

    // nut chu nhat goc khia: chu luon tu canh giua, tu rut co neu qua dai
    bool button(RT& t, const In& in, sf::FloatRect r, const std::string& label, int ic = I_NONE, Style st = NORMAL,
                bool on = true, bool selected = false, int size = 40);
    sf::Texture& tex(const std::string& path, bool smooth = false);
    void sprite(RT& t, const std::string& path, sf::IntRect src, float cx, float cy, float scale,
                sf::Color c = sf::Color::White, float rot = 0);
    std::string fmt(const char* f, int v);
    // Kiem giao dien (chi harness bat): ghi lai khung, nut va chu cua mot khung ve, roi soi loi.
    void hot(sf::FloatRect r); // vung bam ve tay, khong qua button()
    void modal();              // lop phu che het phan ve truoc do

    struct Audit {
        bool on = false;

        struct Lab {
            std::string s;
            sf::FloatRect r, box;
            int size;
            bool boxed, cross; // cross = nam vat qua mep mot khung da ve
        };

        std::vector<sf::FloatRect> boxes, hots;
        std::vector<Lab> labs;
    };

    extern Audit audit;
    std::vector<std::string> auditReport();
} // namespace ui
