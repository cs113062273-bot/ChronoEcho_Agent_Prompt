#pragma once
// ============================================================
//  遊戲進度：主角永久資料、任務、圖鑑、成就、統計、存讀檔
//  （純 C++，不依賴 Allegro → 可以直接寫單元測試）
// ============================================================
#include <set>
#include <string>
#include <vector>
#include "Items.h"

// ---------- 主角跨場景保存的資料 ----------
struct PlayerData {
    float maxHp = 100, maxEnergy = 100, attack = 10, defense = 0, speed = 72;
    float hp = 100, energy = 100;
    float echoPower = 1.0f;   // 殘影傷害倍率（升級卡可提升）
    float crit = 0.05f;       // 爆擊率
    int level = 1, exp = 0, shards = 0;
    int weapon = WEAPON_SWORD;
    bool weapons[WEAPON_COUNT] = {true, false, false};
    bool relics[RELIC_COUNT] = {};
    int items[ITEM_COUNT] = {2, 1, 0, 0};
    int hpUpgrades = 0;       // 商店生命強化次數（價格會遞增）

    int expToNext() const { return 30 + level * 20; }
    int addExp(int amount);   // 回傳這次升了幾級
    int relicCount() const;
};

// ---------- 升級三選一 ----------
enum UpgradeType { UP_HP, UP_ENERGY, UP_ATTACK, UP_DEFENSE, UP_SPEED, UP_ECHO, UP_CRIT, UP_COUNT };
struct UpgradeCard {
    UpgradeType type;
    Rarity rarity;
    float value;
};
std::vector<UpgradeCard> rollUpgrades(unsigned seed);   // 產生 3 張不同類型的卡
void applyUpgrade(PlayerData& p, const UpgradeCard& c);
std::string upgradeText(const UpgradeCard& c);

// ---------- 商店（成功回傳 true，碎片不足或已擁有回傳 false） ----------
bool buyItem(PlayerData& p, int item);
bool buyWeapon(PlayerData& p, int weapon);
bool buyRelic(PlayerData& p, int relic);
int hpUpgradePrice(const PlayerData& p);
bool buyHpUpgrade(PlayerData& p);

// ---------- 任務 ----------
enum QuestId {
    Q_MAIN_TALK, Q_MAIN_CITY, Q_MAIN_LAB, Q_MAIN_FACTORY, Q_MAIN_CORE,
    Q_SIDE_MINA, Q_SIDE_RESEARCHER, Q_SIDE_WORKER, Q_SIDE_PARTS, Q_SIDE_TRAINING,
    QUEST_COUNT
};
enum QuestState { QUEST_LOCKED, QUEST_ACTIVE, QUEST_DONE };
struct QuestInfo {
    const char* title;
    const char* desc;
    bool main;
};
const QuestInfo& questInfo(int id);

// ---------- 成就 ----------
enum AchievementId {
    ACH_FLAWLESS_BOSS, ACH_RELICS, ACH_ALL_SIDE, ACH_ECHO_HUNTER, ACH_PARRY_MASTER,
    ACH_CLEAR, ACH_BOSS_RUSH, ACH_SECRET, ACH_TRUE_ENDING, ACH_COUNT
};
struct AchievementInfo {
    const char* title;
    const char* desc;
};
const AchievementInfo& achievementInfo(int id);

// ---------- 統計 ----------
struct PlayStats {
    float playTime = 0;
    int kills = 0, deaths = 0, echoKills = 0, parries = 0;
    int damageDealt = 0, damageTaken = 0, shardsEarned = 0, chestsOpened = 0;
};

constexpr int ENEMY_KINDS = 8;  // 圖鑑：8 種一般敵人
constexpr int BOSS_KINDS = 4;   // 鐵獄守衛、悖論之眼、熔爐守衛、時間主宰

class Progress {
public:
    Progress() { reset(); }
    void reset();

    PlayerData player;
    std::string mapName;      // 檢查點地圖
    int spawnX = -1, spawnY = -1;  // 檢查點格子（-1 = 使用地圖預設 @）
    std::set<std::string> flags;   // 例如 "boss_warden"、"chest_ch1_3"
    int quest[QUEST_COUNT];
    int enemySeen[ENEMY_KINDS], enemyKilled[ENEMY_KINDS];
    int bossKilled[BOSS_KINDS];
    bool achievement[ACH_COUNT];
    PlayStats stats;

    bool has(const std::string& f) const { return flags.count(f) > 0; }
    void set(const std::string& f) { flags.insert(f); }
    bool unlock(int ach);          // 第一次解鎖回傳 true
    int survivorsRescued() const;
    int chaptersCleared() const;

    bool save(const std::string& path) const;
    bool load(const std::string& path);
};

// ---------- 設定 ----------
struct Settings {
    float musicVolume = 0.6f;
    float sfxVolume = 0.8f;
    bool screenShake = true;
    bool fullscreen = false;
    int language = 0;            // 0 = English、1 = 繁體中文（見 Lang.h）
    bool save(const std::string& path) const;
    bool load(const std::string& path);
};
