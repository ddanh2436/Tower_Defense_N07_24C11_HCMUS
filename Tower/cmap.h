#ifndef CMAP_H
#define CMAP_H

#include "cpoint.h"
#include "TextureManager.h"
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>

const int MAP_TILE_SIZE_FROM_MAP1 = 60;
const int MAP_WIDTH_TILES_FROM_MAP1 = 32;
const int MAP_HEIGHT_TILES_FROM_MAP1 = 18;

extern int CURRENT_TILE_SIZE;


enum class PositionContext {
    TowerPlacement,
    EnemyPath
};

enum class TileType {
    GRASS,  
    PATH,   
    START,  
    END,    
    EMPTY   
};



struct Decoration {
    sf::Sprite sprite;
    int row, col;

    Decoration(const sf::Texture& texture, int r, int c, float scale) : row(r), col(c) {
        sprite.setTexture(texture);
        sprite.setScale(scale, scale);
        sprite.setPosition(static_cast<float>(c * CURRENT_TILE_SIZE), static_cast<float>(r * CURRENT_TILE_SIZE));
    }
};

struct Bush : public Decoration { using Decoration::Decoration; };
struct Grass : public Decoration { using Decoration::Decoration; };
struct Log : public Decoration { using Decoration::Decoration; };
struct Fence : public Decoration { using Decoration::Decoration; };
struct GrassOverlay : public Decoration { using Decoration::Decoration; };
struct Stone : public Decoration { using Decoration::Decoration; };
struct Tree : public Decoration { using Decoration::Decoration; };
struct Flower : public Decoration { using Decoration::Decoration; };
struct Shadow : public Decoration { using Decoration::Decoration; };
struct Pointer : public Decoration { using Decoration::Decoration; };
struct Lamp : public Decoration { using Decoration::Decoration; };
struct Dirt : public Decoration { using Decoration::Decoration; };
struct Camp : public Decoration { using Decoration::Decoration; };
struct Box : public Decoration { using Decoration::Decoration; };
struct PlaceForTower : public Decoration { using Decoration::Decoration; };
struct Tent : public Decoration { using Decoration::Decoration; };
struct Decor : public Decoration { using Decoration::Decoration; };
struct House : public Decoration { using Decoration::Decoration; };

struct MapTile {
    sf::Sprite sprite;
    TileType type;
    bool textureSpecificallyLoaded;
    int originalMapDataValue;

    MapTile() : type(TileType::EMPTY), textureSpecificallyLoaded(false), originalMapDataValue(-1) {}
};


class cmap {
private:
    std::string _bgPath;
    std::vector<sf::Vector2f> _waypoints;
    std::vector<std::vector<MapTile>> _grid;

    std::vector<Bush> _bushes;
    std::vector<Grass> _grasses;
    std::vector<Tree> _trees;
    std::vector<Shadow> _shadows;
    std::vector<Camp> _camps;
    std::vector<Stone> _stones;
    std::vector<Lamp> _lamps;
    std::vector<Pointer> _pointers;
    std::vector<Box> _boxes;
    std::vector<Flower> _flowers;
    std::vector<Dirt> _dirts;
    std::vector<PlaceForTower> _placesForTowers;
    std::vector<Log> _logs;
    std::vector<GrassOverlay> _grassesOverlay;
    std::vector<Fence> _fences;
    std::vector<Tent> _tents;
    std::vector<House> _houses;
    std::vector<Decor> _decors;
    std::vector<std::vector<int>> _mapData;

