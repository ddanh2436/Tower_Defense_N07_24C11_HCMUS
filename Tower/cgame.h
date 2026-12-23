#ifndef CGAME_H
#define CGAME_H
#include "cmap.h"
#include "cenemy.h"
#include "cbullet.h"
#include "cbasictower.h"
#include "fx.h"
#include "ui.h"
#include "meta.h"
#include <SFML/Graphics.hpp>
#include <memory>
#include <map>
#include <set>
#include <random>
#include <string>
#include <vector>

struct EnemyType {
    std::string name;
    float speed = 0;
    int health = 0;
    float scale = 1;
    int moneyValue = 0;
    int armour = 0;    // Flat damage soaked per hit (mat truoc).
    int livesCost = 1; // Lives lost if this one gets through.
    std::map<EnemyState, std::map<MovementDirection, std::string>> texturePaths;
    sf::Vector2i frameSize;
    int frameCount = 0;
    int stride = 0;
    int armourBack = -1; // -1 = nua giap truoc
    bool flying = false, bellProof = false;

    enum Kind {
        PLAIN, HEALER, GOLEM, SPLITTER, CARRIER, JAMMER, FORTRESS, MOTHERSHIP, // tu CARRIER: arms.cpp
        LURKER, SPAWNER, LAVAPROOF, CRUST, TURTLE                              // wild.cpp
    };

    int kind = PLAIN;
    std::string tip;     // mot cau cach khac
    std::string counter; // tru nen dung, hien o bang dot va goi y cuoi tran
    sf::Color color;     // mau manh vo khi chet
    bool boss = false;    // trum: ra cuoi dot, co thanh mau o bang dot
    bool machine = false; // may: khong nhun khi di, chet thi no
    sf::Color light = sf::Color(178, 176, 182, 190); // quang sang ban dem
    float lightR = 0;                                // 0 = theo co than
    float lane = 0;                                  // di lech tim duong bao nhieu px, con chan con le hai ben
    int child = 3;                                   // SPLITTER: tach ra hai con loai nay
    float childK = .5f;                              // he so mau cua con
};

struct TowerInfo {
    const char* id;
    const char* name;
    const char* role;
    int kit;
    bool air = true;            // ban duoc quai bay
    bool passive = false;       // khong nham ban
    const char* head = nullptr; // dau xoay ve rieng: <head><cap>.png
    sf::Color light = sf::Color(255, 190, 120, 160);
};

struct FloatingText {
    std::string s;
    sf::Vector2f p;
    sf::Color c;
    float t;
    int size;
    int icon;
    std::string base; // chu goc, chua kem "×5"
    int n = 1;        // so lan da gop
    int gold = 0;     // > 0: tien thuong, gop bang cach cong lai
    float w = 0;      // be ngang ca icon
    int rank = 1;     // het cho thi bac thap nhuong: 0 "giáp", "chặn"; 2 "lưng N" va nhan ra chieu, khong bao gio bo

    // Du cho cho dau chong ("ễ") o tren va net xuong ("g", "ạ") o duoi.
    sf::FloatRect box() const { return { p.x - w / 2, p.y - size * .65f, w, size * 1.12f }; }

    static constexpr float SPEED = 42; // bay len, px moi giay that

    float rise() const { return SPEED * t; }

    // Moi cho chu con di qua cho toi luc tat.
    sf::FloatRect path() const {
        const sf::FloatRect b = box();
        return { b.left, b.top - rise(), b.width, b.height + rise() };
    }
};

class cgame {
public:
    enum Event { EV_NONE = -1, EV_RED, EV_FOG, EV_STORM, EV_MARKET, EV_SILENT, EV_COUNT };

    struct EventInfo {
        const char* name;
        const char* good;
        const char* bad;
        int icon;
    };

    static const EventInfo EVENTS[EV_COUNT];
    static constexpr int HARD_LIVES = 5; // tran mang cua Thu thach, khong gi vuot duoc
    static constexpr float BELL_R = 220, HUM_R = 200, FIRE_R = 115;
    // Hoa am: moi loai tru khac dung gan (HARM_R) +30% sat thuong; tru cung loai dat dan 25%.
    static constexpr float HARM_R = 200, HARM_K = .3f, COST_STEP = .25f;

    cgame();
    ~cgame();
    void loadMap(const std::string& mapId, const std::string& dataFilePath);
    void resetGame();
    void handleInput(const sf::Event& event, sf::RenderWindow& window);
    void update(sf::Time deltaTime);
    void render(sf::RenderWindow& window);

