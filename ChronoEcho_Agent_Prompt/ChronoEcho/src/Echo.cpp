#include "Echo.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "Draw.h"
#include "Game.h"
#include "World.h"

Echo::Echo(std::vector<EchoFrame> f, int loops) : frames(std::move(f)), loopsLeft(loops) {
    if (!frames.empty()) {
        x = frames[0].x;
        y = frames[0].y;
    }
}

void Echo::update(World& w, float dt) {
    if (frames.empty()) { alive = false; return; }
    if (fading) {
        fade -= dt * 3.0f;
        if (fade <= 0) alive = false;
        return;
    }

    // 每個邏輯影格重播一筆資料（固定 60 FPS，所以速度和當初錄的時候一樣）
    const EchoFrame& f = current();
    x = f.x;
    y = f.y;
    if (f.action == ACT_ATTACK) w.weaponAttack(x, centerY(), f.aim, f.weapon, f.combo, true);
    else if (f.action == ACT_SKILL) w.shockwave(x, centerY(), true);
    else if (f.action == ACT_DASH) w.fx.ring(x, y - 4, 2, 12, 0.2f, draw::hex(draw::TIME), 1);

    trailTimer -= dt;
    if (trailTimer <= 0) {
        trailTimer = 0.08f;
        w.fx.particles.push_back({x + (std::rand() % 9 - 4.0f), y - (float)(std::rand() % 14), 0, -12, 0.6f, 0.6f,
                                  0.8f, draw::hex(draw::TIME, 0.8f), 0, 0.5f});
    }

    index++;
    if (index >= frames.size()) {
        if (loopsLeft > 1) {
            loopsLeft--;
            index = 0;
            w.fx.ring(x, centerY(), 2, 18, 0.3f, draw::hex(draw::TIME), 2);
        } else {
            fading = true;
            w.fx.burst(x, centerY(), 14, draw::hex(draw::TIME), 40, 1.5f, 0.5f);
        }
    }
}

void Echo::draw(World& w) {
    if (frames.empty()) return;
    const Assets& a = w.game.assets;
    const EchoFrame& f = current();
    float pulse = 0.5f + 0.15f * std::sin(w.time * 10);
    al_draw_filled_ellipse(x, y, 6, 2.5f, draw::hex(draw::TIME, 0.25f * fade));
    // 半透明青色的主角圖：先正常畫一層淡的，再疊加一層發光
    draw::sprite(a.bmp("sprites/hero"), f.animFrame * 16, 0, 16, 16, x - 8, y - 16, f.facing < 0,
                 draw::hex(0x9FF8EC, 0.45f * fade));
    draw::additive();
    draw::sprite(a.bmp("sprites/hero"), f.animFrame * 16, 0, 16, 16, x - 8, y - 16, f.facing < 0,
                 draw::hex(draw::TIME, pulse * fade));
    draw::normal();
    draw::glow(a.bmp("fx/glow"), x, centerY(), 30, draw::hex(draw::TIME, 0.3f * fade));

    // 剩餘時間的小圓弧
    float remain = 1.0f - (float)index / frames.size();
    al_draw_arc(x, y - 20, 4, -1.5708f, remain * 6.2832f, draw::hex(draw::TIME, 0.8f * fade), 1);
}
