#include "Items.h"

static const WeaponInfo WEAPONS[WEAPON_COUNT] = {
    {"Ember Saber", "A three-strike combo. The final strike knocks foes back.", 0, 1.0f, 0.24f, 24, 192, 112, 16, 32},
    {"Pulse Repeater", "Rapid ranged bolts. Weaker, but keeps you out of reach.", 120, 0.55f, 0.20f, 150, 208, 80, 16, 16},
    {"Aeon Cleaver", "A slow, sweeping arc that shatters Bulwark shields.", 220, 2.3f, 0.55f, 30, 240, 112, 16, 32},
};

static const RelicInfo RELICS[RELIC_COUNT] = {
    {"Echo Battery", "Your Echo replays its timeline a second time.", 160, RARITY_RARE},
    {"Phantom Blade", "Echo damage rises from 50% to 100%.", 180, RARITY_RARE},
    {"Fractured Clock", "All skill cooldowns are 30% shorter.", 200, RARITY_EPIC},
    {"Golden Circuit", "Perfect parries restore 15 extra Energy and 8 HP.", 140, RARITY_COMMON},
    {"Phase Engine", "Dash twice in a row.", 0, RARITY_RARE},
    {"Bloodless Core", "Below 35% HP, your attacks hit 50% harder.", 0, RARITY_EPIC},
    {"Quantum Lens", "Pulse bolts fly 60% farther and pierce enemies.", 150, RARITY_COMMON},
    {"Resonance Crystal", "When you and your Echo strike the same foe within 0.4s, it detonates.", 0, RARITY_LEGENDARY},
    {"Chrono Magnet", "Triple shard pickup radius and +25% shards.", 100, RARITY_COMMON},
    {"Thorn Matrix", "Dashing through enemies damages them.", 0, RARITY_RARE},
    {"Rewind Heart", "Once per area, a fatal blow rewinds you 3 seconds instead.", 0, RARITY_LEGENDARY},
    {"Overclock Coil", "Shockwave costs 10 less Energy and charges your Rift.", 0, RARITY_EPIC},
};

static const ItemInfo ITEMS[ITEM_COUNT] = {
    {"Repair Kit", "Restores 45 HP. Quick-use: H.", 35, 208, 144},
    {"Energy Cell", "Restores 60 Energy.", 30, 192, 144},
    {"Chrono Tonic", "Resets all cooldowns and adds 50 Rift charge.", 60, 208, 160},
    {"Aegis Chip", "Become immune to all damage for 6 seconds.", 80, 240, 144},
};

const WeaponInfo& weaponInfo(int id) { return WEAPONS[id]; }
const RelicInfo& relicInfo(int id) { return RELICS[id]; }
const ItemInfo& itemInfo(int id) { return ITEMS[id]; }

const char* rarityName(Rarity r) {
    switch (r) {
    case RARITY_COMMON: return "Common";
    case RARITY_RARE: return "Rare";
    case RARITY_EPIC: return "Epic";
    default: return "Legendary";
    }
}

unsigned rarityColor(Rarity r) {
    switch (r) {
    case RARITY_COMMON: return 0xB8C7CC;
    case RARITY_RARE: return 0x78F4DF;
    case RARITY_EPIC: return 0xB49AEB;
    default: return 0xFFD27A;
    }
}
