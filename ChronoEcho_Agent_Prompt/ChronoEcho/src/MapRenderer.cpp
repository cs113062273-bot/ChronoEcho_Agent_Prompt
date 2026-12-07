#include "MapRenderer.h"
#include <allegro5/allegro_primitives.h>
#include <cmath>
#include "Config.h"
#include "Draw.h"
#include "Game.h"
#include "World.h"

static const MapTheme THEMES[5] = {
    // background, floor,   wall,     wallTop,  light,    hazard,   vignette
    {0x0E1418, 0xFFE8D0, 0xFFF0DC, 0x161C20, 0xFFD27A, 0x3A8AFF, 0x0A0806},   // 0 庇護所：溫暖金色
    {0x0B1821, 0xC8F0E4, 0xBCE6DA, 0x0F1C22, 0x78F4DF, 0x3FBF7A, 0x02100E},   // 1 沉寂之城：青綠
    {0x120E1E, 0xD8C8FF, 0xCCBCFF, 0x150F24, 0xB49AEB, 0x9A5AFF, 0x0A0414},   // 2 禁忌實驗室：紫
    {0x1A0E08, 0xFFCDB0, 0xFFC8A8, 0x201410, 0xFF8A3A, 0xFF6A1A, 0x140600},   // 3 熔火工廠：橘
    {0x05070F, 0xBCCCFF, 0xB4C8FF, 0x0C1020, 0x78F4DF, 0x050812, 0x000004},   // 4 時間核心：星空
};

const MapTheme& mapTheme(int theme) { return THEMES[(theme < 0 || theme > 4) ? 0 : theme]; }

// 每一格固定的「隨機」數，讓地板花紋每次畫都一樣
static unsigned tileHash(int x, int y) {
    unsigned h = (unsigned)(x * 73856093) ^ (unsigned)(y * 19349663);
    h ^= h >> 13;
    h *= 0x5bd1e995;
    return h ^ (h >> 15);
}

static ALLEGRO_COLOR tintOf(unsigned rgb) { return draw::hex(rgb); }

static void drawFloorTile(ALLEGRO_BITMAP* tiles, int tx, int ty, ALLEGRO_COLOR tint) {
    unsigned h = tileHash(tx, ty) % 100;
    int sx, sy;
    if (h < 55) { sx = 16; sy = 48; }
    else if (h < 70) { sx = 0; sy = 48; }
    else if (h < 82) { sx = 32; sy = 48; }
    else if (h < 90) { sx = 48; sy = 48; }
    else if (h < 95) { sx = 0; sy = 64; }
    else { sx = 32; sy = 64; }
    draw::sprite(tiles, sx, sy, 16, 16, (float)tx * cfg::TILE, (float)ty * cfg::TILE, false, tint);
}

