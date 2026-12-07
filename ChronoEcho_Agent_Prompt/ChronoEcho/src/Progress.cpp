#include "Progress.h"
#include <cstdio>
#include <fstream>
#include <sstream>

// ======================= PlayerData =======================
int PlayerData::addExp(int amount) {
    if (amount <= 0) return 0;
    exp += amount;
    int ups = 0;
    while (exp >= expToNext()) {
        exp -= expToNext();
        level++;
        ups++;
    }
    return ups;
}

int PlayerData::relicCount() const {
    int n = 0;
    for (bool r : relics) n += r ? 1 : 0;
    return n;
}

// ======================= 升級卡 =======================
static float baseValue(UpgradeType t) {
    switch (t) {
    case UP_HP: return 15;
    case UP_ENERGY: return 15;
    case UP_ATTACK: return 2;
    case UP_DEFENSE: return 1;
    case UP_SPEED: return 5;
    case UP_ECHO: return 0.15f;
    default: return 0.04f;  // UP_CRIT
    }
}

std::vector<UpgradeCard> rollUpgrades(unsigned seed) {
    // 簡單的線性同餘亂數：同一個 seed 一定得到同樣結果（方便測試）
    auto next = [&seed]() { seed = seed * 1103515245u + 12345u; return (seed >> 16) & 0x7FFF; };
    std::vector<UpgradeCard> cards;
    bool used[UP_COUNT] = {};
    while (cards.size() < 3) {
        UpgradeType t = (UpgradeType)(next() % UP_COUNT);
        if (used[t]) continue;
        used[t] = true;
        unsigned r = next() % 100;
        Rarity rarity = r < 60 ? RARITY_COMMON : (r < 88 ? RARITY_RARE : RARITY_EPIC);
        float mul = rarity == RARITY_COMMON ? 1.0f : (rarity == RARITY_RARE ? 1.6f : 2.4f);
        cards.push_back({t, rarity, baseValue(t) * mul});
    }
    return cards;
}

void applyUpgrade(PlayerData& p, const UpgradeCard& c) {
    switch (c.type) {
    case UP_HP: p.maxHp += c.value; p.hp += c.value; break;
    case UP_ENERGY: p.maxEnergy += c.value; p.energy += c.value; break;
    case UP_ATTACK: p.attack += c.value; break;
    case UP_DEFENSE: p.defense += c.value; break;
    case UP_SPEED: p.speed += c.value; break;
    case UP_ECHO: p.echoPower += c.value; break;
    case UP_CRIT: p.crit += c.value; break;
    default: break;
    }
}

std::string upgradeText(const UpgradeCard& c) {
    char buf[96];
    switch (c.type) {
    case UP_HP: std::snprintf(buf, sizeof buf, "Max HP +%.0f", c.value); break;
    case UP_ENERGY: std::snprintf(buf, sizeof buf, "Max Energy +%.0f", c.value); break;
    case UP_ATTACK: std::snprintf(buf, sizeof buf, "Attack +%.1f", c.value); break;
    case UP_DEFENSE: std::snprintf(buf, sizeof buf, "Defense +%.1f", c.value); break;
    case UP_SPEED: std::snprintf(buf, sizeof buf, "Move Speed +%.0f", c.value); break;
    case UP_ECHO: std::snprintf(buf, sizeof buf, "Echo Damage +%.0f%%", c.value * 100); break;
    default: std::snprintf(buf, sizeof buf, "Crit Chance +%.0f%%", c.value * 100); break;
    }
    return buf;
}

// ======================= 商店 =======================
bool buyItem(PlayerData& p, int item) {
    if (item < 0 || item >= ITEM_COUNT) return false;
    int price = itemInfo(item).price;
    if (p.shards < price || p.items[item] >= 9) return false;
    p.shards -= price;
    p.items[item]++;
    return true;
}

bool buyWeapon(PlayerData& p, int weapon) {
    if (weapon < 0 || weapon >= WEAPON_COUNT || p.weapons[weapon]) return false;
    int price = weaponInfo(weapon).price;
    if (p.shards < price) return false;
    p.shards -= price;
    p.weapons[weapon] = true;
    return true;
}

bool buyRelic(PlayerData& p, int relic) {
    if (relic < 0 || relic >= RELIC_COUNT || p.relics[relic]) return false;
    int price = relicInfo(relic).price;
    if (price <= 0 || p.shards < price) return false;  // price 0 = 非賣品
    p.shards -= price;
    p.relics[relic] = true;
    return true;
}

