#pragma once
// ============================================================
//  武器、遺物、消耗品的資料表（純資料，不依賴 Allegro）
//  新增道具：在 enum 加一項，再到 Items.cpp 的表格加一列。
// ============================================================

enum WeaponId { WEAPON_SWORD, WEAPON_GUN, WEAPON_BLADE, WEAPON_COUNT };

enum RelicId {
    RELIC_ECHO_BATTERY,      // 殘影重播兩次
    RELIC_PHANTOM_BLADE,     // 殘影傷害 100%
    RELIC_FRACTURED_CLOCK,   // 技能冷卻 -30%
    RELIC_GOLDEN_CIRCUIT,    // 完美格擋回復更多能量並回血
    RELIC_PHASE_ENGINE,      // 衝刺次數 +1
    RELIC_BLOODLESS_CORE,    // 低血量攻擊 +50%
    RELIC_QUANTUM_LENS,      // 脈衝槍射程 +60%、子彈穿透
    RELIC_RESONANCE_CRYSTAL, // 本體與殘影同時命中 → 共鳴爆炸
    RELIC_CHRONO_MAGNET,     // 碎片吸取範圍 ×3、碎片 +25%
    RELIC_THORN_MATRIX,      // 衝刺穿過敵人造成傷害
    RELIC_REWIND_HEART,      // 每個房間一次：致命傷 → 倒帶回 3 秒前
    RELIC_OVERCLOCK_COIL,    // 時空震盪消耗 -10，並充能裂解
    RELIC_COUNT
};

enum ItemId { ITEM_REPAIR_KIT, ITEM_ENERGY_CELL, ITEM_CHRONO_TONIC, ITEM_AEGIS_CHIP, ITEM_COUNT };

enum Rarity { RARITY_COMMON, RARITY_RARE, RARITY_EPIC, RARITY_LEGENDARY };

struct WeaponInfo {
    const char* name;
    const char* desc;
    int price;
    float damageMul;    // 傷害 = 攻擊力 × damageMul
    float cooldown;     // 每次攻擊間隔（秒）
    float range;        // 近戰距離或子彈射程（世界像素）
    int iconX, iconY, iconW, iconH;  // tileset 上的圖示位置
};

struct RelicInfo {
    const char* name;
    const char* desc;
    int price;          // 0 = 商店不販售（只能從寶箱或 Boss 取得）
    Rarity rarity;
};

struct ItemInfo {
    const char* name;
    const char* desc;
    int price;
    int iconX, iconY;   // tileset 上 16x16 的圖示
};

const WeaponInfo& weaponInfo(int id);
const RelicInfo& relicInfo(int id);
const ItemInfo& itemInfo(int id);
const char* rarityName(Rarity r);
unsigned rarityColor(Rarity r);  // 0xRRGGBB
