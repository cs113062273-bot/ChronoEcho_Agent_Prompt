#include "Enemy.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "Config.h"
#include "Draw.h"
#include "Game.h"
#include "World.h"

// ============================================================
//  敵人數值表：Demo 時要改敵人血量、攻擊距離、冷卻，改這裡就好
// ============================================================
static const EnemyInfo ENEMY_TABLE[EN_TYPE_COUNT] = {
    // name, lore, hp, speed, dmg, sight, range, windup, recover, exp, shards, sx, sy, scale
    {"Patrol Unit", "A city security drone still walking its old route. It charges anything that moves.",
     40, 38, 12, 110, 20, 0.45f, 0.6f, 8, 6, 0, 176, 1.0f},
    {"Stalker", "A hunting beast warped by the Fracture. It tenses, then lunges in a straight line.",
     32, 55, 14, 130, 75, 0.6f, 0.9f, 10, 7, 112, 112, 1.0f},
    {"Sentinel", "A turret on legs. It keeps its distance and fires three-round bursts.",
     30, 30, 9, 150, 110, 0.55f, 1.0f, 10, 7, 16, 176, 1.0f},
    {"Bulwark", "Heavy plating on the front, exposed circuitry behind. Flank it or break the shield.",
     95, 26, 18, 110, 26, 0.8f, 0.9f, 18, 12, 0, 208, 1.3f},
    {"Ticker", "An unstable blob of time-sludge. It rushes in and detonates.",
     20, 62, 30, 120, 18, 0.9f, 0.0f, 8, 6, 80, 112, 1.0f},
    {"Phantom", "It slips out of the present and reappears right behind you.",
     36, 50, 16, 140, 70, 0.3f, 0.7f, 14, 10, 112, 144, 1.0f},
    {"Mender Drone", "A maintenance unit that keeps repairing its allies. Destroy it first.",
     28, 45, 0, 140, 70, 0.0f, 0.0f, 12, 9, 32, 176, 1.0f},
    {"Anomaly", "A tear in time given shape. Its orbs drag you into slow motion.",
     50, 24, 10, 150, 120, 0.7f, 1.4f, 16, 12, 64, 112, 1.0f},
    {"Volatile Barrel", "", 1, 0, 35, 0, 0, 0, 0, 0, 0, 192, 56, 1.0f},
    {"Training Dummy", "", 9999, 0, 0, 0, 0, 0, 0, 0, 0, 16, 208, 1.0f},
    {"Shardling", "", 16, 62, 8, 400, 16, 0.35f, 0.5f, 2, 2, 96, 112, 1.0f},
};

const EnemyInfo& enemyInfo(int type) { return ENEMY_TABLE[type]; }

static float frand(float a, float b) { return a + (b - a) * (std::rand() / (float)RAND_MAX); }

Enemy::Enemy(EnemyType t, float px, float py) : type(t), homeX(px), homeY(py) {
    const EnemyInfo& info = enemyInfo(t);
    x = px;
    y = py;
    hp = maxHp = info.hp;
    radius = 5 * info.scale;
    patrolAngle = frand(0, 6.28f);
    animTime = frand(0, 1);
    if (t == EN_MINION) state = AI_CHASE;
}