void drawGround(World& w, int tx0, int ty0, int tx1, int ty1) {
    const TileMap& map = w.map;
    const MapTheme& th = mapTheme(map.theme);
    const Assets& a = w.game.assets;
    ALLEGRO_BITMAP* tiles = a.bmp("sprites/tileset");
    ALLEGRO_COLOR floorTint = tintOf(th.floorTint);
    float t = map.time;

    for (int ty = ty0; ty <= ty1; ty++) {
        for (int tx = tx0; tx <= tx1; tx++) {
            if (!map.inside(tx, ty)) continue;
            char c = map.at(tx, ty);
            float px = (float)tx * cfg::TILE, py = (float)ty * cfg::TILE;
            if (c == '#' || c == '%') continue;   // 牆在 Y-sort 階段畫

            if (c == '~') {
                // 危險池：時間核心是虛空（星星），其他章節是會流動的液體
                if (map.theme == 4) {
                    al_draw_filled_rectangle(px, py, px + 16, py + 16, draw::hex(0x03040A));
                    unsigned h = tileHash(tx, ty);
                    float tw = 0.5f + 0.5f * std::sin(t * 2 + h % 10);
                    al_draw_filled_rectangle(px + h % 13, py + (h >> 4) % 13, px + h % 13 + 1, py + (h >> 4) % 13 + 1,
                                             draw::hex(0xCFE0FF, 0.4f + 0.6f * tw));
                } else {
                    float wave = 0.5f + 0.5f * std::sin(t * 2.5f + tx * 0.7f + ty * 0.5f);
                    al_draw_filled_rectangle(px, py, px + 16, py + 16,
                                             draw::lerp(draw::hex(th.hazard), draw::hex(0x000000), 0.35f - 0.15f * wave));
                    if (tileHash(tx, ty) % 4 == 0) {
                        float bx = px + tileHash(tx, ty) % 12 + 2, by = py + 8 + std::sin(t * 3 + tx) * 3;
                        al_draw_filled_circle(bx, by, 1.2f, draw::hex(0xFFFFFF, 0.25f + 0.2f * wave));
                    }
                }
                // 和地板相鄰的邊緣
                if (map.at(tx, ty - 1) != '~' && !map.isWallLike(tx, ty - 1))
                    al_draw_filled_rectangle(px, py, px + 16, py + 2, draw::hex(0x000000, 0.5f));
                continue;
            }

            drawFloorTile(tiles, tx, ty, floorTint);

            if (c == ',') {
                if (map.theme == 1 || map.theme == 2)
                    draw::sprite(tiles, 64, 64, 16, 16, px, py, tileHash(tx, ty) % 2 == 0,
                                 map.theme == 2 ? draw::col(190, 140, 255) : draw::col(140, 220, 150));
                else
                    draw::sprite(a.bmp("fx/scorch"), 0, 0, 64, 64, px, py, false, draw::col(0, 0, 0, 0.5f), 0.25f);
            } else if (c == '<' || c == '>') {
                al_draw_filled_rectangle(px, py + 2, px + 16, py + 14, draw::hex(0x1A1A1E));
                float dir = c == '>' ? 1.0f : -1.0f;
                float off = std::fmod(t * 45.0f * dir, 8.0f);
                if (off < 0) off += 8;
                for (int i = -1; i < 3; i++) {
                    float cx = px + i * 8 + off;
                    if (cx < px || cx > px + 14) continue;
                    al_draw_line(cx, py + 5, cx + 3 * dir, py + 8, draw::hex(0xFFB040, 0.8f), 1);
                    al_draw_line(cx + 3 * dir, py + 8, cx, py + 11, draw::hex(0xFFB040, 0.8f), 1);
                }
                al_draw_line(px, py + 2.5f, px + 16, py + 2.5f, draw::hex(0x50505A), 1);
                al_draw_line(px, py + 13.5f, px + 16, py + 13.5f, draw::hex(0x50505A), 1);
            } else if (c == '^') {
                al_draw_filled_rectangle(px + 2, py + 3, px + 14, py + 13, draw::hex(0x15100C));
                for (int i = 0; i < 4; i++)
                    al_draw_line(px + 3, py + 4.5f + i * 2.5f, px + 13, py + 4.5f + i * 2.5f, draw::hex(0x4A3A30), 1);
                if (map.ventWarning(tx, ty))
                    al_draw_filled_rectangle(px + 2, py + 3, px + 14, py + 13,
                                             draw::hex(0xFF6A1A, 0.3f + 0.3f * std::sin(t * 40)));
            } else if (c == '|') {
                al_draw_filled_rectangle(px + 6, py, px + 10, py + 2, draw::hex(0x3A3A48));
                al_draw_filled_rectangle(px + 6, py + 14, px + 10, py + 16, draw::hex(0x3A3A48));
                al_draw_filled_circle(px + 8, py + 1, 1, draw::hex(map.laserOn(tx, ty) ? draw::DANGER : 0x553333));
            } else if (c >= 'a' && c <= 'c') {
                static const unsigned groupColor[3] = {draw::TIME, draw::GOLD, draw::ANOMALY};
                bool down = map.platePressed(tx, ty);
                ALLEGRO_COLOR gc = draw::lerp(draw::hex(groupColor[c - 'a']), draw::hex(0xFFFFFF), 0.3f);
                draw::sprite(tiles, 128, down ? 48 : 32, 16, 16, px, py, false, gc);
                if (down) draw::glow(a.bmp("fx/glow"), px + 8, py + 8, 26, draw::hex(groupColor[c - 'a'], 0.6f));
            } else if (c >= 'A' && c <= 'C') {
                // 已開啟的閘門：地上留一個框
                al_draw_rectangle(px + 1, py + 1, px + 15, py + 15, draw::hex(0x78F4DF, 0.2f), 1);
            } else if (c >= 'X' && c <= 'Z') {
                bool open = true;
                for (const MapExit& e : map.exits)
                    if (e.id == c && !e.needFlag.empty() && !w.progress().has(e.needFlag)) open = false;
                if (w.boss && w.boss->alive) open = false;
                unsigned col = open ? draw::TIME : 0x803040;
                draw::glow(a.bmp("fx/twirl"), px + 8, py + 8, 26, draw::hex(col, open ? 0.8f : 0.4f), t * 2);
                draw::glow(a.bmp("fx/ring"), px + 8, py + 8, 20, draw::hex(col, 0.6f), -t);
            }
        }
    }
}