    // Cung kho voi TextureManager: vao map lan sau khong doc dia va day len GPU lai.
    sf::Texture& _grassTexture = TextureManager::getTexture("assets/FieldsTile_38.jpg");
    sf::Texture& _pathDefaultTexture = TextureManager::getTexture("assets/FieldsTile_01.jpg");
    sf::Texture& _pathStyle2_Texture = TextureManager::getTexture("assets/FieldsTile_02.png");
    sf::Texture& _pathStyle3_Texture = TextureManager::getTexture("assets/FieldsTile_03.png");
    sf::Texture& _pathStyle5_Texture = TextureManager::getTexture("assets/FieldsTile_05.png");
    sf::Texture& _pathStyle6_Texture = TextureManager::getTexture("assets/FieldsTile_06.png");
    sf::Texture& _pathStyle8_Texture = TextureManager::getTexture("assets/FieldsTile_08.png");
    sf::Texture& _pathStyle13_Texture = TextureManager::getTexture("assets/FieldsTile_13.png");
    sf::Texture& _pathStyle16_Texture = TextureManager::getTexture("assets/FieldsTile_16.png");
    sf::Texture& _pathStyle17_Texture = TextureManager::getTexture("assets/FieldsTile_17.png");
    sf::Texture& _pathStyle20_Texture = TextureManager::getTexture("assets/FieldsTile_20.png");
    sf::Texture& _pathStyle21_Texture = TextureManager::getTexture("assets/FieldsTile_21.png");
    sf::Texture& _pathStyle22_Texture = TextureManager::getTexture("assets/FieldsTile_22.png");
    sf::Texture& _pathStyle24_Texture = TextureManager::getTexture("assets/FieldsTile_24.png");
    sf::Texture& _pathStyle28_Texture = TextureManager::getTexture("assets/FieldsTile_28.png");
    sf::Texture& _pathStyle29_Texture = TextureManager::getTexture("assets/FieldsTile_29.png");
    sf::Texture& _pathStyle50_Texture = TextureManager::getTexture("assets/FieldsTile_50.png");
    sf::Texture& _pathStyle56_Texture = TextureManager::getTexture("assets/FieldsTile_56.png");
    sf::Texture& _pathStyle60_Texture = TextureManager::getTexture("assets/FieldsTile_60.png");
    sf::Texture& _bush_Texture = TextureManager::getTexture("assets/Bush_10.png");
    sf::Texture& _grass_Texture = TextureManager::getTexture("assets/GrassOverlay_1.png");
    sf::Texture& _bush1_Texture = TextureManager::getTexture("assets/BushOverlay_1.png");
    sf::Texture& _bush3_Texture = TextureManager::getTexture("assets/BushOverlay_3.png");
    sf::Texture& _bush4_Texture = TextureManager::getTexture("assets/BushOverlay_4.png");
    sf::Texture& _bush5_Texture = TextureManager::getTexture("assets/BushOverlay_5.png");
    sf::Texture& _grass1_Texture = TextureManager::getTexture("assets/GrassOverlay_1.png");
    sf::Texture& _tree1_Texture = TextureManager::getTexture("assets/Tree1.png");
    sf::Texture& _tree2_Texture = TextureManager::getTexture("assets/Tree2.png");
    sf::Texture& _shadow6_Texture = TextureManager::getTexture("assets/ShadowOverlay_6.png");
    sf::Texture& _lamp1_Texture = TextureManager::getTexture("assets/Lamp1.png");
    sf::Texture& _lamp2_Texture = TextureManager::getTexture("assets/Lamp2.png");
    sf::Texture& _lamp3_Texture = TextureManager::getTexture("assets/Lamp3.png");
    sf::Texture& _lamp4_Texture = TextureManager::getTexture("assets/Lamp4.png");
    sf::Texture& _lamp5_Texture = TextureManager::getTexture("assets/Lamp5.png");
    sf::Texture& _lamp6_Texture = TextureManager::getTexture("assets/Lamp6.png");
    sf::Texture& _log1_Texture = TextureManager::getTexture("assets/Log1.png");
    sf::Texture& _log2_Texture = TextureManager::getTexture("assets/Log2.png");
    sf::Texture& _log3_Texture = TextureManager::getTexture("assets/Log3.png");
    sf::Texture& _log4_Texture = TextureManager::getTexture("assets/Log4.png");
    sf::Texture& _placeForTower1_Texture = TextureManager::getTexture("assets/StoneOverlay_8.png");
    sf::Texture& _stone1_Texture = TextureManager::getTexture("assets/StoneOverlay_1.png");
    sf::Texture& _stone7_Texture = TextureManager::getTexture("assets/StoneOverlay_7.png");
    sf::Texture& _stone9_Texture = TextureManager::getTexture("assets/StoneOverlay_9.png");
    sf::Texture& _stone12_Texture = TextureManager::getTexture("assets/StoneOverlay_12.png");
    sf::Texture& _stone15_Texture = TextureManager::getTexture("assets/StoneOverlay_15.png");
    sf::Texture& _camp1_Texture = TextureManager::getTexture("assets/CampOverlay_1.png");
    sf::Texture& _camp2_Texture = TextureManager::getTexture("assets/CampOverlay_2.png");
    sf::Texture& _camp4_Texture = TextureManager::getTexture("assets/CampOverlay_4.png");
    sf::Texture& _camp5_Texture = TextureManager::getTexture("assets/CampOverlay_5.png");
    sf::Texture& _camp6_Texture = TextureManager::getTexture("assets/CampOverlay_6.png");
    sf::Texture& _flower1_Texture = TextureManager::getTexture("assets/FlowerOverlay_1.png");
    sf::Texture& _flower4_Texture = TextureManager::getTexture("assets/FlowerOverlay_4.png");
    sf::Texture& _flower5_Texture = TextureManager::getTexture("assets/FlowerOverlay_5.png");
    sf::Texture& _flower8_Texture = TextureManager::getTexture("assets/FlowerOverlay_8.png");
    sf::Texture& _flower10_Texture = TextureManager::getTexture("assets/FlowerOverlay_10.png");
    sf::Texture& _grassOverlay1_Texture = TextureManager::getTexture("assets/GrassOverlay_1.png");
    sf::Texture& _grassOverlay2_Texture = TextureManager::getTexture("assets/GrassOverlay_2.png");
    sf::Texture& _grassOverlay3_Texture = TextureManager::getTexture("assets/GrassOverlay_3.png");
    sf::Texture& _grassOverlay4_Texture = TextureManager::getTexture("assets/GrassOverlay_4.png");
    sf::Texture& _grassOverlay5_Texture = TextureManager::getTexture("assets/GrassOverlay_5.png");
    sf::Texture& _fence1_Texture = TextureManager::getTexture("assets/FenceOverlay_1.png");
    sf::Texture& _fence3_Texture = TextureManager::getTexture("assets/FenceOverlay_3.png");
    sf::Texture& _fence5_Texture = TextureManager::getTexture("assets/FenceOverlay_5.png");
    sf::Texture& _fence6_Texture = TextureManager::getTexture("assets/FenceOverlay_6.png");
    sf::Texture& _fence7_Texture = TextureManager::getTexture("assets/FenceOverlay_7.png");
    sf::Texture& _fence9_Texture = TextureManager::getTexture("assets/FenceOverlay_9.png");
    sf::Texture& _fence10_Texture = TextureManager::getTexture("assets/FenceOverlay_10.png");
    sf::Texture& _pointer1_Texture = TextureManager::getTexture("assets/PointerOverlay_1.png");
    sf::Texture& _pointer4_Texture = TextureManager::getTexture("assets/PointerOverlay_4.png");
    sf::Texture& _pointer5_Texture = TextureManager::getTexture("assets/PointerOverlay_5.png");
    sf::Texture& _dirt2_Texture = TextureManager::getTexture("assets/Dirt2.png");
    sf::Texture& _dirt6_Texture = TextureManager::getTexture("assets/Dirt6.png");
    sf::Texture& _box1_Texture = TextureManager::getTexture("assets/Box1.png");
    sf::Texture& _box3_Texture = TextureManager::getTexture("assets/Box3.png");
    sf::Texture& _tent1_Texture = TextureManager::getTexture("assets/Tent1.png");
    sf::Texture& _tent2_Texture = TextureManager::getTexture("assets/Tent2.png");
    sf::Texture& _tent3_Texture = TextureManager::getTexture("assets/Tent3.png");
    sf::Texture& _tent4_Texture = TextureManager::getTexture("assets/Tent4.png");
    sf::Texture& _house1_Texture = TextureManager::getTexture("assets/House1.png");
    sf::Texture& _house2_Texture = TextureManager::getTexture("assets/House2.png");
    sf::Texture& _house3_Texture = TextureManager::getTexture("assets/House3.png");
    sf::Texture& _house4_Texture = TextureManager::getTexture("assets/House4.png");
    sf::Texture& _decor1_Texture = TextureManager::getTexture("assets/Decor1.png");
    sf::Texture& _decor2_Texture = TextureManager::getTexture("assets/Decor2.png");
    sf::Texture& _decor3_Texture = TextureManager::getTexture("assets/Decor3.png");
    sf::Texture& _decor4_Texture = TextureManager::getTexture("assets/Decor4.png");
    sf::Texture& _decor5_Texture = TextureManager::getTexture("assets/Decor5.png");
    sf::Texture& _decor6_Texture = TextureManager::getTexture("assets/Decor6.png");
    sf::Texture& _decor7_Texture = TextureManager::getTexture("assets/Decor7.png");
    sf::Texture& _decor8_Texture = TextureManager::getTexture("assets/Decor8.png");
    sf::Texture& _decor9_Texture = TextureManager::getTexture("assets/Decor9.png");
    sf::Texture& _decor10_Texture = TextureManager::getTexture("assets/Decor10.png");
    sf::Texture& _decor11_Texture = TextureManager::getTexture("assets/Decor11.png");
    sf::Texture& _decor12_Texture = TextureManager::getTexture("assets/Decor12.png");
    sf::Texture& _decor13_Texture = TextureManager::getTexture("assets/Decor13.png");
    sf::Texture& _decor14_Texture = TextureManager::getTexture("assets/Decor14.png");
    sf::Texture& _decor15_Texture = TextureManager::getTexture("assets/Decor15.png");
    sf::Texture& _decor16_Texture = TextureManager::getTexture("assets/Decor16.png");
    sf::Texture& _decor17_Texture = TextureManager::getTexture("assets/Decor17.png");
    sf::Texture& _mainCharacterHouse_Texture = TextureManager::getTexture("assets/MainCharacter_House.png");