int hpUpgradePrice(const PlayerData& p) { return 80 + p.hpUpgrades * 40; }

bool buyHpUpgrade(PlayerData& p) {
    int price = hpUpgradePrice(p);
    if (p.shards < price || p.hpUpgrades >= 5) return false;
    p.shards -= price;
    p.hpUpgrades++;
    p.maxHp += 20;
    p.hp += 20;
    return true;
}

// ======================= 任務與成就文字 =======================
static const QuestInfo QUESTS[QUEST_COUNT] = {
    {"Awakening", "Speak with Elder Iris in the Sanctuary.", true},
    {"The Silent City", "Cross the Silent City, defeat The Warden and restore the first Time Core.", true},
    {"The Forbidden Lab", "Descend into the Forbidden Lab and defeat The Paradox.", true},
    {"The Molten Foundry", "Brave the Molten Foundry and defeat The Forge Warden.", true},
    {"The Time Core", "Ascend to the Time Core and face Chronos.", true},
    {"Lost in the Ruins", "Find Mina, a survivor missing in the Silent City.", false},
    {"The Last Researcher", "Rescue the researcher trapped in the Forbidden Lab.", false},
    {"The Last Shift", "Rescue the worker trapped in the Molten Foundry.", false},
    {"Spare Parts", "Recover 3 Chrono Gears for Kai. They are hidden in chests across the chapters.", false},
    {"Two Timelines", "At the training yard, hit a dummy with you and your Echo at the same time.", false},
};
const QuestInfo& questInfo(int id) { return QUESTS[id]; }

static const AchievementInfo ACHS[ACH_COUNT] = {
    {"Untouched", "Defeat any boss without taking damage."},
    {"Relic Keeper", "Own 6 relics at once."},
    {"No One Left Behind", "Complete every side quest."},
    {"Echo Hunter", "Defeat 20 enemies with your Echo."},
    {"Perfect Timing", "Land 10 perfect parries."},
    {"Embers Return", "Finish the game."},
    {"Against the Clock", "Complete the Boss Rush challenge."},
    {"Buried Past", "Discover a hidden area."},
    {"Echoes Home", "Reach the true ending."},
};
const AchievementInfo& achievementInfo(int id) { return ACHS[id]; }

// ======================= Progress =======================
void Progress::reset() {
    player = PlayerData();
    mapName = "hub";
    spawnX = spawnY = -1;
    flags.clear();
    for (int& q : quest) q = QUEST_LOCKED;
    quest[Q_MAIN_TALK] = QUEST_ACTIVE;
    for (int i = 0; i < ENEMY_KINDS; i++) enemySeen[i] = enemyKilled[i] = 0;
    for (int& b : bossKilled) b = 0;
    for (bool& a : achievement) a = false;
    stats = PlayStats();
}

bool Progress::unlock(int ach) {
    if (ach < 0 || ach >= ACH_COUNT || achievement[ach]) return false;
    achievement[ach] = true;
    return true;
}

int Progress::survivorsRescued() const {
    return (has("rescued_mina") ? 1 : 0) + (has("rescued_researcher") ? 1 : 0) +
           (has("rescued_worker") ? 1 : 0);
}

int Progress::chaptersCleared() const {
    return (has("boss_warden") ? 1 : 0) + (has("boss_paradox") ? 1 : 0) +
           (has("boss_forge") ? 1 : 0) + (has("boss_chronos") ? 1 : 0);
}

// 存檔格式：每行「key 值...」，人眼可讀，Demo 時可以直接打開解釋
bool Progress::save(const std::string& path) const {
    std::ofstream out(path);
    if (!out) return false;
    const PlayerData& p = player;
    out << "version 1\n";
    out << "map " << mapName << " " << spawnX << " " << spawnY << "\n";
    out << "stats " << p.maxHp << " " << p.maxEnergy << " " << p.attack << " " << p.defense << " "
        << p.speed << " " << p.hp << " " << p.energy << " " << p.echoPower << " " << p.crit << "\n";
    out << "level " << p.level << " " << p.exp << " " << p.shards << " " << p.weapon << " "
        << p.hpUpgrades << "\n";
    out << "weapons";
    for (bool w : p.weapons) out << " " << (w ? 1 : 0);
    out << "\nrelics";
    for (bool r : p.relics) out << " " << (r ? 1 : 0);
    out << "\nitems";
    for (int i : p.items) out << " " << i;
    out << "\nquests";
    for (int q : quest) out << " " << q;
    out << "\nseen";
    for (int v : enemySeen) out << " " << v;
    out << "\nkilled";
    for (int v : enemyKilled) out << " " << v;
    out << "\nbosses";
    for (int v : bossKilled) out << " " << v;
    out << "\nach";
    for (bool a : achievement) out << " " << (a ? 1 : 0);
    out << "\nplay " << stats.playTime << " " << stats.kills << " " << stats.deaths << " "
        << stats.echoKills << " " << stats.parries << " " << stats.damageDealt << " "
        << stats.damageTaken << " " << stats.shardsEarned << " " << stats.chestsOpened << "\n";
    for (const std::string& f : flags) out << "flag " << f << "\n";
    return (bool)out;
}

