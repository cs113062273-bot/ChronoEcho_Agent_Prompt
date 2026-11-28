#pragma once
// ============================================================
//  文字檔地圖（assets/maps/*.txt）：資料、碰撞、機關、導航
//  這個檔案不畫圖，畫圖在 MapRenderer.cpp。
//
//  地圖字元（完整說明見 docs/MAP_FORMAT.md）
//   #  牆        %  可破壞的隱藏牆    .  地板     ,  地板裝飾
//   ~  危險池（岩漿/酸液/虛空）      ^  週期火焰   |  週期雷射
//   <  >  輸送帶                     a b c  壓力板   A B C  對應的閘門
//   p  培養槽  k  箱子  t  終端機  * 燈柱（都是實心裝飾）
//   X Y Z  出口（目的地寫在檔頭）
//   載入後會被換成地板的物件：@ 出生點  1~8 敵人  x 炸藥桶  d 訓練假人
//   N NPC  $ 寶箱  W Boss
//   S 存檔終端  T 時間之門  ? 告示（這三種留在地圖上，是實心的，站旁邊按 F 互動）
// ============================================================
#include <string>
#include <utility>
#include <vector>

struct MapExit {
    char id;
    std::string target;     // 目的地地圖名稱
    int tx, ty;             // 抵達的格子
    std::string needFlag;   // 需要的旗標（空字串 = 不需要），例如 boss 打倒後才開
};

class TileMap {
public:
    bool load(const std::string& mapName);          // 讀 assets/maps/<mapName>.txt
    bool loadFromString(const std::string& text);   // 測試用

    // ---- 基本查詢 ----
    char at(int tx, int ty) const;                  // 超出範圍視為牆
    void setTile(int tx, int ty, char c);
    bool inside(int tx, int ty) const { return tx >= 0 && ty >= 0 && tx < w && ty < h; }
    bool isWallLike(int tx, int ty) const;          // 牆、隱藏牆、關閉的閘門
    bool isTallDecor(char c) const;                 // 需要 Y-sort 的實心裝飾
    bool solidForPlayer(int tx, int ty) const;
    bool solidForEnemy(int tx, int ty) const;       // 敵人另外會避開危險地形
    bool blocksSight(int tx, int ty) const;
    bool boxBlocked(float x, float y, float half, bool enemy) const;  // 以 (x,y) 為中心的方形碰撞
    bool lineOfSight(float x0, float y0, float x1, float y1) const;
    std::vector<std::pair<int, int>> findAll(char c) const;

    // ---- 機關 ----
    void update(float dt) { time += dt; }
    bool laserOn(int tx, int ty) const;
    bool ventWarning(int tx, int ty) const;
    bool ventFiring(int tx, int ty) const;
    float conveyor(int tx, int ty) const;           // -1 往左，1 往右，0 沒有
    bool gateOpen(int group) const { return gates[group]; }
    // 傳入所有「站在壓力板上的人」的位置；若某組壓力板全部同時被踩住，打開閘門並回傳該組編號，否則 -1
    int updatePlates(const std::vector<std::pair<float, float>>& standers);
    bool platePressed(int tx, int ty) const;
    void openGate(int group) { gates[group] = true; }

    // ---- 導航：BFS 距離場 ----
    // 從目標格子往外做廣度優先搜尋，記錄每格到目標的步數；
    // 敵人只要往「步數更小」的鄰格走，就能繞過牆壁追到玩家。
    void buildDistanceField(int targetTx, int targetTy);
    int distanceAt(int tx, int ty) const;

    // ---- 檔頭資料 ----
    std::string name, title, music = "city", bossKind;
    int theme = 0;  // 0 庇護所 1 城市 2 實驗室 3 工廠 4 時間核心
    std::vector<MapExit> exits;
    std::vector<std::string> npcIds;   // 依 N 出現順序（由上到下、由左到右）
    std::vector<std::string> signs;    // 依 ? 出現順序
    int w = 0, h = 0;
    std::vector<std::string> grid;
    float time = 0;

private:
    bool gates[3] = {false, false, false};
    std::vector<char> pressed;   // 每格壓力板是否被踩
    std::vector<int> dist;
    int distTx = -1, distTy = -1;
};