bool isTallTile(const TileMap& map, int tx, int ty) {
    if (!map.inside(tx, ty)) return false;
    char c = map.at(tx, ty);
    return c == '#' || c == '%' || (c >= 'A' && c <= 'C' && !map.gateOpen(c - 'A')) || map.isTallDecor(c) ||
           c == 'S' || c == 'T' || c == '?';
}

void drawTallTile(World& w, int tx, int ty) {
    const TileMap& map = w.map;
    const MapTheme& th = mapTheme(map.theme);
    const Assets& a = w.game.assets;
    ALLEGRO_BITMAP* tiles = a.bmp("sprites/tileset");
    char c = map.at(tx, ty);
    float px = (float)tx * cfg::TILE, py = (float)ty * cfg::TILE;
    float t = map.time;
    int frame = (int)(t / 0.5f) % 2;

    auto isWall = [&](int x, int y) { return map.isWallLike(x, y); };

    if (c == '#' || c == '%' || (c >= 'A' && c <= 'C')) {
        bool gate = c >= 'A' && c <= 'C';
        bool faceVisible = !isWall(tx, ty + 1);
        ALLEGRO_COLOR top = draw::hex(th.wallTop);
        ALLEGRO_COLOR edge = draw::lerp(draw::hex(th.wallTint), draw::hex(0x3A5058), 0.7f);
        if (faceVisible) {
            if (gate) {
                // 能量閘門
                static const unsigned groupColor[3] = {draw::TIME, draw::GOLD, draw::ANOMALY};
                unsigned gc = groupColor[c - 'A'];
                al_draw_filled_rectangle(px, py, px + 16, py + 16, draw::hex(0x0A1014));
                for (int i = 0; i < 4; i++) {
                    float flick = 0.6f + 0.4f * std::sin(t * 9 + i * 1.7f + tx);
                    al_draw_filled_rectangle(px + 1, py + 2 + i * 4, px + 15, py + 3 + i * 4, draw::hex(gc, flick));
                }
                al_draw_rectangle(px + 0.5f, py + 0.5f, px + 15.5f, py + 15.5f, draw::hex(gc, 0.8f), 1);
            } else {
                unsigned h = tileHash(tx, ty) % 100;
                int sx = 80, sy = 0;
                if (h < 15) sx = 64;
                else if (h < 23) sx = 48;
                else if (h < 30) sx = 96;
                else if (h < 36) { sx = 64; sy = 16; }
                draw::sprite(tiles, sx, sy, 16, 16, px, py, false, draw::hex(th.wallTint));
                if (c == '%') {
                    // 隱藏牆：細微的裂痕提示
                    al_draw_line(px + 4, py + 4, px + 8, py + 9, draw::hex(0x000000, 0.6f), 1);
                    al_draw_line(px + 8, py + 9, px + 6, py + 14, draw::hex(0x000000, 0.6f), 1);
                    al_draw_line(px + 8, py + 9, px + 12, py + 11, draw::hex(0x000000, 0.6f), 1);
                }
            }
            // 牆頂（往上畫半格，製造高度感）
            al_draw_filled_rectangle(px, py - 8, px + 16, py, top);
        } else {
            al_draw_filled_rectangle(px, py - 8, px + 16, py + 8, top);
        }
        // 和地板相鄰的牆頂邊緣亮線
        float bottom = faceVisible ? py : py + 8;
        if (!isWall(tx, ty - 1)) al_draw_line(px, py - 7.5f, px + 16, py - 7.5f, edge, 1);
        if (!isWall(tx - 1, ty)) al_draw_line(px + 0.5f, py - 8, px + 0.5f, bottom, edge, 1);
        if (!isWall(tx + 1, ty)) al_draw_line(px + 15.5f, py - 8, px + 15.5f, bottom, edge, 1);
        if (faceVisible) al_draw_line(px, py - 0.5f, px + 16, py - 0.5f, draw::hex(0x000000, 0.6f), 1);
        return;
    }

    // ---- 實心裝飾 ----
    al_draw_filled_ellipse(px + 8, py + 14, 7, 2.5f, draw::col(0, 0, 0, 0.4f));
    switch (c) {
    case 'p': {  // 培養槽（16x32）
        int podX = map.theme == 3 ? 32 : (map.theme == 2 ? 64 : 0);
        draw::sprite(tiles, podX + frame * 16, 80, 16, 32, px, py - 16);
        break;
    }
    case 'k': draw::sprite(tiles, 192, 56, 16, 24, px, py - 8, false, draw::hex(th.wallTint)); break;
    case 't': draw::sprite(tiles, 224 + frame * 16, 32, 16, 16, px, py); break;
    case '*': draw::sprite(tiles, (map.theme == 2 ? 224 : 192) + frame * 16, 16, 16, 16, px, py - 2); break;
    case 'S':   // 存檔點：時間錨（props.png 第 0 列，6 格循環）
        draw::glow(a.bmp("fx/glow"), px + 8, py - 4, 34, draw::hex(draw::TIME, 0.25f + 0.1f * std::sin(t * 3)));
        draw::cell(a.bmp("sprites/props"), cfg::PROP_CELL, (int)(t * 6) % 6, 0, px + 8, py + 15, cfg::SPRITE_SCALE);
        break;
    case 'T':
        draw::sprite(tiles, 112, 80, 32, 32, px - 8, py - 16);
        draw::glow(a.bmp("fx/twirl"), px + 8, py - 2, 30, draw::hex(draw::TIME, 0.8f), t * 1.5f);
        draw::glow(a.bmp("fx/magic"), px + 8, py - 2, 24, draw::hex(draw::GOLD, 0.5f), -t);
        break;
    case '?':   // 告示牌：古書（props.png 第 2 列，6 格循環）
        draw::cell(a.bmp("sprites/props"), cfg::PROP_CELL, (int)(t * 5) % 6, 2, px + 8, py + 15, cfg::SPRITE_SCALE);
        break;
    default: break;
    }
}