bool Progress::load(const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;
    Progress tmp;  // 先讀進暫存物件，全部成功才覆蓋，避免讀到一半壞掉
    tmp.flags.clear();
    std::string line;
    bool sawVersion = false;
    while (std::getline(in, line)) {
        std::istringstream ss(line);
        std::string key;
        if (!(ss >> key)) continue;
        PlayerData& p = tmp.player;
        if (key == "version") sawVersion = true;
        else if (key == "map") ss >> tmp.mapName >> tmp.spawnX >> tmp.spawnY;
        else if (key == "stats")
            ss >> p.maxHp >> p.maxEnergy >> p.attack >> p.defense >> p.speed >> p.hp >> p.energy >>
                p.echoPower >> p.crit;
        else if (key == "level") ss >> p.level >> p.exp >> p.shards >> p.weapon >> p.hpUpgrades;
        else if (key == "weapons") for (bool& w : p.weapons) { int v = 0; ss >> v; w = v != 0; }
        else if (key == "relics") for (bool& r : p.relics) { int v = 0; ss >> v; r = v != 0; }
        else if (key == "items") for (int& i : p.items) ss >> i;
        else if (key == "quests") for (int& q : tmp.quest) ss >> q;
        else if (key == "seen") for (int& v : tmp.enemySeen) ss >> v;
        else if (key == "killed") for (int& v : tmp.enemyKilled) ss >> v;
        else if (key == "bosses") for (int& v : tmp.bossKilled) ss >> v;
        else if (key == "ach") for (bool& a : tmp.achievement) { int v = 0; ss >> v; a = v != 0; }
        else if (key == "play")
            ss >> tmp.stats.playTime >> tmp.stats.kills >> tmp.stats.deaths >> tmp.stats.echoKills >>
                tmp.stats.parries >> tmp.stats.damageDealt >> tmp.stats.damageTaken >>
                tmp.stats.shardsEarned >> tmp.stats.chestsOpened;
        else if (key == "flag") { std::string f; if (ss >> f) tmp.flags.insert(f); }
        if (ss.fail() && !ss.eof()) return false;  // 數字格式錯誤
    }
    if (!sawVersion) return false;
    // 基本合理性檢查
    if (tmp.player.weapon < 0 || tmp.player.weapon >= WEAPON_COUNT || !tmp.player.weapons[tmp.player.weapon])
        tmp.player.weapon = WEAPON_SWORD;
    if (tmp.player.level < 1 || tmp.player.maxHp <= 0) return false;
    if (tmp.player.hp <= 0) tmp.player.hp = tmp.player.maxHp;
    for (int q : tmp.quest)
        if (q < QUEST_LOCKED || q > QUEST_DONE) return false;
    for (int& n : tmp.player.items)
        if (n < 0) n = 0;
    *this = tmp;
    return true;
}

// ======================= Settings =======================
bool Settings::save(const std::string& path) const {
    std::ofstream out(path);
    if (!out) return false;
    out << musicVolume << " " << sfxVolume << " " << (screenShake ? 1 : 0) << " " << (fullscreen ? 1 : 0) << " "
        << language << "\n";
    return (bool)out;
}

bool Settings::load(const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;
    float m, s;
    int shake, fs;
    if (!(in >> m >> s >> shake >> fs)) return false;
    auto clamp01 = [](float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); };
    musicVolume = clamp01(m);
    sfxVolume = clamp01(s);
    screenShake = shake != 0;
    fullscreen = fs != 0;
    int lang = 0;
    language = (in >> lang && lang == 1) ? 1 : 0;   // 舊的設定檔沒有這一欄 → 英文
    return true;
}