    std::vector<cpoint> _enemyPath, _airPath;
    // One flag per tile, filled in once after the decorations are loaded.
    // isDecorated used to walk eighteen decoration vectors on every call, and
    // isBuildable calls it for every tile of the map each frame.
    std::vector<std::vector<char>> _decoratedMask;
    void buildDecorationMask();

    // --- Private Methods ---
    void initializeGridFromMapData();
    void assignTileTextures();
    void loadMapFromTxtFile(const std::string& filePath, const std::string& mapId);

    // Helper methods to add decorations
    void addBushAt(int row, int col);
    void addGrassAt(int row, int col);
    void addBush3At(int row, int col);
    void addBush4At(int row, int col);
    void addBush5At(int row, int col);
    void addGrass1At(int row, int col);
    void addShadow6AndTree1At(int row, int col);
    void addPlaceForTower1At(int row, int col);
    void addLog1At(int row, int col);
    void addLog2At(int row, int col);
    void addLog3At(int row, int col);
    void addLog4At(int row, int col);
    void addComboLogCampStoneFlowerGrassAt(int row, int col);
    void addCamp2At(int row, int col);
    void addCamp4At(int row, int col);
    void addCamp5At(int row, int col);
    void addCamp6At(int row, int col);
    void addComboBush1GrassFlowerAt(int row, int col);
    void addFence1At(int row, int col);
    void addFence3At(int row, int col);
    void addFence5At(int row, int col);
    void addFence6At(int row, int col);
    void addFence7At(int row, int col);
    void addFence9At(int row, int col);
    void addFence10At(int row, int col);
    void addPointer1At(int row, int col);
    void addPointer4At(int row, int col);
    void addPointer5At(int row, int col);
    void addLamp1At(int row, int col);
    void addLamp2At(int row, int col);
    void addLamp3At(int row, int col);
    void addLamp4At(int row, int col);
    void addLamp5At(int row, int col);
    void addLamp6At(int row, int col);
    void addDirt2At(int row, int col);
    void addDirt6At(int row, int col);
    void addComboFlowerGrassAt(int row, int col);
    void addBox1At(int row, int col);
    void addBox3At(int row, int col);
    void addStone7At(int row, int col);
    void addStone9At(int row, int col);
    void addStone12At(int row, int col);
    void addStone15At(int row, int col);
    void addTree2At(int row, int col);
    void addTent1At(int row, int col);
    void addTent2At(int row, int col);
    void addTent3At(int row, int col);
    void addTent4At(int row, int col);
    void addHouse1At(int row, int col);
    void addHouse2At(int row, int col);
    void addHouse3At(int row, int col);
    void addHouse4At(int row, int col);
    void addDecor1At(int row, int col);
    void addDecor2At(int row, int col);
    void addDecor3At(int row, int col);
    void addDecor4At(int row, int col);
    void addDecor5At(int row, int col);
    void addDecor6At(int row, int col);
    void addDecor7At(int row, int col);
    void addDecor8At(int row, int col);
    void addDecor9At(int row, int col);
    void addDecor10At(int row, int col);
    void addDecor11At(int row, int col);
    void addDecor12At(int row, int col);
    void addDecor13At(int row, int col);
    void addDecor14At(int row, int col);
    void addDecor15At(int row, int col);
    void addDecor16At(int row, int col);
    void addDecor17At(int row, int col);
	void addMainCharacterHouseAt(int row, int col);
public:
    cmap(const std::string& dataFilePath, const std::string& mapId);
    void calculateEnemyPath(const std::string& mapId);
    void render(sf::RenderTarget& window);