void drawOverlay(World& w, int tx0, int ty0, int tx1, int ty1) {
    const TileMap& map = w.map;
    const Assets& a = w.game.assets;
    for (int ty = ty0; ty <= ty1; ty++)
        for (int tx = tx0; tx <= tx1; tx++) {
            float px = (float)tx * cfg::TILE, py = (float)ty * cfg::TILE;
            if (map.laserOn(tx, ty)) {
                float flick = 0.7f + 0.3f * std::sin(map.time * 50 + ty);
                draw::additive();
                al_draw_line(px + 8, py, px + 8, py + 16, draw::hex(draw::DANGER, 0.6f * flick), 5);
                al_draw_line(px + 8, py, px + 8, py + 16, draw::hex(0xFFE0E0, flick), 1.5f);
                draw::normal();
            }
            if (map.ventFiring(tx, ty)) {
                for (int i = 0; i < 3; i++) {
                    float fy = py + 8 - i * 7 - std::fmod(map.time * 40 + i * 5, 7.0f);
                    draw::glow(a.bmp("fx/glow"), px + 8 + std::sin(map.time * 20 + i) * 2, fy, 18 - i * 3,
                               draw::hex(i == 0 ? 0xFFE080 : 0xFF6A1A, 0.9f));
                }
            }
        }
}

