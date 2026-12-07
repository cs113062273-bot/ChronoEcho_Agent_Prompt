#pragma once
// ============================================================
//  World：目前這張地圖裡的「所有東西」以及它們之間的互動
//  PlayScene 擁有 World；World 擁有地圖、敵人、子彈、特效…
// ============================================================
#include <memory>
#include <string>
#include <vector>
#include "Boss.h"
#include "EchoRecorder.h"
#include "Echo.h"
#include "Effects.h"
#include "Enemy.h"
#include "Player.h"
#include "Projectile.h"
#include "Props.h"
#include "TileMap.h"

class Game;
class Progress;

// 延遲範圍攻擊：先畫出預警區域，倒數結束才判定傷害（讓玩家可以預判閃避）
struct Strike {
    bool line;               // false = 圓形，true = 長條
    float x, y, r;           // 圓心與半徑（長條時 r = 半寬）
    float angle, length;     // 長條方向與長度
    float delay, maxDelay;
    float damage;
    bool hurtsPlayer, hurtsEnemies;
    unsigned color;
};

// 由中心往外擴散的衝擊波環，碰到環的邊緣才受傷（可以衝刺穿越）
struct Wave {
    float x, y, r, speed, maxR, damage;
    bool hitPlayer;
    unsigned color;
};

// 地面持續傷害區（熔岩池、毒霧）
struct Zone {
    float x, y, r, life, dps;
    unsigned color;
    float delay;   // 預警時間，倒數結束後才開始傷害
    float tick;    // 下次造成傷害的倒數
};

enum PickupKind { PICK_SHARD, PICK_HEAL, PICK_ENERGY };
struct Pickup {
    float x, y, vx, vy;
    int kind, amount;
    float life;
};

// World 不直接開介面視窗，而是丟出「請求」，由 PlayScene 決定怎麼處理
enum RequestType {
    REQ_TALK, REQ_SIGN, REQ_SAVE, REQ_TIMEGATE, REQ_EXIT,
    REQ_BOSS_DEFEATED, REQ_PLAYER_DIED, REQ_LEVEL_UP, REQ_BANNER, REQ_ITEM_GET
};
struct Request {
    RequestType type;
    std::string text;
    int a = 0, b = 0;
};

class World {
public:
    explicit World(Game& g);

    bool loadMap(const std::string& name, int spawnTx, int spawnTy);
    void update(float dt);
    void draw();

    // ---------- 戰鬥 ----------
    Entity* targetFor(float x, float y);   // 敵人要追誰：玩家或最近的殘影（殘影可以當誘餌）
    float playerDamage(float mul, bool fromEcho, bool& crit);
    void weaponAttack(float x, float y, float aim, int weapon, int combo, bool fromEcho);
    void shockwave(float x, float y, bool fromEcho);
    int meleeArc(float x, float y, float aim, float range, float arcRad, const Hit& hit);
    void dashContact(float x, float y, int dashId);
    bool hurtPlayer(float dmg, float srcX, float srcY, bool parryable);  // 回傳是否被格擋
    void explode(float x, float y, float radius, float damage, bool hurtsPlayer);
    void strikeCircle(float x, float y, float r, float delay, float dmg, unsigned color, bool hurtsEnemies = false);
    void strikeLine(float x, float y, float angle, float length, float halfW, float delay, float dmg, unsigned color);
    void addWave(float x, float y, float speed, float maxR, float dmg, unsigned color);
    void addZone(float x, float y, float r, float life, float dps, unsigned color);
    // 新子彈先放進暫存區，這一幀更新完才併入（避免走訪 vector 時新增元素導致重新配置）
    void spawnProjectile(const Projectile& p) { newProjectiles.push_back(p); }
    Enemy* spawnEnemy(EnemyType t, float x, float y);
    void dropLoot(float x, float y, int shards, int healChance);
    void onEnemyKilled(Enemy& e, bool byEcho);
    void onBossKilled();
    void gainExp(int amount);
    void summonEcho();
    // 遺物特效（純視覺）：在 (x, y) 播放 fx/relic_vfx.png 的第 relic 列。
    // minGap = 同一種特效最少間隔幾秒（避免連續觸發時畫面太亂）
    void relicFx(int relic, float x, float y, float size, bool flip = false, float minGap = 0);
    float enemyTimeScale() const;      // 時間裂解時敵人變慢
    void request(RequestType t, const std::string& text = "", int a = 0, int b = 0);
    Progress& progress();

    Game& game;
    TileMap map;
    Player player;
    std::vector<std::unique_ptr<Enemy>> enemies;
    std::unique_ptr<Boss> boss;
    std::vector<std::unique_ptr<Echo>> echoes;
    std::vector<Projectile> projectiles;
    std::vector<Projectile> newProjectiles;
    std::vector<Npc> npcs;
    std::vector<Chest> chests;
    std::vector<Strike> strikes;
    std::vector<Wave> waves;
    std::vector<Zone> zones;
    std::vector<Pickup> pickups;
    Effects fx;
    EchoRecorder recorder;
    std::vector<Request> requests;

    float camX = 0, camY = 0;
    float time = 0;            // 本地圖經過的時間
    float riftTimer = 0;       // 時間裂解剩餘時間
    bool rewindUsed = false;   // 倒帶之心：每張地圖一次
    float relicFxReady[RELIC_COUNT] = {};   // 每種遺物特效下次可以播放的時間
    bool bossFight = false;
    bool tookDamageInBoss = false;
    bool challenge = false;    // Boss Rush 模式
    std::string interactText;  // 互動提示，例如 "[F] Talk"
    int interactType = -1;     // 目前可以互動的對象種類
    std::string interactArg;
    int interactA = 0, interactB = 0;
    bool exitWarned = false;   // 「出口封印中」只提示一次

private:
    void updateCamera(float dt, bool snap);
    void updateCombatObjects(float dt);
    void updatePickups(float dt);
    void updateMechanisms(float dt);
    void findInteraction();
    void cleanup();
};