// ============================================================
//  有限狀態機
// ============================================================
void Enemy::update(World& w, float dt) {
    if (!alive) return;
    animTime += dt;
    flash -= dt;
    hitTimer -= dt;
    const EnemyInfo& info = enemyInfo(type);

    // 擊退（不受時間裂解影響，打擊感比較好）
    if (std::fabs(kx) + std::fabs(ky) > 1) {
        moveBy(w.map, kx * dt, ky * dt, true);
        kx *= 0.82f;
        ky *= 0.82f;
    }
    if (type == EN_BARREL) return;
    if (type == EN_DUMMY) { hp = maxHp; return; }

    dt *= w.enemyTimeScale();   // 時間裂解：敵人的時間變慢
    stateTimer -= dt;
    actionTimer -= dt;

    Entity* target = w.targetFor(x, y);
    targetX = target->x;
    targetY = target->y;
    float dist = distTo(targetX, targetY);
    bool sees = dist < info.sight && w.map.lineOfSight(x, centerY(), targetX, target->centerY());
    float toTarget = std::atan2(targetY - y, targetX - x);

    switch (state) {
    case AI_PATROL: {
        // 在出生點附近繞圈巡邏
        float px = homeX + std::cos(patrolAngle) * 28, py = homeY + std::sin(patrolAngle) * 20;
        float dx = px - x, dy = py - y, len = std::sqrt(dx * dx + dy * dy);
        if (len < 4) patrolAngle += 1.3f;
        else moveBy(w.map, dx / len * info.speed * 0.5f * dt, dy / len * info.speed * 0.5f * dt, true);
        if (sees) {
            changeState(AI_CHASE, 0);
            w.fx.text(x, y - 22, "!", draw::hex(draw::DANGER), true);
            if (type < ENEMY_KINDS) w.progress().enemySeen[type] = 1;
        }
        break;
    }
    case AI_CHASE:
        attackAngle = toTarget;
        if (type == EN_DRONE) {
            // 修復無人機：保持距離、定時替隊友回血
            if (dist < 70) moveBy(w.map, -std::cos(toTarget) * info.speed * dt, -std::sin(toTarget) * info.speed * dt, true);
            else if (dist > 110) chaseStep(w, dt, 0.7f);
            if (actionTimer <= 0) {
                actionTimer = 2.5f;
                Enemy* best = nullptr;
                for (auto& e : w.enemies)
                    if (e.get() != this && e->alive && e->isEnemyLike() && e->hp < e->maxHp &&
                        e->distTo(x, y) < 90 && (!best || e->hp / e->maxHp < best->hp / best->maxHp))
                        best = e.get();
                if (best) {
                    float heal = best->maxHp * 0.25f;
                    best->hp = std::min(best->maxHp, best->hp + heal);
                    w.fx.text(best->x, best->y - 20, "+" + std::to_string((int)heal), draw::hex(0x7CFF9A));
                    for (int i = 0; i <= 8; i++) {
                        float t = i / 8.0f;
                        w.fx.burst(x + (best->x - x) * t, centerY() + (best->centerY() - centerY()) * t, 1,
                                   draw::hex(0x7CFF9A), 10, 1.2f, 0.5f);
                    }
                }
            }
            break;
        }
        if (type == EN_SENTRY && dist < 55) {
            // 哨兵：太近就後退
            moveBy(w.map, -std::cos(toTarget) * info.speed * dt, -std::sin(toTarget) * info.speed * dt, true);
        } else if (type == EN_ASSASSIN && dist < 100 && actionTimer <= 0) {
            // 相位刺客：先隱形
            invisible = true;
            actionTimer = 3.5f;
            changeState(AI_RECOVER, 0.7f);
            w.fx.burst(x, centerY(), 12, draw::hex(draw::ANOMALY), 40);
            w.game.audio.play("teleport", 0.5f);
            break;
        } else if (dist > info.attackRange * 0.8f || !sees) {
            chaseStep(w, dt, type == EN_BULWARK ? 0.9f : 1.0f);
        }
        if (dist <= info.attackRange && sees && type != EN_ASSASSIN) {
            changeState(AI_WINDUP, info.windup);
            startAttack(w);   // 開始蓄力：設定預警
        }
        if (dist > info.sight * 1.8f && type != EN_MINION) changeState(AI_PATROL, 0);
        break;

    case AI_WINDUP:
        if (type == EN_SENTRY || type == EN_BULWARK) attackAngle = toTarget;  // 蓄力時仍在瞄準
        if (stateTimer <= 0) {
            changeState(AI_ATTACK, 0.3f);
            // 蓄力完成 → 真正出手
            if (type == EN_HUNTER) {
                kx = std::cos(attackAngle) * 250;
                ky = std::sin(attackAngle) * 250;
                actionTimer = 0;   // 用來記錄這次衝刺是否已經命中
                w.game.audio.play("dash", 0.4f);
            } else if (type == EN_SENTRY) {
                for (int i = -1; i <= 1; i++) {
                    float a = attackAngle + i * 0.2f;
                    w.spawnProjectile(Projectile(PROJ_BULLET, x, centerY(), std::cos(a) * 115, std::sin(a) * 115,
                                                 info.damage, false));
                }
                w.game.audio.play("enemy_shoot", 0.4f);
            } else if (type == EN_ANOMALY) {
                for (int i = 0; i < 10; i++) {
                    float a = i * 6.2832f / 10 + animTime;
                    w.spawnProjectile(Projectile(PROJ_SLOW, x, centerY(), std::cos(a) * 55, std::sin(a) * 55,
                                                 info.damage, false));
                }
                w.game.audio.play("laser", 0.35f);
            } else if (type == EN_BOMBER) {
                die(w);
                w.explode(x, centerY(), 32, info.damage, true);
                return;
            } else {
                // 巡邏者、重裝、刺客、小怪：向前撲
                kx = std::cos(attackAngle) * 90;
                ky = std::sin(attackAngle) * 90;
                w.game.audio.play("swing", 0.3f);
            }
        }
        break;

    case AI_ATTACK:
        if (type == EN_HUNTER) {
            // 衝刺中碰到玩家就造成傷害（每次衝刺最多一次）
            kx = std::cos(attackAngle) * 250;
            ky = std::sin(attackAngle) * 250;
            if (actionTimer == 0 && !w.player.isDead() && w.player.distTo(x, y) < 10) {
                actionTimer = 1;
                if (w.hurtPlayer(info.damage, x, y, true)) {
                    kx = ky = 0;
                    changeState(AI_RECOVER, 1.6f);   // 被格擋 → 長時間硬直
                    flash = 0.3f;
                    break;
                }
            }
        }
        if (stateTimer <= 0) {
            if (type == EN_HUNTER) kx = ky = 0;
            changeState(AI_RECOVER, info.recover);
        }
        break;

    case AI_RECOVER:
        if (stateTimer <= 0) {
            if (invisible) {
                // 刺客重新出現在目標背後
                invisible = false;
                float bx = targetX - std::cos(toTarget) * -16, by = targetY - std::sin(toTarget) * -16;
                int tx = (int)std::floor(bx / cfg::TILE), ty = (int)std::floor(by / cfg::TILE);
                if (!w.map.solidForEnemy(tx, ty)) { x = bx; y = by; }
                w.fx.burst(x, centerY(), 12, draw::hex(draw::ANOMALY), 40);
                attackAngle = std::atan2(targetY - y, targetX - x);
                changeState(AI_WINDUP, info.windup);
                startAttack(w);
            } else {
                changeState(AI_CHASE, 0);
            }
        }
        break;

    case AI_DEAD:
        break;
    }

    // 敵人之間互相推開，避免疊在一起
    for (auto& e : w.enemies) {
        if (e.get() == this || !e->alive || e->type == EN_BARREL) continue;
        float dx = x - e->x, dy = y - e->y, d2 = dx * dx + dy * dy;
        float minD = radius + e->radius;
        if (d2 > 0.01f && d2 < minD * minD) {
            float d = std::sqrt(d2);
            moveBy(w.map, dx / d * (minD - d) * 0.3f, dy / d * (minD - d) * 0.3f, true);
        }
    }
}