    void setPaused(bool p) { _isPaused = p; }

    bool isPaused() const { return _isPaused; }

    bool isGameOver() const { return _isGameOver || _levelWon; }

    bool hasWon() const { return _levelWon; }

    const TowerLevelData* getTowerNextLevelData(const std::string& typeId, int currentLevel) const;
    sf::Texture& getTexture(const std::string& texturePath);

    int getLives() const { return _lives; }

    int getMaxLives() const { return _maxLives; }

    bool saveGame(const std::string& filename) const; // false neu tran da xong hoac khong ghi duoc
    void saveFailed() { deny("Không ghi được bản lưu", { 960, 540 }); }
    bool loadGame(const std::string& filename);       // can loadMap dung map truoc; false neu tep hong hoac het mang

    struct SaveInfo {
        std::string map;
        int wave = 0, lives = 0, mode = CAMPAIGN, fighting = 0;
    };

    static bool peekSave(const std::string& filename, SaveInfo& out);

    std::string getCurrentMapId() const { return _currentMapId; }

    // True if it consumed the request, so ESC only opens the pause menu when there is nothing to cancel.
    bool cancelPendingAction();

    bool isAbilityReady() const { return _fireCd <= 0; }

    int getEnemiesDefeated() const { return _enemiesDefeated; }

    sf::Time getLevelTime() const { return _levelTime; }

    int getWave() const { return _currentWave; }

    long calculateScore() const;

    void setMode(int m) { _mode = m; } // truoc loadMap: so mang tuy che do

    int mode() const { return _mode; }

    // 3 sao la khong de lot con nao: mua lai mang o Cho Rong khong tinh.
    int stars() const {
        return !_levelWon ? 0 : _leaks.empty() && _lives >= _maxLives ? 3 : _lives * 2 >= _maxLives ? 2 : 1;
    }

    std::string hint() const; // mot cau goi y cho man ket thuc, dua tren con da lot cong
    int settle();             // ket so mot lan khi het tran: cong manh dong, tra ve so vua nhan

    const std::vector<EnemyType>& enemyTypes() const { return _availableEnemyTypes; }

    // Tru goi vao day
    Fx fx;
    void zapChain(sf::Vector2f muzzle, sf::Vector2f towerPos, cenemy* first, int dmg, int jumps, int level);
    bool damageEnemy(cenemy& e, int dmg, const sf::Vector2f* from, bool ignoreArmour = false, float armourK = 1,
                     bool quiet = false);
    int towerCost(const std::string& type) const; // + COST_STEP gia goc cho moi tru cung loai dang co
    // So loai tru khac trong HARM_R; links nhan con gan nhat cua moi loai.
    int harmony(sf::Vector2f p, const std::string& type, std::vector<const cbasictower*>* links = nullptr) const;
    static const std::vector<TowerInfo>& towerTable();
    static const TowerInfo& towerInfo(const std::string& id);
    static std::vector<std::string> towerOrder(int kit = 0);

    static const char* towerName(const std::string& id) { return towerInfo(id).name; }

    static int unlockMapEnemies(const std::string& mapId, std::vector<int>& out);

    // ---- khi tai (arms.cpp)
    void lobShell(sf::Vector2f from, sf::Vector2f to, float seconds, int dmg, float r);
    int minesOf(int towerId) const;
    bool layMine(const cbasictower& t); // false neu het cho tren duong
    void refillMines();                 // tai ban luu: min khong nam trong tep, rai lai du
    void soundEvery(const char* path, float volume, float gap); // tieng ban lien thanh: khong chong len nhau
    float now() const { return _time; }

private:
    enum Cast { NONE, BELL, HUM, FIRE };

    cmap* _map = nullptr;
    std::string _currentMapId;
    std::vector<cenemy> _enemies;
    std::vector<std::unique_ptr<cbasictower>> _towers;
    std::vector<cbullet> _bullets;
    std::map<std::string, std::vector<TowerLevelData>> _towerBlueprints;
    std::vector<EnemyType> _availableEnemyTypes;
    std::vector<FloatingText> _floats;
    std::mt19937 _rng;

    struct Spawn {
        int type;
        float at;
        float hpK;
    };

    std::vector<Spawn> _pendingSpawns; // slime con, chen sau khi duyet xong

    struct Strike {
        sf::Vector2f p;
        float t;
    };

    std::vector<Strike> _strikes;

    struct Shell { // dan coi: bay cau vong toi mot diem tren dat
        sf::Vector2f from, to;
        float t, max, r;
        int dmg;
    };

