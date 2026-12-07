#include "Props.h"
#include <allegro5/allegro_primitives.h>
#include <cmath>
#include "Config.h"
#include "Draw.h"
#include "Game.h"
#include "World.h"

// NPC id → 顯示名稱與 npcs.png 的列號
struct NpcLook {
    const char* id;
    const char* name;
    int row;
};
static const NpcLook LOOKS[] = {
    {"iris", "Elder Iris", 0},      {"kai", "Kai", 1},
    {"mina", "Mina", 2},            {"researcher", "Dr. Voss", 3},
    {"worker", "Dorran", 4},        {"watcher", "The Watcher", 5},
    {"bolt", "BOLT-7", -1},
};

Npc::Npc(const std::string& npcId, float px, float py) : id(npcId), name(npcId), spriteRow(0) {
    x = px;
    y = py;
    radius = 5;
    for (const NpcLook& l : LOOKS)
        if (id == l.id) {
            name = l.name;
            spriteRow = l.row;
        }
}

void Npc::update(World& w, float dt) {
    animTime += dt;
    facingLeft = w.player.x < x;   // 面向玩家
}

void Npc::draw(World& w) {
    const Assets& a = w.game.assets;
    al_draw_filled_ellipse(x, y, 6, 2.5f, draw::col(0, 0, 0, 0.45f));
    int frame = (int)(animTime / 0.5f) % 2;
    if (spriteRow >= 0) {
        draw::cell(a.bmp("sprites/npcs"), cfg::CHAR_CELL, frame, spriteRow, x, y, cfg::SPRITE_SCALE, facingLeft);
    } else {
        // 商人 BOLT-7：tileset 的藍色機器人
        draw::sprite(a.bmp("sprites/tileset"), 0, 176 + frame * 16, 16, 16, x - 8, y - 16, facingLeft);
    }
    // 頭上的對話提示
    float bob = std::sin(animTime * 4) * 1.5f;
    al_draw_filled_circle(x, y - 26 + bob, 2, draw::hex(draw::GOLD, 0.9f));
}

Chest::Chest(const std::string& f, const std::string& c, float px, float py) : flag(f), content(c) {
    x = px;
    y = py;
    radius = 6;
}

void Chest::update(World&, float dt) { glowTime += dt; }

void Chest::draw(World& w) {
    const Assets& a = w.game.assets;
    al_draw_filled_ellipse(x, y, 7, 2.5f, draw::col(0, 0, 0, 0.45f));
    int sy = opened ? 64 : 32;
    draw::sprite(a.bmp("sprites/tileset"), 176, sy, 16, 16, x - 8, y - 14);
    if (!opened)
        draw::glow(a.bmp("fx/glow"), x, y - 6, 22 + std::sin(glowTime * 3) * 3, draw::hex(draw::GOLD, 0.35f));
}