// 開始蓄力時放出地面預警（真正的傷害由 World 的 Strike 在倒數結束時判定）
void Enemy::startAttack(World& w) {
    const EnemyInfo& info = enemyInfo(type);
    float ca = std::cos(attackAngle), sa = std::sin(attackAngle);
    switch (type) {
    case EN_PATROLLER:
    case EN_MINION:
    case EN_ASSASSIN:
        w.strikeCircle(x + ca * 14, y + sa * 14, 13, info.windup, info.damage, draw::ENEMY);
        break;
    case EN_BULWARK:
        w.strikeCircle(x + ca * 10, y + sa * 10, 24, info.windup, info.damage, draw::ENEMY);
        break;
    case EN_HUNTER:
        w.strikeLine(x, y, attackAngle, 80, 6, info.windup, 0, draw::ENEMY);  // 只是預警線
        break;
    default:
        break;
    }
}

// 追擊：看得到目標就直線前進，看不到就沿著 BFS 距離場繞路
void Enemy::chaseStep(World& w, float dt, float speedMul) {
    const EnemyInfo& info = enemyInfo(type);
    float dirX = targetX - x, dirY = targetY - y;
    if (!w.map.lineOfSight(x, y - 4, targetX, targetY - 4)) {
        int tx = (int)std::floor(x / cfg::TILE), ty = (int)std::floor(y / cfg::TILE);
        int best = w.map.distanceAt(tx, ty);
        int bx = tx, by = ty;
        const int ox[4] = {1, -1, 0, 0}, oy[4] = {0, 0, 1, -1};
        for (int i = 0; i < 4; i++) {
            int d = w.map.distanceAt(tx + ox[i], ty + oy[i]);
            if (d >= 0 && (best < 0 || d < best)) { best = d; bx = tx + ox[i]; by = ty + oy[i]; }
        }
        dirX = (bx + 0.5f) * cfg::TILE - x;
        dirY = (by + 0.5f) * cfg::TILE - y;
    }
    float len = std::sqrt(dirX * dirX + dirY * dirY);
    if (len < 0.5f) return;
    float sp = info.speed * speedMul * dt;
    moveBy(w.map, dirX / len * sp, dirY / len * sp, true);
}

