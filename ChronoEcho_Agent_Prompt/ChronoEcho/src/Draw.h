#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <string>
#include "Lang.h"

// 繪圖小工具與統一色盤（見 ART_DIRECTION.md）
// 注意：Allegro 預設使用「預乘 alpha」，半透明顏色請用 col()，它會幫你乘好。
namespace draw {

ALLEGRO_COLOR col(int r, int g, int b, float a = 1.0f);  // 0~255 + 不透明度 0~1
ALLEGRO_COLOR hex(unsigned rgb, float a = 1.0f);         // 例如 hex(0x78F4DF)
ALLEGRO_COLOR withAlpha(ALLEGRO_COLOR c, float a);       // 改變顏色的不透明度
ALLEGRO_COLOR lerp(ALLEGRO_COLOR a, ALLEGRO_COLOR b, float t);

// 色盤
extern const unsigned BG, ENV, TIME, HERO, ENEMY, ANOMALY, GOLD, WHITE, DANGER;

// 混合模式
void additive();   // 疊加光（光暈、殘影）
void normal();     // 恢復一般混合

// 介面元件
void panel(float x, float y, float w, float h, ALLEGRO_COLOR border, float alpha = 0.88f);
void bar(float x, float y, float w, float h, float ratio, ALLEGRO_COLOR fill, ALLEGRO_COLOR back);
void text(ALLEGRO_FONT* f, ALLEGRO_COLOR c, float x, float y, int align, const std::string& s);
void textShadow(ALLEGRO_FONT* f, ALLEGRO_COLOR c, float x, float y, int align, const std::string& s);
int lineCount(ALLEGRO_FONT* f, float maxW, const std::string& s);   // 自動換行後會有幾行（用來決定框的高度）
void wrapped(ALLEGRO_FONT* f, ALLEGRO_COLOR c, float x, float y, float maxW, float lineH,
             const std::string& s, int maxChars = -1);  // maxChars：打字機效果用

// 圖片
void sprite(ALLEGRO_BITMAP* sheet, int sx, int sy, int sw, int sh, float x, float y,
            bool flip = false, ALLEGRO_COLOR tint = al_map_rgb(255, 255, 255), float scale = 1.0f);
void glow(ALLEGRO_BITMAP* tex, float x, float y, float size, ALLEGRO_COLOR c, float angle = 0);

// 從「格子圖」(atlas) 畫第 row 列第 col 格。所有格子都是 cellSize x cellSize 的正方形。
// (x, footY) 是格子「底邊中心」要放的位置（角色的腳底）；scale = 1 素材像素等於幾個世界像素。
void cell(ALLEGRO_BITMAP* atlas, int cellSize, int col, int row, float x, float footY, float scale,
          bool flip = false, ALLEGRO_COLOR tint = al_map_rgb(255, 255, 255));

// 主角的第 frame 格（0-3 待機、4-7 跑步、8-9 揮劍、10 衝刺、11 受傷），腳底在 (x, footY)
void hero(ALLEGRO_BITMAP* sheet, int frame, float x, float footY, bool flip = false,
          ALLEGRO_COLOR tint = al_map_rgb(255, 255, 255), float scale = 2.0f / 3.0f);

}  // namespace draw
