// PlayScene 的 HUD 繪製（獨立成一個檔案，讓 PlayScene.cpp 專心處理流程）
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "Config.h"
#include "Draw.h"
#include "Game.h"
#include "PlayScene.h"

using namespace draw;

void PlayScene::drawHUD() {
    const Assets& a = game.assets;
    PlayerData& d = game.progress.player;
    Player& pl = world.player;

    // ---------- 左上：頭像、生命、能量、經驗 ----------
    float x = 24, y = 20;
    draw::panel(x, y, 96, 96, hex(HERO), 0.85f);
    ALLEGRO_BITMAP* portrait = a.bmp("portraits/hero");
    if (portrait) {
        // 只取立繪上半部的臉（正方形區域）
        float bw = (float)al_get_bitmap_width(portrait);
        float side = bw * 0.62f;
        al_draw_scaled_bitmap(portrait, bw * 0.12f, bw * 0.06f, side, side, x + 4, y + 4, 88, 88, 0);
    } else {
        draw::hero(a.bmp("sprites/hero"), 0, x + 48, y + 88, false, al_map_rgb(255, 255, 255), 2.5f);
    }
    text(a.number, hex(GOLD), x + 48, y + 98, ALLEGRO_ALIGN_CENTRE, "LV " + std::to_string(d.level));

    float bx = x + 112;
    float hpRatio = d.hp / d.maxHp;
    unsigned hpColor = hpRatio < 0.3f ? DANGER : 0xE96F6F;
    bar(bx, y + 6, 300, 20, hpRatio, hex(hpColor), hex(0x2A1418));
    char buf[64];
    std::snprintf(buf, sizeof buf, "%d / %d", (int)std::ceil(d.hp), (int)d.maxHp);
    textShadow(a.number, hex(WHITE), bx + 8, y + 4, 0, buf);
    bar(bx, y + 34, 240, 12, d.energy / d.maxEnergy, hex(TIME), hex(0x10262A));
    bar(bx, y + 54, 240, 5, (float)d.exp / d.expToNext(), hex(GOLD), hex(0x2A2414));

    // 殘影時間軸：顯示目前記錄了幾秒（這就是殘影會重播的長度）
    float tlx = bx, tly = y + 70, tlw = 240;
    float fill = (float)world.recorder.size() / world.recorder.getCapacity();
    al_draw_filled_rectangle(tlx, tly, tlx + tlw, tly + 14, hex(0x0B1821, 0.9f));
    al_draw_filled_rectangle(tlx, tly, tlx + tlw * fill, tly + 14, hex(TIME, world.recorder.canSummon() ? 0.45f : 0.18f));
    for (int i = 1; i < cfg::ECHO_SECONDS; i++) {
        float mx = tlx + tlw * i / cfg::ECHO_SECONDS;
        al_draw_line(mx, tly, mx, tly + 14, hex(TIME, 0.5f), 1);
    }
    al_draw_rectangle(tlx, tly, tlx + tlw, tly + 14, hex(TIME, 0.7f), 1);
    for (auto& e : world.echoes)
        if (e->isActive()) glow(a.bmp("fx/glow"), tlx + tlw, tly + 7, 30, hex(TIME, 0.8f));
    text(a.small, hex(TIME), tlx + tlw + 10, tly - 6, 0, "TIMELINE " + std::to_string(cfg::ECHO_SECONDS) + "s");

    // 狀態效果
    float sx = bx + 320;
    if (pl.slowTimer > 0) { text(a.small, hex(ANOMALY), sx, y + 30, 0, "SLOWED"); sx += 110; }
    if (pl.aegisTimer > 0) { text(a.small, hex(0x6AA8FF), sx, y + 30, 0, "AEGIS"); sx += 90; }
    if (world.riftTimer > 0) text(a.small, hex(ANOMALY), sx, y + 30, 0, "RIFT");

    // ---------- 右上：碎片、地區、任務 ----------
    float rx = cfg::SCREEN_W - 24;
    sprite(a.bmp("sprites/tileset"), 240, 64, 16, 16, rx - 190, 18, false, al_map_rgb(255, 255, 255), 2.2f);
    textShadow(a.number, hex(0xB8FF6A), rx - 150, 24, 0, std::to_string(d.shards));
    if (!challenge() && !world.bossFight) {
        // 目前追蹤的主線任務（打 Boss 時隱藏，讓出位置給血條）
        for (int q = Q_MAIN_TALK; q <= Q_MAIN_CORE; q++) {
            if (game.progress.quest[q] != QUEST_ACTIVE) continue;
            textShadow(a.small, hex(GOLD), rx, 64, ALLEGRO_ALIGN_RIGHT, questInfo(q).title);
            wrapped(a.small, hex(0xC8D8DC), rx - 330, 92, 330, 26, questInfo(q).desc);
            break;
        }
    } else if (challenge()) {
        int t = (int)rushTime;
        std::snprintf(buf, sizeof buf, "BOSS RUSH  %d / 4   %02d:%02d", rushIndex + 1, t / 60, t % 60);
        textShadow(a.small, hex(GOLD), rx, 64, ALLEGRO_ALIGN_RIGHT, buf);
    }

    if (showMinimap && !world.bossFight) drawMinimap();
    if (world.boss && world.boss->alive) drawBossBar();
    drawSkillBar();

    // 互動提示
    if (!world.interactText.empty() && !panel) {
        float w = al_get_text_width(a.medium, tr(world.interactText).c_str()) + 40.0f;
        float iy = cfg::SCREEN_H - 170;
        al_draw_filled_rounded_rectangle(cfg::SCREEN_W / 2.0f - w / 2, iy, cfg::SCREEN_W / 2.0f + w / 2, iy + 44, 6, 6,
                                         hex(0x0B1821, 0.85f));
        al_draw_rounded_rectangle(cfg::SCREEN_W / 2.0f - w / 2, iy, cfg::SCREEN_W / 2.0f + w / 2, iy + 44, 6, 6, hex(GOLD), 2);
        text(a.medium, hex(GOLD), cfg::SCREEN_W / 2.0f, iy + 4, ALLEGRO_ALIGN_CENTRE, world.interactText);
    }

    // 新遊戲的操作教學
    if (hintTimer > 0 && !panel && world.map.name == "hub") {
        float k = std::min(1.0f, hintTimer);
        float hy = cfg::SCREEN_H - 232;   // 技能列上方，不要擋住畫面中央的主角
        draw::panel(cfg::SCREEN_W / 2.0f - 400, hy, 800, 110, hex(TIME), 0.75f * k);
        text(a.small, hex(WHITE, k), cfg::SCREEN_W / 2.0f, hy + 14, ALLEGRO_ALIGN_CENTRE,
             "WASD Move / Face   Left Click Attack   Right Click Parry   Space Dash");
        text(a.small, hex(WHITE, k), cfg::SCREEN_W / 2.0f, hy + 44, ALLEGRO_ALIGN_CENTRE,
             "Q Shockwave   E Summon Echo   R Time Rift   F Interact   I Inventory   L Quests");
        if (game.progress.quest[Q_MAIN_TALK] == QUEST_ACTIVE)
            text(a.small, hex(GOLD, k), cfg::SCREEN_W / 2.0f, hy + 74, ALLEGRO_ALIGN_CENTRE, "Talk to Elder Iris to begin.");
        else
            text(a.small, hex(GOLD, k), cfg::SCREEN_W / 2.0f, hy + 74, ALLEGRO_ALIGN_CENTRE, "Step into the Time Gate when you are ready.");
    }

    if (showFps) text(a.number, hex(0x7CFF9A), cfg::SCREEN_W - 10, cfg::SCREEN_H - 30, ALLEGRO_ALIGN_RIGHT,
                      std::to_string((int)game.fps) + " FPS");
}

