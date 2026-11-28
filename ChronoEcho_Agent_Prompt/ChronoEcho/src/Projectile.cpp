#include "Projectile.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>
#include "Config.h"
#include "Draw.h"
#include "Game.h"
#include "World.h"

Projectile::Projectile(ProjectileKind k, float px, float py, float pvx, float pvy, float dmg, bool player)
    : kind(k), vx(pvx), vy(pvy), damage(dmg), fromPlayer(player) {
    x = px;
    y = py;
    radius = (k == PROJ_ORB) ? 5.0f : 3.0f;
}

static bool alreadyHitTarget(const std::vector<const void*>& list, const void* t) {
    return std::find(list.begin(), list.end(), t) != list.end();
}

void Projectile::update(World& w, float dt) {
    // 敵方子彈在時間裂解中變慢
    float scale = fromPlayer ? 1.0f : w.enemyTimeScale();
    float step = dt * scale;
    age += step;
    life -= step;
    if (life <= 0) { alive = false; return; }

    // 倒轉彈：飛 0.9 秒後掉頭
    if (kind == PROJ_REWIND && age > 0.9f && age - step <= 0.9f) {
        vx = -vx * 1.3f;
        vy = -vy * 1.3f;
        w.fx.ring(x, y, 1, 8, 0.2f, draw::hex(draw::ANOMALY), 1);
    }

    x += vx * step;
    y += vy * step;

    int tx = (int)std::floor(x / cfg::TILE), ty = (int)std::floor(y / cfg::TILE);
    if (w.map.blocksSight(tx, ty) || w.map.isTallDecor(w.map.at(tx, ty))) {
        // 撞牆。玩家子彈打到隱藏牆不會破壞（只有時空震盪可以）
        alive = false;
        w.fx.burst(x, y, 5, fromPlayer ? draw::hex(draw::TIME) : draw::hex(draw::ENEMY), 40, 1);
        return;
    }

    if (fromPlayer) {
        Hit hit;
        hit.damage = damage;
        hit.srcX = x - vx * 0.05f;
        hit.srcY = y - vy * 0.05f;
        hit.knockback = 60;
        hit.fromEcho = fromEcho;
        hit.melee = false;
        for (auto& e : w.enemies) {
            if (!e->alive || e->invisible || alreadyHitTarget(alreadyHit, e.get())) continue;
            if (e->distTo(x, y + 7) < e->radius + radius + 3) {
                e->takeHit(w, hit);
                alreadyHit.push_back(e.get());
                if (!pierce) { alive = false; return; }
            }
        }
        if (w.boss && w.boss->alive && !alreadyHitTarget(alreadyHit, w.boss.get())) {
            if (w.boss->distTo(x, y + 12) < w.boss->radius + radius) {
                w.boss->takeHit(w, hit);
                alreadyHit.push_back(w.boss.get());
                if (!pierce) { alive = false; return; }
            }
        }
    } else {
        Player& p = w.player;
        if (!p.isDead() && p.distTo(x, y + 7) < p.radius + radius + 2) {
            bool parried = w.hurtPlayer(damage, x, y, true);
            if (parried) {
                // 格擋成功：子彈反彈，傷害加倍
                fromPlayer = true;
                vx = -vx * 1.4f;
                vy = -vy * 1.4f;
                damage *= 2.5f;
                life = 1.5f;
                return;
            }
            if (kind == PROJ_SLOW) p.slowTimer = 1.5f;
            alive = false;
        }
    }
}

void Projectile::draw(World& w) {
    const Assets& a = w.game.assets;
    unsigned color;
    switch (kind) {
    case PROJ_BOLT: color = draw::TIME; break;
    case PROJ_SLOW: color = draw::ANOMALY; break;
    case PROJ_ORB: color = 0xFF7A4A; break;
    case PROJ_REWIND: color = draw::ANOMALY; break;
    default: color = draw::ENEMY; break;
    }
    if (fromPlayer && kind != PROJ_BOLT) color = draw::GOLD;  // 被反彈的子彈
    float size = (kind == PROJ_ORB) ? 26.0f : 16.0f;
    draw::glow(a.bmp("fx/glow"), x, y, size, draw::hex(color, 0.9f));
    float ang = std::atan2(vy, vx);
    float len = (kind == PROJ_BOLT) ? 5.0f : 2.0f;
    al_draw_line(x - std::cos(ang) * len, y - std::sin(ang) * len, x + std::cos(ang) * len,
                 y + std::sin(ang) * len, draw::hex(0xFFFFFF), radius * 0.8f);
}