void drawLights(World& w, int tx0, int ty0, int tx1, int ty1) {
    const TileMap& map = w.map;
    const MapTheme& th = mapTheme(map.theme);
    ALLEGRO_BITMAP* glow = w.game.assets.bmp("fx/glow");
    for (int ty = ty0; ty <= ty1; ty++)
        for (int tx = tx0; tx <= tx1; tx++) {
            char c = map.at(tx, ty);
            float cx = tx * cfg::TILE + 8.0f, cy = ty * cfg::TILE + 8.0f;
            switch (c) {
            case '*': draw::glow(glow, cx, cy - 6, 110, draw::hex(map.theme == 2 ? draw::ANOMALY : th.light, 0.45f)); break;
            case 'S': draw::glow(glow, cx, cy - 6, 60, draw::hex(draw::TIME, 0.4f)); break;
            case 'T': draw::glow(glow, cx, cy - 4, 120, draw::hex(draw::TIME, 0.45f)); break;
            case 'p': draw::glow(glow, cx, cy - 8, 50, draw::hex(map.theme == 3 ? 0xFF5050 : (map.theme == 2 ? 0x7CFF6A : 0x5AB0FF), 0.35f)); break;
            case 't': draw::glow(glow, cx, cy, 34, draw::hex(0xB8FF6A, 0.3f)); break;
            case '~':
                if (map.theme != 4 && (tx + ty) % 2 == 0) draw::glow(glow, cx, cy, 44, draw::hex(th.hazard, 0.22f));
                break;
            case 'X': case 'Y': case 'Z': draw::glow(glow, cx, cy, 70, draw::hex(draw::TIME, 0.35f)); break;
            default: break;
            }
            if (map.laserOn(tx, ty)) draw::glow(glow, cx, cy, 30, draw::hex(draw::DANGER, 0.35f));
            if (map.ventFiring(tx, ty)) draw::glow(glow, cx, cy - 6, 60, draw::hex(0xFF7A2A, 0.5f));
        }
    // 主角身上的光
    draw::glow(glow, w.player.x, w.player.centerY(), 90, draw::hex(th.light, 0.12f));
}

void drawVignette(const MapTheme& theme) {
    // 用頂點顏色畫四個梯形：中間透明、邊緣暗
    float W = cfg::SCREEN_W, H = cfg::SCREEN_H, in = 260;
    ALLEGRO_COLOR dark = draw::hex(theme.vignette, 0.75f), clear = draw::hex(theme.vignette, 0.0f);
    auto quad = [&](float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3,
                    ALLEGRO_COLOR c0, ALLEGRO_COLOR c1, ALLEGRO_COLOR c2, ALLEGRO_COLOR c3) {
        ALLEGRO_VERTEX v[4] = {{x0, y0, 0, 0, 0, c0}, {x1, y1, 0, 0, 0, c1},
                               {x2, y2, 0, 0, 0, c2}, {x3, y3, 0, 0, 0, c3}};
        al_draw_prim(v, nullptr, nullptr, 0, 4, ALLEGRO_PRIM_TRIANGLE_FAN);
    };
    quad(0, 0, W, 0, W - in, in * 0.6f, in, in * 0.6f, dark, dark, clear, clear);              // 上
    quad(0, H, in, H - in * 0.6f, W - in, H - in * 0.6f, W, H, dark, clear, clear, dark);      // 下
    quad(0, 0, in, in * 0.6f, in, H - in * 0.6f, 0, H, dark, clear, clear, dark);              // 左
    quad(W, 0, W, H, W - in, H - in * 0.6f, W - in, in * 0.6f, dark, dark, clear, clear);      // 右
}