// ============================================================
//  受擊
// ============================================================
void Enemy::takeHit(World& w, const Hit& hit) {
    if (!alive || invisible) return;
    float dmg = hit.damage;

    // 重裝守衛：正面攻擊被護盾擋下（重型武器或背刺才有效）
    if (type == EN_BULWARK && !hit.heavy) {
        float toSrc = std::atan2(hit.srcY - y, hit.srcX - x);
        float diff = std::fabs(std::remainder(toSrc - attackAngle, 6.2832f));
        if (diff < 1.2f) {
            dmg *= 0.15f;
            w.fx.burst(x + std::cos(toSrc) * 8, centerY() + std::sin(toSrc) * 8, 6, draw::hex(draw::GOLD), 50, 1, 0.3f, 2);
            w.fx.text(x, y - 24, "BLOCKED", draw::hex(0xB8C7CC));
            w.game.audio.play("shield", 0.6f);
        }
    }

    hp -= dmg;
    flash = 0.12f;
    hitTimer = 0.15f;
    float kb = hit.knockback * (type == EN_BULWARK ? 0.3f : 1.0f) * (type == EN_BARREL || type == EN_DUMMY ? 0 : 1);
    float ang = std::atan2(y - hit.srcY, x - hit.srcX);
    hitDirX = std::cos(ang);
    hitDirY = std::sin(ang);
    kx += std::cos(ang) * kb;
    ky += std::sin(ang) * kb;
    if (hit.heavy && state == AI_WINDUP && type != EN_BULWARK) changeState(AI_RECOVER, 0.5f);  // 重擊打斷蓄力
    if (state == AI_PATROL) changeState(AI_CHASE, 0);

    w.progress().stats.damageDealt += (int)dmg;
    if (!hit.fromEcho) w.player.rift = std::min(100.0f, w.player.rift + 1.5f);
    unsigned c = hit.crit ? draw::GOLD : (hit.fromEcho ? draw::TIME : draw::WHITE);
    w.fx.text(x, y - 20, std::to_string((int)std::ceil(dmg)) + (hit.crit ? "!" : ""), draw::hex(c), hit.crit);
    // 打擊感：命中點的火花＋小白圈、輕微震動、短暫停頓
    unsigned spark = hit.fromEcho ? draw::TIME : draw::HERO;
    float hx = x - hitDirX * 5, hy = centerY() - hitDirY * 4;   // 命中點在面向攻擊者的那一側
    w.fx.burst(hx, hy, 10, draw::hex(spark), 110, 1.4f, 0.25f, 2);
    w.fx.burst(hx, hy, 4, draw::hex(0xFFFFFF), 60, 1.0f, 0.15f);
    w.fx.ring(hx, hy, 2, hit.heavy ? 18.0f : 12.0f, 0.15f, draw::hex(0xFFFFFF), 2);
    w.fx.shake(hit.heavy || hit.crit ? 3.0f : 1.5f);
    w.game.audio.play(hit.heavy ? "hit_heavy" : "hit", 0.5f, 0.9f + frand(0, 0.2f));
    w.fx.hitstop(hit.heavy || hit.crit ? 5 : 3);

    // 共鳴：本體與殘影在 0.4 秒內打到同一個目標
    if (hit.fromEcho) lastHitByEcho = w.time;
    else lastHitByPlayer = w.time;
    if (std::fabs(lastHitByEcho - lastHitByPlayer) < 0.4f) {
        lastHitByEcho = lastHitByPlayer = -9;
        w.fx.text(x, y - 30, "RESONANCE", draw::hex(draw::TIME), true);
        w.fx.ring(x, centerY(), 4, 30, 0.35f, draw::hex(draw::TIME), 3);
        if (type == EN_DUMMY && w.progress().quest[Q_SIDE_TRAINING] == QUEST_ACTIVE) {
            w.progress().set("training_done");
            w.request(REQ_BANNER, "Two timelines struck as one! Report back to Kai.");
        }
        if (w.player.data->relics[RELIC_RESONANCE_CRYSTAL]) {
            bool crit;
            w.explode(x, centerY(), 30, w.playerDamage(2.0f, false, crit), false);
            w.relicFx(RELIC_RESONANCE_CRYSTAL, x, centerY(), 56);
        }
    }

    if (hp <= 0) {
        die(w);
        w.onEnemyKilled(*this, hit.fromEcho);
        if (type == EN_BARREL) w.explode(x, centerY(), 34, enemyInfo(EN_BARREL).damage, true);
    }
}

void Enemy::die(World& w) {
    alive = false;
    state = AI_DEAD;
    w.fx.burst(x, centerY(), 18, draw::hex(draw::ENEMY), 80, 1.5f, 0.5f);
    w.fx.burst(x, centerY(), 6, draw::hex(0xFFFFFF), 40, 6, 0.4f, 1);
}

