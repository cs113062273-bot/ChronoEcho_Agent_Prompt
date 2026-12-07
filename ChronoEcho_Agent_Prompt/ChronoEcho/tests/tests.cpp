// ============================================================
//  CHRONO ECHO 單元測試（不用任何測試框架）
//  只測「不需要畫面」的邏輯：殘影錄製、存讀檔、升級、商店、地圖碰撞、機關、BFS
//  執行：make test
// ============================================================
#include <cstdio>
#include <fstream>
#include <queue>
#include <string>
#include "BossFrames.h"
#include "EchoRecorder.h"
#include "Lang.h"
#include "Progress.h"
#include "TileMap.h"

static int passed = 0, failed = 0;

// CHECK：條件成立算通過，不成立就印出檔案行號
#define CHECK(cond)                                                       \
    do {                                                                  \
        if (cond) passed++;                                               \
        else { failed++; std::printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

static void section(const char* name) { std::printf("[%s]\n", name); }

// ---------------- 殘影錄製器 ----------------
static void testEchoRecorder() {
    section("EchoRecorder");
    EchoRecorder rec(10);
    CHECK(rec.size() == 0);
    CHECK(rec.framesAgo(0) == nullptr);
    for (int i = 0; i < 25; i++) {
        EchoFrame f;
        f.x = (float)i;
        rec.record(f);
    }
    CHECK(rec.size() == 10);                       // 不會超過容量
    std::vector<EchoFrame> snap = rec.snapshot();
    CHECK(snap.size() == 10);
    CHECK(snap.front().x == 15.0f);                // 最舊的是第 15 格
    CHECK(snap.back().x == 24.0f);                 // 最新的是第 24 格
    CHECK(rec.framesAgo(0)->x == 24.0f);
    CHECK(rec.framesAgo(3)->x == 21.0f);
    CHECK(rec.framesAgo(999)->x == 15.0f);         // 超過範圍回傳最舊
    // 快照是複本：之後繼續錄製不會影響已經召喚的殘影
    EchoFrame f;
    f.x = 100;
    rec.record(f);
    CHECK(snap.back().x == 24.0f);
    rec.clear();
    CHECK(rec.size() == 0);

    EchoRecorder full;  // 預設容量 = 5 秒 × 60 FPS
    CHECK(full.getCapacity() == (size_t)(cfg::ECHO_SECONDS * cfg::FPS));
    for (int i = 0; i < cfg::ECHO_MIN_FRAMES - 1; i++) full.record(EchoFrame());
    CHECK(!full.canSummon());                      // 錄不到 1 秒不能召喚
    full.record(EchoFrame());
    CHECK(full.canSummon());
}

// ---------------- 經驗與升級 ----------------
static void testLevelUp() {
    section("PlayerData / Upgrades");
    PlayerData p;
    CHECK(p.expToNext() == 50);
    CHECK(p.addExp(0) == 0);
    CHECK(p.addExp(-5) == 0);
    CHECK(p.addExp(49) == 0 && p.level == 1);
    CHECK(p.addExp(1) == 1 && p.level == 2 && p.exp == 0);
    CHECK(p.addExp(70 + 90) == 2 && p.level == 4);   // 一次升兩級

    // 同一個 seed 結果一定相同；三張卡類型不重複
    auto a = rollUpgrades(1234), b = rollUpgrades(1234);
    CHECK(a.size() == 3);
    bool same = true;
    for (int i = 0; i < 3; i++) same = same && a[i].type == b[i].type && a[i].value == b[i].value;
    CHECK(same);
    for (unsigned seed = 0; seed < 200; seed++) {
        auto c = rollUpgrades(seed);
        CHECK(c[0].type != c[1].type && c[1].type != c[2].type && c[0].type != c[2].type);
    }
    PlayerData q;
    applyUpgrade(q, {UP_HP, RARITY_COMMON, 15});
    CHECK(q.maxHp == 115 && q.hp == 115);
    applyUpgrade(q, {UP_ATTACK, RARITY_COMMON, 2});
    CHECK(q.attack == 12);
    CHECK(upgradeText({UP_HP, RARITY_COMMON, 15}) == "Max HP +15");
}

// ---------------- 商店 ----------------
static void testShop() {
    section("Shop");
    PlayerData p;
    p.shards = 0;
    CHECK(!buyItem(p, ITEM_REPAIR_KIT));            // 錢不夠
    p.shards = 1000;
    int before = p.items[ITEM_REPAIR_KIT];
    CHECK(buyItem(p, ITEM_REPAIR_KIT));
    CHECK(p.items[ITEM_REPAIR_KIT] == before + 1);
    CHECK(p.shards == 1000 - itemInfo(ITEM_REPAIR_KIT).price);
    p.items[ITEM_REPAIR_KIT] = 9;
    CHECK(!buyItem(p, ITEM_REPAIR_KIT));            // 最多 9 個

    CHECK(!buyWeapon(p, WEAPON_SWORD));             // 已經擁有
    CHECK(buyWeapon(p, WEAPON_GUN) && p.weapons[WEAPON_GUN]);
    CHECK(!buyWeapon(p, WEAPON_GUN));

    CHECK(!buyRelic(p, RELIC_PHASE_ENGINE));        // 非賣品（價格 0）
    int s = p.shards;
    CHECK(buyRelic(p, RELIC_ECHO_BATTERY) && p.relics[RELIC_ECHO_BATTERY]);
    CHECK(p.shards == s - relicInfo(RELIC_ECHO_BATTERY).price);
    CHECK(!buyRelic(p, RELIC_ECHO_BATTERY));        // 不能重複買

    PlayerData h;
    h.shards = 100000;
    CHECK(hpUpgradePrice(h) == 80);
    for (int i = 0; i < 5; i++) CHECK(buyHpUpgrade(h));
    CHECK(!buyHpUpgrade(h));                        // 最多 5 次
    CHECK(h.maxHp > 100);
}

// ---------------- 存檔 / 讀檔 ----------------
static void testSaveLoad() {
    section("Save / Load");
    const char* path = "test_save.txt";
    Progress a;
    a.mapName = "ch2";
    a.spawnX = 12;
    a.spawnY = 7;
    a.player.level = 7;
    a.player.shards = 345;
    a.player.attack = 17.5f;
    a.player.weapons[WEAPON_BLADE] = true;
    a.player.weapon = WEAPON_BLADE;
    a.player.relics[RELIC_QUANTUM_LENS] = true;
    a.player.items[ITEM_AEGIS_CHIP] = 3;
    a.quest[Q_MAIN_CITY] = QUEST_DONE;
    a.enemyKilled[2] = 11;
    a.bossKilled[0] = 1;
    a.achievement[ACH_SECRET] = true;
    a.stats.deaths = 4;
    a.set("boss_warden");
    a.set("chest_ch1_3");
    CHECK(a.save(path));

    Progress b;
    CHECK(b.load(path));
    CHECK(b.mapName == "ch2" && b.spawnX == 12 && b.spawnY == 7);
    CHECK(b.player.level == 7 && b.player.shards == 345);
    CHECK(b.player.attack == 17.5f);
    CHECK(b.player.weapon == WEAPON_BLADE && b.player.weapons[WEAPON_BLADE]);
    CHECK(b.player.relics[RELIC_QUANTUM_LENS] && !b.player.relics[RELIC_ECHO_BATTERY]);
    CHECK(b.player.items[ITEM_AEGIS_CHIP] == 3);
    CHECK(b.quest[Q_MAIN_CITY] == QUEST_DONE);
    CHECK(b.enemyKilled[2] == 11 && b.bossKilled[0] == 1);
    CHECK(b.achievement[ACH_SECRET] && !b.achievement[ACH_CLEAR]);
    CHECK(b.stats.deaths == 4);
    CHECK(b.has("boss_warden") && b.has("chest_ch1_3") && !b.has("boss_paradox"));
    CHECK(b.chaptersCleared() == 1);

    // 壞掉的檔案：讀取失敗，而且原本的資料不能被改掉
    {
        std::ofstream bad(path);
        bad << "version 1\nlevel abc 0 0 0 0\n";
    }
    Progress c;
    c.player.shards = 77;
    CHECK(!c.load(path));
    CHECK(c.player.shards == 77);
    {
        std::ofstream bad(path);
        bad << "hello world\n";   // 沒有 version 行
    }
    CHECK(!c.load(path));
    CHECK(!c.load("this_file_does_not_exist.txt"));
    std::remove(path);

    Settings s;
    s.musicVolume = 0.25f;
    s.fullscreen = true;
    CHECK(s.save(path));
    Settings t;
    CHECK(t.load(path) && t.musicVolume == 0.25f && t.fullscreen && t.language == 0);
    std::remove(path);

    // 語言設定會存檔；舊版設定檔（沒有語言欄）讀進來維持英文
    s.language = 1;
    CHECK(s.save(path));
    Settings u;
    CHECK(u.load(path) && u.language == 1);
    {
        std::ofstream old(path);
        old << "0.5 0.5 1 0\n";
    }
    Settings v;
    v.language = 1;
    CHECK(v.load(path) && v.language == 0 && v.musicVolume == 0.5f);
    std::remove(path);
}

// ---------------- 語言：查表、數字模板、找不到時顯示英文 ----------------
static void testLanguage() {
    section("Language");
    int n = loadTranslations("assets/lang/zh_TW.txt");
    if (n == 0) std::printf("  cannot read assets/lang/zh_TW.txt\n");
    CHECK(n > 400);

    setLanguage(LANG_EN);
    CHECK(tr("New Game") == "New Game");                 // 英文模式原樣回傳
    setLanguage(LANG_ZH);
    CHECK(tr("New Game") == "新遊戲");                   // 整句查表
    CHECK(tr("LV 7") == "等級 7");                        // 數字模板
    CHECK(tr("Carrying: 2 / 9") == "持有：2 / 9");       // 兩個數字依序填回
    CHECK(tr("Attack +3.2") == "攻擊力 +3.2");          // 小數也算一個數字
    CHECK(tr("Not in the table 123") == "Not in the table 123");   // 找不到就顯示英文
    CHECK(tr("") == "");
    CHECK(tr("Relic: Thorn Matrix") == "遺物：荊棘矩陣");
    setLanguage(99);                                     // 不合法的值當成英文
    CHECK(language() == LANG_EN);

    // 翻譯檔本身：每一行都有中文，而且 {} 的數量和英文一樣（不然數字會填錯）
    std::ifstream in("assets/lang/zh_TW.txt");
    std::string line;
    int bad = 0;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        size_t tab = line.find('\t');
        if (tab == std::string::npos || tab + 1 >= line.size()) { bad++; continue; }
        auto count = [](const std::string& s) {
            int c = 0;
            for (size_t i = 0; (i = s.find("{}", i)) != std::string::npos; i += 2) c++;
            return c;
        };
        if (count(line.substr(0, tab)) != count(line.substr(tab + 1))) bad++;
    }
    CHECK(bad == 0);
    setLanguage(LANG_EN);
}

// ---------------- 地圖：碰撞、機關、BFS ----------------
static void testTileMap() {
    section("TileMap");
    const char* text =
        "title Test Room\n"
        "music hub\n"
        "exit X hub 3 4\n"
        "---\n"
        "#########\n"
        "#@..A..X#\n"
        "#a.##...#\n"
        "#.......#\n"
        "#########\n";
    TileMap m;
    CHECK(m.loadFromString(text));
    CHECK(m.w == 9 && m.h == 5);
    CHECK(m.title == "Test Room" && m.music == "hub");
    CHECK(m.exits.size() == 1 && m.exits[0].target == "hub" && m.exits[0].tx == 3);
    CHECK(m.at(-1, 0) == '#');                     // 地圖外視為牆
    CHECK(m.solidForPlayer(0, 0));
    CHECK(!m.solidForPlayer(2, 1));
    CHECK(m.solidForPlayer(4, 1));                 // 關閉的閘門 A
    CHECK(!m.solidForPlayer(7, 1) && m.solidForEnemy(7, 1));   // 出口：敵人不能走

    // 方形碰撞：格子 (2,1) 中心 = (40,24)
    CHECK(!m.boxBlocked(40, 24, 4, false));
    CHECK(m.boxBlocked(18, 24, 4, false));         // 左邊碰到牆

    // 視線：中間的 ## 會擋住
    CHECK(m.lineOfSight(24, 24, 56, 24));
    CHECK(!m.lineOfSight(56, 24, 56, 56));         // (3,2) 是牆

    // 壓力板：踩上 a → 閘門 A 打開並保持開啟
    CHECK(m.updatePlates({}) == -1);
    CHECK(m.updatePlates({{1 * 16 + 8.0f, 2 * 16 + 8.0f}}) == 0);
    CHECK(m.gateOpen(0));
    CHECK(!m.solidForPlayer(4, 1));
    CHECK(m.updatePlates({}) == -1 && m.gateOpen(0));

    // BFS 距離場：從出口左邊那格出發
    m.buildDistanceField(6, 1);
    CHECK(m.distanceAt(6, 1) == 0);
    CHECK(m.distanceAt(5, 1) == 1);
    CHECK(m.distanceAt(0, 0) == -1);               // 牆壁不可到達
    CHECK(m.distanceAt(1, 1) == 5);

    // 雷射週期
    TileMap l;
    CHECK(l.loadFromString("---\n###\n#|#\n###\n"));
    l.update(0.5f);
    CHECK(l.laserOn(1, 1));
    l.update(1.5f);
    CHECK(!l.laserOn(1, 1));
}

// ---------------- 真正的地圖檔：每張都要能讀，而且主角能走到出口 ----------------
static void testRealMaps() {
    section("Map files");
    const char* names[] = {"hub", "ch1", "ch1_boss", "ch2", "ch2_boss", "ch3", "ch3_boss", "core", "core_boss"};
    for (const char* n : names) {
        TileMap m;
        bool ok = m.load(n);
        if (!ok) { std::printf("  cannot load %s (run from the game folder)\n", n); CHECK(ok); continue; }
        auto starts = m.findAll('@');
        CHECK(starts.size() == 1);
        if (starts.empty()) continue;
        // 從 @ 做 BFS（門與出口視為可走）
        std::vector<int> seen(m.w * m.h, 0);
        std::queue<std::pair<int, int>> q;
        q.push(starts[0]);
        seen[starts[0].second * m.w + starts[0].first] = 1;
        while (!q.empty()) {
            auto [x, y] = q.front();
            q.pop();
            const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
            for (int i = 0; i < 4; i++) {
                int nx = x + dx[i], ny = y + dy[i];
                char c = m.at(nx, ny);
                bool solid = c == '#' || m.isTallDecor(c);   // 隱藏牆 % 與閘門可以被打開
                if (!m.inside(nx, ny) || solid || seen[ny * m.w + nx]) continue;
                seen[ny * m.w + nx] = 1;
                q.push({nx, ny});
            }
        }
        for (const MapExit& e : m.exits) {
            auto spots = m.findAll(e.id);
            bool reach = false;
            for (auto [x, y] : spots) reach = reach || seen[y * m.w + x];
            if (!reach) std::printf("  %s: exit %c unreachable\n", n, e.id);
            CHECK(reach);

            // 抵達點必須是目的地地圖裡可以站的格子（不能卡在牆裡）
            TileMap target;
            CHECK(target.load(e.target));
            char land = target.at(e.tx, e.ty);
            bool standable = !target.solidForPlayer(e.tx, e.ty) && !(land >= 'X' && land <= 'Z');   // 也不能直接落在出口上
            if (!standable) std::printf("  %s: exit %c lands inside a wall of %s (%d,%d)\n", n, e.id, e.target.c_str(), e.tx, e.ty);
            CHECK(standable);
        }
    }
}

// ---------------- 格子圖：圖片大小要和程式假設的格數一致（避免畫到格子外面）----------------
// PNG 檔頭第 16~23 byte 是寬和高（大端序），不需要 Allegro 就能讀
static bool pngSize(const char* path, int& w, int& h) {
    std::ifstream f(path, std::ios::binary);
    unsigned char b[24];
    if (!f.read((char*)b, 24)) return false;
    w = (b[16] << 24) | (b[17] << 16) | (b[18] << 8) | b[19];
    h = (b[20] << 24) | (b[21] << 16) | (b[22] << 8) | b[23];
    return true;
}

static void testAtlases() {
    section("Sprite atlases");
    struct Sheet { const char* path; int cell, cols, rows; };
    const Sheet sheets[] = {
        {"assets/sprites/hero.png", 32, 12, 1},      // 主角 12 格
        {"assets/sprites/npcs.png", 32, 2, 6},       // 6 位 NPC，每位 2 格
        {"assets/sprites/props.png", 48, 6, 3},      // 時間錨待機、啟動、古書
        {"assets/ui/relics.png", 64, 6, 12},         // 12 個遺物，每個 6 格待機
        {"assets/fx/relic_vfx.png", 96, 8, 12},      // 12 列遺物特效，每列 8 格
    };
    for (const Sheet& s : sheets) {
        int w = 0, h = 0;
        bool ok = pngSize(s.path, w, h);
        if (!ok) std::printf("  cannot read %s\n", s.path);
        CHECK(ok);
        CHECK(w == s.cell * s.cols && h == s.cell * s.rows);
    }
    const char* bosses[BOSS_ATLAS_COUNT] = {"assets/sprites/boss_warden.png", "assets/sprites/boss_paradox.png",
                                            "assets/sprites/boss_chronos.png", "assets/sprites/boss_forge.png"};
    for (int b = 0; b < BOSS_ATLAS_COUNT; b++) {
        int w = 0, h = 0;
        CHECK(pngSize(bosses[b], w, h));
        CHECK(h == 256 * BA_COUNT);                 // 每個動畫一列
        for (int a = 0; a < BA_COUNT; a++) {
            CHECK(BOSS_FRAMES[b][a] >= 1);
            CHECK(BOSS_FRAMES[b][a] * 256 <= w);    // 最後一格不能超出圖片
            // 任何時間點算出來的格子都在範圍內（0~5 秒每 0.05 秒檢查一次，算成一項）
            bool inRange = true;
            for (float t = 0; t < 5; t += 0.05f) {
                int f = bossFrame(b, a, t);
                inRange = inRange && f >= 0 && f < BOSS_FRAMES[b][a];
            }
            CHECK(inRange);
        }
        CHECK(bossFrame(b, BA_DEATH, 100) == BOSS_FRAMES[b][BA_DEATH] - 1);   // 死亡動畫停在最後一格
        CHECK(bossFrame(b, BA_IDLE, 0) == 0);
    }
}

int main() {
    testEchoRecorder();
    testLevelUp();
    testShop();
    testSaveLoad();
    testTileMap();
    testRealMaps();
    testAtlases();
    testLanguage();
    std::printf("\n%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