// 下方技能列：每格顯示按鍵、圖示與冷卻
void PlayScene::drawSkillBar() {
    const Assets& a = game.assets;
    PlayerData& d = game.progress.player;
    Player& pl = world.player;
    struct Slot {
        const char* key;
        const char* label;
        float cooldown;   // 0 = 可用；0~1 = 冷卻比例
        bool usable;
        unsigned color;
        int count;        // -1 = 不顯示數量
    };
    float cdMul = pl.cooldownMul();
    float shockCost = cfg::SHOCKWAVE_COST - (d.relics[RELIC_OVERCLOCK_COIL] ? 10.0f : 0.0f);
    Slot slots[] = {
        {"LMB", weaponInfo(d.weapon).name, 0, true, HERO, -1},
        {"SPACE", "Dash", pl.dashCharges > 0 ? 0 : std::max(0.0f, pl.dashCooldown / cfg::DASH_COOLDOWN), pl.dashCharges > 0, TIME, d.relics[RELIC_PHASE_ENGINE] ? pl.dashCharges : -1},
        {"RMB", "Parry", std::max(0.0f, pl.parryCooldown / cfg::PARRY_COOLDOWN), true, GOLD, -1},
        {"Q", "Shockwave", std::max(0.0f, pl.skillCooldown / cfg::SHOCKWAVE_COOLDOWN), d.energy >= shockCost, 0x9FF8EC, -1},
        {"E", "Echo", std::max(0.0f, pl.echoCooldown / cfg::ECHO_COOLDOWN), d.energy >= cfg::ECHO_ENERGY_COST && world.recorder.canSummon(), TIME, -1},
        {"R", "Time Rift", 1.0f - pl.rift / 100.0f, pl.rift >= 100, ANOMALY, -1},
        {"H", "Repair", 0, d.items[ITEM_REPAIR_KIT] > 0, 0x7CFF9A, d.items[ITEM_REPAIR_KIT]},
    };
    (void)cdMul;
    const char* icons[] = {"", "fx/trace", "fx/ring", "fx/magic", "fx/twirl", "fx/symbol", "fx/glow"};
    int n = 7;
    float size = 64, gap = 12;
    float total = n * size + (n - 1) * gap;
    float x0 = cfg::SCREEN_W / 2.0f - total / 2, y0 = cfg::SCREEN_H - 100;
    for (int i = 0; i < n; i++) {
        const Slot& s = slots[i];
        float x = x0 + i * (size + gap);
        bool ready = s.cooldown <= 0.001f && s.usable;
        al_draw_filled_rounded_rectangle(x, y0, x + size, y0 + size, 6, 6, hex(0x0B1821, 0.85f));
        if (i == 0) drawWeaponIcon(game, d.weapon, x + size / 2, y0 + size / 2, d.weapon == WEAPON_GUN ? 2.4f : 1.5f);
        else if (i == 6) drawItemIcon(game, ITEM_REPAIR_KIT, x + size / 2, y0 + size / 2, 2.4f);
        else glow(a.bmp(icons[i]), x + size / 2, y0 + size / 2, size * 0.9f, hex(s.color, ready ? 0.95f : 0.35f),
                  i == 5 ? (float)al_get_time() : 0);
        if (s.cooldown > 0.001f) {
            // 冷卻遮罩：由上往下縮短
            float h = size * std::min(1.0f, s.cooldown);
            al_draw_filled_rectangle(x + 2, y0 + size - h, x + size - 2, y0 + size - 2, hex(0x000000, 0.55f));
        }
        al_draw_rounded_rectangle(x, y0, x + size, y0 + size, 6, 6, hex(ready ? s.color : 0x40505A), ready ? 2.0f : 1.0f);
        text(a.small, hex(WHITE), x + size / 2, y0 + size + 2, ALLEGRO_ALIGN_CENTRE, s.key);
        if (s.count >= 0) textShadow(a.number, hex(WHITE), x + size - 6, y0 + 2, ALLEGRO_ALIGN_RIGHT, std::to_string(s.count));
    }
}

