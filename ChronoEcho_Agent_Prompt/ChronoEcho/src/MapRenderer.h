#pragma once
// 地圖的繪製（與 TileMap 的資料/碰撞分開，方便理解）
class World;
class TileMap;

// 每個章節的配色
struct MapTheme {
    unsigned background;   // 清除畫面的底色
    unsigned floorTint;    // 地板染色
    unsigned wallTint;     // 牆面染色
    unsigned wallTop;      // 牆頂顏色
    unsigned light;        // 主要燈光顏色
    unsigned hazard;       // 危險池顏色
    unsigned vignette;     // 暗角顏色
};
const MapTheme& mapTheme(int theme);

void drawGround(World& w, int tx0, int ty0, int tx1, int ty1);   // 地板、危險池、輸送帶、壓力板…
bool isTallTile(const TileMap& map, int tx, int ty);             // 需要參與 Y-sort 的格子
void drawTallTile(World& w, int tx, int ty);                     // 牆、閘門、裝飾
void drawOverlay(World& w, int tx0, int ty0, int tx1, int ty1);  // 雷射光束、火焰
void drawLights(World& w, int tx0, int ty0, int tx1, int ty1);   // 疊加光源
void drawVignette(const MapTheme& theme);                        // 螢幕暗角（螢幕座標）