// ============================================================
//  繪製
// ============================================================
void Enemy::draw(World& w) {
    const Assets& a = w.game.assets;
    const EnemyInfo& info = enemyInfo(type);
    ALLEGRO_BITMAP* tiles = a.bmp("sprites/tileset");
    float s = info.scale;

    if (type == EN_BARREL) {
        al_draw_filled_ellipse(x, y, 6, 2.5f, draw::col(0, 0, 0, 0.45f));
        draw::sprite(tiles, 192, 56, 16, 24, x - 8, y - 22, false, draw::hex(0xFF9A7A));
        draw::glow(a.bmp("fx/glow"), x, y - 10, 18 + std::sin(animTime * 5) * 3, draw::hex(0xFF5A3A, 0.4f));
        return;
    }

    float alpha = invisible ? 0.12f + 0.08f * std::sin(animTime * 20) : 1.0f;
    al_draw_filled_ellipse(x, y, 6 * s, 2.5f * s, draw::col(0, 0, 0, 0.45f * alpha));

    int frame = (int)(animTime / 0.3f) % 2;
    bool flip = targetX < x;
    ALLEGRO_COLOR tint = draw::col(255, 255, 255, alpha);
    if (type == EN_ANOMALY) tint = draw::col(200, 160, 255, alpha);
    if (type == EN_MINION) tint = draw::col(255, 190, 220, alpha);
    float bob = (type == EN_DRONE || type == EN_ANOMALY) ? std::sin(animTime * 4) * 2 - 3 : 0;
    // 受擊：往被打的方向後仰 3 px，身體壓扁變寬，0.15 秒內彈回（只影響畫面）
    float k = std::max(0.0f, hitTimer / 0.15f);
    float ox = hitDirX * 3 * k, oy = hitDirY * 2 * k;
    float sw = 16 * s * (1 + 0.25f * k), sh = 16 * s * (1 - 0.2f * k);
    auto body = [&](ALLEGRO_COLOR c) {
        al_draw_tinted_scaled_bitmap(tiles, c, info.sx, info.sy + frame * 16, 16, 16, x + ox - sw / 2,
                                     y + oy - sh + bob, sw, sh, flip ? ALLEGRO_FLIP_HORIZONTAL : 0);
    };
    body(tint);
    if (flash > 0) {
        draw::additive();
        body(draw::col(255, 255, 255, std::min(1.0f, flash * 8)));
        draw::normal();
    }

    if (type == EN_DRONE || type == EN_ANOMALY)
        draw::glow(a.bmp("fx/glow"), x, centerY() + bob, 24,
                   draw::hex(type == EN_DRONE ? 0x7CFF9A : draw::ANOMALY, 0.35f));

    // 重裝守衛的正面護盾
    if (type == EN_BULWARK) {
        al_draw_arc(x, centerY(), 13, attackAngle - 0.9f, 1.8f, draw::hex(draw::GOLD, 0.7f), 2);
    }

    // 蓄力時的提示
    if (state == AI_WINDUP) {
        float t = 1.0f - stateTimer / std::max(0.01f, info.windup);
        al_draw_filled_rectangle(x - 1, y - 28 * s, x + 1, y - 22 * s, draw::hex(draw::DANGER));
        al_draw_filled_rectangle(x - 1, y - 20 * s, x + 1, y - 19 * s, draw::hex(draw::DANGER));
        if (type == EN_SENTRY)
            al_draw_line(x, centerY(), x + std::cos(attackAngle) * 120, centerY() + std::sin(attackAngle) * 120,
                         draw::hex(draw::DANGER, 0.25f + 0.5f * t), 1);
        if (type == EN_BOMBER) {
            float r = 32 * t;
            al_draw_filled_circle(x, y, r, draw::hex(draw::DANGER, 0.12f + 0.1f * std::sin(animTime * 30)));
            al_draw_circle(x, y, 32, draw::hex(draw::DANGER, 0.6f), 1);
        }
        if (type == EN_ANOMALY)
            draw::glow(a.bmp("fx/magic"), x, centerY(), 20 + 30 * t, draw::hex(draw::ANOMALY, 0.6f), animTime * 3);
    }

    // 血條
    if (hp < maxHp && type != EN_DUMMY && !invisible) {
        float bw = 14 * s;
        al_draw_filled_rectangle(x - bw / 2, y - 20 * s - 4, x + bw / 2, y - 20 * s - 2, draw::col(0, 0, 0, 0.7f));
        al_draw_filled_rectangle(x - bw / 2, y - 20 * s - 4, x - bw / 2 + bw * (hp / maxHp), y - 20 * s - 2,
                                 draw::hex(draw::ENEMY));
    }
}