    struct Mine {
        sf::Vector2f p, from;
        int owner;
        float t; // tuoi: duoi FLY dang bay tu tram ra, tu ARMED tro di moi no
    };

    struct Echo {
        sf::Vector2f p;
        float r, t;
    };

    std::vector<Shell> _shells;
    std::vector<Mine> _mines;
    std::vector<Echo> _echoes;
    std::map<std::string, float> _lastSound;
    int _kit = 0;
    int _lives = 0, _maxLives = 0, _money = 0, _currentWave = 0, _totalWaves = 0, _enemiesPerWave = 0,
        _enemiesSpawnedThisWave = 0, _enemiesDefeated = 0, _speedStep = 0, _currentWaveEnemyTypeIndex = -1,
        _mode = CAMPAIGN;
    std::vector<int> _spawnQueue, _pendingWaveQueue;
    int _pendingWaveNumber = -1;
    sf::Time _timeSinceLastSpawn, _spawnInterval, _intermissionTimer, _levelTime;
    bool _instructionsDismissed = false, _isGameOver = false, _levelWon = false, _waveInProgress = false,
         _inIntermission = false, _isPaused = false, _levelIsActive = false, _settled = false;
    float _am = 50, _fireCd = 0, _time = 0, _trailT = 0, _bolt = 0, _leakT = 0, _denyT = 0, _bannerT = 0, _clang = -1,
          _flashAt = -1, _goldShake = 0, _heartShake = 0, _goldBump = 0, _sellArm = 0;
    float _castShake[4] = {}, _castGlow[4] = {}; // nut ky nang: rung khi chua dung duoc, loe khi vua ra chieu
    std::string _deny;
    sf::Vector2f _denyP;
    std::map<int, int> _leaks;
    int _bellsUsed = 0;
    float _lavaT = 0; // chu ky khe dung nham, 0..LAVA_CYCLE (wild.cpp)
    std::set<std::string> _towerPaths;
    sf::RenderTexture _ground;
    bool _groundReady = false;
    int _event = EV_NONE;
    std::vector<int> _eventChoices;
    int _eventDoneWave = 0;
    std::string _placing;
    cbasictower* _selected = nullptr;
    int _toast = -1;
    float _toastT = 0;
    // HUD tuc thi: click roi vao HUD duoc xu ly o lan ve ke tiep
    ui::In _in;
    std::vector<sf::FloatRect> _hud;
    const sf::FloatRect SPELL[3] = { { 34, 946, 100, 100 }, { 144, 946, 100, 100 }, { 254, 946, 100, 100 } };
    sf::FloatRect _toastBox; // the quai moi, khong chan chuot nen khong nam trong _hud
    sf::FloatRect _zoneBox;  // o nhac luat dang hien; rong = dang an
    sf::RenderTexture _world, _light;
    bool _rtReady = false;

    void setupEnemyTypes();
    void setupTowerTypes();
    void setupNewTypes();
    void setupArms();
    void stepArms(float dt);
    void renderArms(sf::RenderTarget& t, bool ground);
    void overlayArms(sf::RenderTarget& t);
    void machineSkill(cenemy& e, float dt);
    void onMachineKilled(cenemy& e);
    bool jammed(const cenemy& e) const; // dung canh Xe Pha Song nen khong nghe chuong
    // ---- quai hoang da va vung dat (wild.cpp)
    void setupWild();
    bool stepLava(float dt);                          // true o nhip dot
    void kindleLava(sf::Vector2f p, float r);         // Mua Lua cham khe: phun ngay
    void zoneAndSkill(cenemy& e, float dt, bool burn); // ham, bun, dung nham va ky nang quai hoang da
    void renderZones(sf::RenderTarget& t);
    void hudZone(sf::RenderTarget& t); // re chuot vao vung: nhac lai luat
    void resetGameStats();
    void startNextWave();
    void requestNextWave();
    void spawnEnemy();
    std::vector<float> spawnGaps() const; // [k] = so giay cho truoc con thu k cua hang doi
    void addEnemy(int type, float hpK, float at);
    float hpScale(int wave) const;
    int fireDamage() const;
    static int wavesFor(const std::string& map, int mode);
    int totalWavesForCurrentMap() const;
    std::vector<int> makeWaveComposition(int waveNumber);
    void ensurePendingWave();
    void buildWaveComposition();

    int callBonus() const {
        const int perSec = progress().val(UP_EARLY) * (_mode == HARD ? 2 : 1);
        return _inIntermission ? int(_intermissionTimer.asSeconds()) * perSec : 0;
    }