    // Map moi: mot anh nen ve san, diem re / den / mau troi doc tu tep du lieu.
    struct Lamp0 {
        sf::Vector2f p;
        float r;
        sf::Color c;
    };

    std::vector<Lamp0> lights;
    bool night = false;
    sf::Color ambient = sf::Color::White, fog = sf::Color::Transparent;
    sf::Color soil = sf::Color::Transparent; // mau quang dat duoi chan tru; trong suot = giu dat cam cua sprite
    std::string weather; // "rain", "leaves", "snow", "dust"; chu khac hoac thieu = troi quang

    // Doan duong dac biet (dong "zone tunnel|mud|lava <x> <y> <rong> <cao>", px); luat o wild.cpp.
    enum ZoneKind { TUNNEL, MUD, LAVA, ZONE_KINDS };

    struct Zone {
        int kind;
        sf::FloatRect r;
    };

    // Mang canh che len quai (dong "top <anh> <x> <y> <day>"): xep chung do sau voi quai va tru theo y = day.
    struct Top {
        std::string png;
        sf::Vector2f p;
        float y;
    };

    std::vector<Zone> zones;
    std::vector<Top> tops;

    // Loai vung tai p, -1 neu la duong thuong.
    int zoneAt(sf::Vector2f p) const {
        for (auto& z : zones) {
            if (z.r.contains(p)) {
                return z.kind;
            }
        }
        return -1;
    }

    // Tuyen cua quai bay (dong "airpoint"); map khong khai thi bay theo duong bo.
    bool hasAirPath() const { return !_airPath.empty(); }

    const std::vector<cpoint>& getAirPath() const { return _airPath.empty() ? getEnemyPath() : _airPath; }

    int branch = -1, forceBranch = -1; // nhanh re cua MAP_4, luu vao tep save
    TileType getTileType(int row, int col) const;
    bool isBuildable(int row, int col) const;
    cpoint getPixelPosition(float row, float col, PositionContext context = PositionContext::EnemyPath) const;
    sf::Vector2i getGridCoordinates(const sf::Vector2f& pixelPosition) const;
    const std::vector<cpoint>& getEnemyPath() const;
    cpoint getEnemyStartLocation() const;
    int getMapWidthTiles() const { return _grid.empty() ? 0 : static_cast<int>(_grid[0].size()); }
    int getMapHeightTiles() const { return static_cast<int>(_grid.size()); }
    bool isDecorated(int row, int col) const;
};

#endif // CMAP_H