void PlayScene::drawBossBar() {
    const Assets& a = game.assets;
    Boss& b = *world.boss;
    // 放在畫面最上方中間（左上的生命條和右上的碎片數之間），讓出空間給高大的 Boss
    float w = 500, x = cfg::SCREEN_W / 2.0f - w / 2, y = 50;
    textShadow(a.medium, hex(DANGER), cfg::SCREEN_W / 2.0f, y - 42, ALLEGRO_ALIGN_CENTRE, b.name());
    bar(x, y, w, 14, b.hp / b.maxHp, hex(b.shieldUp() ? ANOMALY : DANGER), hex(0x2A1418));
    // 階段分隔線
    float marks[2] = {b.kind == BOSS_CHRONOS ? 0.66f : 0.5f, 0.33f};
    int count = b.kind == BOSS_CHRONOS ? 2 : 1;
    for (int i = 0; i < count; i++) al_draw_line(x + w * marks[i], y - 3, x + w * marks[i], y + 17, hex(WHITE, 0.8f), 2);
    if (b.shieldUp()) text(a.small, hex(ANOMALY), cfg::SCREEN_W / 2.0f, y + 16, ALLEGRO_ALIGN_CENTRE,
                           "SHIELDED - strike two nodes at the same time");
    else if (b.vulnerable > 0) text(a.small, hex(TIME), cfg::SCREEN_W / 2.0f, y + 16, ALLEGRO_ALIGN_CENTRE, "VULNERABLE!");
    else if (b.stun > 0) text(a.small, hex(GOLD), cfg::SCREEN_W / 2.0f, y + 16, ALLEGRO_ALIGN_CENTRE, "STAGGERED!");
}