    void capLives(); // giu so mang trong tran cua che do

    void step(float dt);
    void stormStrike();
    void finishWave();
    void handleKey(sf::Keyboard::Key k);
    void handleClick();
    bool loadTower(std::istream& s);
    bool loadEnemy(std::istream& s);
    void refreshHarmony();
    std::vector<std::pair<int, int>> waveSummary() const;
    float gateDanger() const;
    void updateEnemies(float dt);
    void updateBullets(sf::Time dt);
    void retarget(cbullet& b); // ten lua mat muc tieu thi doi con gan nhat
    void handleCollisions();
    void cleanupInactiveObjects();
    void applySplashDamage(const sf::Vector2f& center, float radius, int damage, int skipId, bool ignoreArmour,
                           bool hitsAir);
    void onEnemyKilled(cenemy& enemy);
    void castAt(Cast c, sf::Vector2f p);
    // Bam la dung ngay: tai con tro neu vong do trung muc tieu, khong thi tu nham cho dong nhat.
    void quickCast(Cast c, bool atCursor);
    bool castReady(Cast c) const;
    float castRadius(Cast c) const;
    float castWorth(Cast c, sf::Vector2f p, int* n = nullptr) const; // 0 = dung o day thi phi
    bool castSpot(Cast c, bool atCursor, sf::Vector2f& p) const;
    bool overHud(sf::Vector2f p) const;
    void ringBell(sf::Vector2f p, float r, bool tell);
    void gainAm(float v);
    void offerEvent();
    void chooseEvent(int which); // -1 = bo qua
    bool tryBuild(const std::string& type, sf::Vector2i cell);
    void selectTowerToBuild(const std::string& typeId);
    bool canBuildAt(sf::Vector2i cell) const;
    void upgradeSelected();
    void sellSelected();
    void cycleSpeed();
    void say(sf::Vector2f p, const std::string& s, sf::Color c, int size = 32, int icon = -1, int gold = 0);
    void flashScreen(sf::Color c); // chop ca man: toi da 2,5 lan moi giay that

    void deny(const std::string& s) { deny(s, _in.m.x < 0 ? sf::Vector2f(960, 836) : _in.m + sf::Vector2f(0, -96)); }

    void deny(const std::string& s, sf::Vector2f p) {
        _deny = s;
        _denyP = p;
        _denyT = 1.6f;
    }

    void lackGold(int cost);
    // ve
    void renderWorld();
    void renderPath(sf::RenderTarget& t);
    void renderLight();
    void renderFog();
    void renderOverlay(sf::RenderTarget& t);
    void overlayMarks(sf::RenderTarget& t);
    void overlayGate(sf::RenderTarget& t);
    void overlayPlacing(sf::RenderTarget& t);
    void overlayCast(sf::RenderTarget& t, Cast c);
    void dashedCircle(sf::RenderTarget& t, sf::Vector2f c, float r, sf::Color col);
    int harmonyLinks(sf::RenderTarget& t, sf::Vector2f p, const std::string& type);
    void renderHud(sf::RenderWindow& w);
    void hudBanner(sf::RenderTarget& t);
    void hudDeny(sf::RenderTarget& t);
    void hudStats(sf::RenderTarget& t);
    void hudSpeed(sf::RenderTarget& t);
    void hudWave(sf::RenderTarget& t);
    void hudWaveTip(sf::RenderTarget& t, const EnemyType& e, int wave, float centre);
    void hudSpells(sf::RenderTarget& t);
    void hudTowerBar(sf::RenderTarget& t);
    void hudCallWave(sf::RenderTarget& t);
    void hudTower(sf::RenderTarget& t);
    void hudToast(sf::RenderTarget& t);
    void hudEvent(sf::RenderTarget& t);
    void hudHelp(sf::RenderTarget& t);
    void hudBrief(sf::RenderTarget& t);
    const cenemy* leadBoss() const;
    sf::FloatRect towerPanel() const;
    void towerIcon(sf::RenderTarget& t, const std::string& id, int level, float cx, float cy, float scale,
                   sf::Color c = sf::Color::White);
    void chevron(sf::RenderTarget& t, sf::Vector2f p, sf::Vector2f d, float s, sf::Color c);

    void hudPanel(sf::RenderTarget& t, sf::FloatRect r) {
        _hud.push_back(r);
        ui::panel(t, r);
    }

    void enemyIcon(sf::RenderTarget& t, int type, float cx, float cy, float box);
    friend struct Harness;
};
#endif // CGAME_H