// 右上小地圖：每格畫成 3x3 像素
void PlayScene::drawMinimap() {
    const TileMap& m = world.map;
    float cell = 3;
    float w = std::min(m.w * cell, 240.0f), h = std::min(m.h * cell, 150.0f);
    float x = cfg::SCREEN_W - 24 - w, y = 180;   // 放在任務說明下方
    al_draw_filled_rectangle(x - 4, y - 4, x + w + 4, y + h + 4, hex(0x0B1821, 0.75f));
    // 地圖比框大時，以玩家為中心捲動
    int ptx = (int)(world.player.x / cfg::TILE), pty = (int)(world.player.y / cfg::TILE);
    int cols = (int)(w / cell), rows = (int)(h / cell);
    int ox = std::clamp(ptx - cols / 2, 0, std::max(0, m.w - cols));
    int oy = std::clamp(pty - rows / 2, 0, std::max(0, m.h - rows));
    for (int ty = 0; ty < rows; ty++)
        for (int tx = 0; tx < cols; tx++) {
            int gx = ox + tx, gy = oy + ty;
            if (!m.inside(gx, gy)) continue;
            char c = m.at(gx, gy);
            unsigned color = 0;
            if (m.isWallLike(gx, gy)) color = 0x3A5058;
            else if (c == '~') color = 0x5A2A20;
            else if (c >= 'X' && c <= 'Z') color = TIME;
            else if (c == 'S' || c == 'T') color = GOLD;
            else continue;
            al_draw_filled_rectangle(x + tx * cell, y + ty * cell, x + tx * cell + cell, y + ty * cell + cell, hex(color));
        }
    auto dot = [&](float wx, float wy, unsigned c, float r) {
        float mx = x + (wx / cfg::TILE - ox) * cell, my = y + (wy / cfg::TILE - oy) * cell;
        if (mx < x || my < y || mx > x + w || my > y + h) return;
        al_draw_filled_circle(mx, my, r, hex(c));
    };
    for (auto& e : world.enemies)
        if (e->alive && e->isEnemyLike()) dot(e->x, e->y, ENEMY, 1.5f);
    for (auto& c : world.chests)
        if (!c.opened) dot(c.x, c.y, GOLD, 2);
    for (auto& n : world.npcs) dot(n.x, n.y, 0x7CFF9A, 2);
    dot(world.player.x, world.player.y, WHITE, 2.5f);
    al_draw_rectangle(x - 4, y - 4, x + w + 4, y + h + 4, hex(TIME, 0.5f), 1);
}
