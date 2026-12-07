#include "Boss.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "Config.h"
#include "Draw.h"
#include "Game.h"
#include "World.h"

static float frand(float a, float b) { return a + (b - a) * (std::rand() / (float)RAND_MAX); }
static const float PI = 3.14159265f;

Boss::Boss(BossKind k, float px, float py) : kind(k), homeX(px), homeY(py) {
    x = px;
    y = py;
    radius = 12;
    switch (kind) {
    case BOSS_WARDEN: hp = maxHp = 650; break;
    case BOSS_PARADOX: hp = maxHp = 720; setupNodes(2, 92); break;
    case BOSS_FORGE: hp = maxHp = 950; break;
    case BOSS_CHRONOS: hp = maxHp = 1600; break;
    default: break;
    }
    hp = maxHp = maxHp * cfg::BOSS_HP_MUL;   // 難度倍率見 Config.h
}

const char* Boss::name() const {
    switch (kind) {
    case BOSS_WARDEN: return "THE WARDEN";
    case BOSS_PARADOX: return "THE PARADOX";
    case BOSS_FORGE: return "THE FORGE WARDEN";
    default: return "CHRONOS";
    }
}

const char* Boss::subtitle() const {
    switch (kind) {
    case BOSS_WARDEN: return "Iron Jailer of the Silent City";
    case BOSS_PARADOX: return "The Eye That Sees Two Timelines";
    case BOSS_FORGE: return "Rebuilt in Fire";
    default: return "Sovereign of the Shattered Hour";
    }
}

const char* Boss::flag() const {
    switch (kind) {
    case BOSS_WARDEN: return "boss_warden";
    case BOSS_PARADOX: return "boss_paradox";
    case BOSS_FORGE: return "boss_forge";
    default: return "boss_chronos";
    }
}

void Boss::setupNodes(int count, float r) {
    nodes.clear();
    for (int i = 0; i < count; i++) {
        float a = (count == 2) ? (i == 0 ? PI : 0.0f) : i * 2 * PI / count;
        nodes.push_back({homeX + std::cos(a) * r, homeY + std::sin(a) * r * 0.75f});
    }
    vulnerable = 0;
}

void Boss::fire(World& w, float fx, float fy, float a, float speed, int pkind, float dmg) {
    float vx = std::cos(a) * speed, vy = std::sin(a) * speed;
    w.spawnProjectile(Projectile((ProjectileKind)pkind, fx, fy, vx, vy, dmg, false));
    if (kind == BOSS_CHRONOS && phase == 3) shotHistory.push_back({clock, fx, fy, vx, vy});
}

void Boss::ringOfShots(World& w, int count, float speed, float offset, int pkind, float dmg) {
    for (int i = 0; i < count; i++) fire(w, x, y - 14, offset + i * 2 * PI / count, speed, pkind, dmg);
}

// ============================================================
//  更新
// ============================================================
void Boss::update(World& w, float dt) {
    if (!alive) return;
    animTime += dt;
    flash -= dt;
    for (ShieldNode& n : nodes) n.flash -= dt;
    dt *= w.enemyTimeScale();
    clock += dt;

    // 動畫：狀態改變時才從第 0 格開始，否則繼續播（時間裂解時也一起變慢）
    BossAnim next = pickAnim();
    if (next != anim) { anim = next; animClock = 0; }
    animClock += dt;
    poseTimer -= dt;

    if (stun > 0) {
        stun -= dt;
        return;
    }
    if (vulnerable > 0) {
        vulnerable -= dt;
        if (vulnerable <= 0) {
            w.fx.text(x, y - 40, "SHIELD RESTORED", draw::hex(draw::ANOMALY), true);
            for (ShieldNode& n : nodes) n.chargedUntil = -1;
        }
    }

    switch (kind) {
    case BOSS_WARDEN: updateWarden(w, dt, false); break;
    case BOSS_FORGE: updateWarden(w, dt, true); break;
    case BOSS_PARADOX: updateParadox(w, dt); break;
    case BOSS_CHRONOS: updateChronos(w, dt); break;
    default: break;
    }

    // 旋轉雷射（悖論之眼、時間主宰共用）
    if (laserWarn > 0) laserWarn -= dt;
    else if (laserOn > 0) {
        laserOn -= dt;
        laserAngle += dt * (phase >= 2 ? 1.1f : 0.8f);
        int beams = (kind == BOSS_PARADOX) ? (phase >= 2 ? 4 : 2) : 3;
        Player& p = w.player;
        for (int i = 0; i < beams; i++) {
            float a = laserAngle + i * 2 * PI / beams;
            float dx = p.x - x, dy = (p.y - 4) - (y - 14);
            float t = dx * std::cos(a) + dy * std::sin(a);
            float perp = std::fabs(dx * std::sin(a) - dy * std::cos(a));
            if (t > 10 && t < 320 && perp < 6) w.hurtPlayer(18, x, y, false);
        }
    }

    // 第二階段
    if (phase == 1 && hp < maxHp * (kind == BOSS_CHRONOS ? 0.66f : 0.5f)) {
        phase = 2;
        w.fx.flash(draw::hex(0xFFFFFF), 0.6f);
        w.fx.shake(10);
        w.game.audio.play("boom");
        w.fx.text(x, y - 46, "PHASE II", draw::hex(draw::DANGER), true);
        if (kind == BOSS_CHRONOS) {
            setupNodes(4, 100);
            w.request(REQ_BANNER, "Chronos raises the Hourglass Shield. Strike two pylons at once!");
        }
        patternTimer = 1.5f;
        pattern = -1;
        pose(BA_HURT, 0.8f);
    }
    if (kind == BOSS_CHRONOS && phase == 2 && hp < maxHp * 0.33f) {
        phase = 3;
        nodes.clear();
        vulnerable = 0;
        w.fx.flash(draw::hex(draw::ANOMALY), 0.8f);
        w.fx.shake(14);
        w.game.audio.play("rift");
        w.fx.text(x, y - 46, "PHASE III", draw::hex(draw::ANOMALY), true);
        w.request(REQ_BANNER, "\"I will show you what an Echo truly is.\"");
        patternTimer = 2.0f;
        pattern = -1;
        pose(BA_HURT, 1.0f);
    }

    // 時間主宰第三階段：2.5 秒前的子彈再出現一次（紫色殘影彈）
    while (!shotHistory.empty() && clock - shotHistory.front().time > 2.5f) {
        const BossShot& s = shotHistory.front();
        w.spawnProjectile(Projectile(PROJ_REWIND, s.x, s.y, s.vx * 0.8f, s.vy * 0.8f, 12, false));
        shotHistory.pop_front();
    }

    // 不讓玩家穿過 Boss 身體
    Player& p = w.player;
    float dx = p.x - x, dy = p.y - y, d = std::sqrt(dx * dx + dy * dy);
    if (d < radius + p.radius && d > 0.01f) {
        p.moveBy(w.map, dx / d * (radius + p.radius - d), dy / d * (radius + p.radius - d), false);
    }
}

// 當前招式結束 → 選下一招
void Boss::choosePattern(World& w) {
    int count = 3;
    if (kind == BOSS_FORGE) count = 5;
    if (kind == BOSS_PARADOX) count = 4;
    if (kind == BOSS_CHRONOS) count = 4;
    int next = std::rand() % count;
    if (next == pattern) next = (next + 1) % count;
    pattern = next;
    step = 0;
    actionTimer = 0;
    (void)w;
}

// ---------------- 鐵獄守衛 / 熔爐守衛 ----------------
void Boss::updateWarden(World& w, float dt, bool forge) {
    Player& p = w.player;
    float toP = std::atan2(p.y - y, p.x - x);
    float speedMul = phase >= 2 ? 1.2f : 1.0f;

    if (pattern < 0) {
        // 待機：慢慢走向玩家
        moveBy(w.map, std::cos(toP) * 18 * dt, std::sin(toP) * 18 * dt, true);
        patternTimer -= dt * speedMul;
        if (patternTimer <= 0) choosePattern(w);
        return;
    }
    actionTimer -= dt * speedMul;
    switch (pattern) {
    case 0:  // 重擊：連續三次地面預警
        if (actionTimer <= 0) {
            if (step < 3) {
                w.strikeCircle(p.x, p.y, 22, 0.8f, forge ? 24 : 20, forge ? 0xFF8A3A : draw::ENEMY);
                pose(BA_ATTACK, 0.3f);
                if (forge) w.addZone(p.x, p.y, 18, 4.0f, 18, 0xFF6A2A);   // 熔爐守衛：留下熔岩
                actionTimer = 0.55f;
                step++;
            } else {
                if (phase >= 2) ringOfShots(w, 10, 80, frand(0, 1), PROJ_BULLET, 12);
                pattern = -1;
                patternTimer = 1.4f;
            }
        }
        break;
    case 1:  // 衝鋒：預警線 → 高速直衝，撞牆會暈眩（破防反擊的機會）
        if (step == 0) {
            angle = toP;
            w.strikeLine(x, y, angle, 220, 10, 0.75f, 0, draw::ENEMY);
            actionTimer = 0.75f;
            step = 1;
        } else if (step == 1 && actionTimer <= 0) {
            chargeVX = std::cos(angle) * 230;
            chargeVY = std::sin(angle) * 230;
            actionTimer = 1.3f;
            step = 2;
            w.game.audio.play("dash", 0.8f, 0.6f);
        } else if (step == 2) {
            bool hitWall = moveBy(w.map, chargeVX * dt, chargeVY * dt, true);
            if (animTime - std::floor(animTime / 0.05f) * 0.05f < dt)
                w.fx.afterImage({atlas(), cfg::BOSS_CELL, frameOf(BA_DASH, animClock), BA_DASH, cfg::SPRITE_SCALE,
                                 x, footY(), facingLeft(w), 0.2f, 0.2f, draw::hex(forge ? 0xFF7A3A : draw::ENEMY)});
            if (p.distTo(x, y) < radius + 6) w.hurtPlayer(22, x, y, false);
            if (hitWall || actionTimer <= 0) {
                if (hitWall) {
                    stun = cfg::BOSS_STAGGER_TIME;
                    w.fx.shake(9);
                    w.game.audio.play("hit_heavy");
                    w.fx.burst(x, y - 10, 25, draw::hex(0xC8D4DC), 90, 2, 0.6f);
                    w.fx.text(x, y - 40, "STAGGERED", draw::hex(draw::GOLD), true);
                }
                pattern = -1;
                patternTimer = 1.2f;
            }
        }
        break;
    case 2:  // 環形衝擊波：用衝刺的無敵時間穿過去
        if (actionTimer <= 0) {
            if (step < (phase >= 2 ? 4 : 3)) {
                w.addWave(x, y, 95, 240, 16, forge ? 0xFF8A3A : draw::ENEMY);
                w.fx.shake(4);
                w.game.audio.play("shockwave", 0.7f, 0.7f);
                actionTimer = 0.65f;
                step++;
            } else {
                pattern = -1;
                patternTimer = 1.3f;
            }
        }
        break;
    case 3:  // 熔岩雨（熔爐守衛）
        if (actionTimer <= 0) {
            if (step < 7) {
                float rx = p.x + frand(-50, 50), ry = p.y + frand(-40, 40);
                w.strikeCircle(rx, ry, 16, 1.0f, 18, 0xFF8A3A);
                w.addZone(rx, ry, 14, 3.5f, 16, 0xFF6A2A);
                actionTimer = 0.2f;
                step++;
            } else {
                pattern = -1;
                patternTimer = 1.2f;
            }
        }
        break;
    case 4:  // 召喚自爆機械（熔爐守衛）
        if (w.enemies.size() < 4) {
            for (int i = 0; i < 2; i++) {
                Enemy* e = w.spawnEnemy(EN_BOMBER, x + (i ? 24.0f : -24.0f), y + 10);
                if (e) e->state = AI_CHASE;
            }
            w.fx.text(x, y - 40, "SUMMON", draw::hex(draw::ENEMY));
            pose(BA_CAST, 0.6f);
        }
        pattern = -1;
        patternTimer = 1.5f;
        break;
    default:
        pattern = -1;
    }
}

// ---------------- 悖論之眼 ----------------
void Boss::updateParadox(World& w, float dt) {
    Player& p = w.player;
    // 在競技場中央漂浮
    x = homeX + std::sin(clock * 0.6f) * 30;
    y = homeY + std::sin(clock * 1.1f) * 10;
    if (phase >= 2 && !nodes.empty()) {
        // 第二階段：節點繞著場地旋轉
        for (size_t i = 0; i < nodes.size(); i++) {
            float a = clock * 0.35f + i * PI;
            nodes[i].x = homeX + std::cos(a) * 92;
            nodes[i].y = homeY + std::sin(a) * 70;
        }
    }
    if (vulnerable > 0) return;   // 破盾期間不攻擊

    if (pattern < 0) {
        patternTimer -= dt;
        if (patternTimer <= 0) choosePattern(w);
        return;
    }
    actionTimer -= dt;
    float toP = std::atan2(p.y - (y - 14), p.x - x);
    switch (pattern) {
    case 0:  // 旋轉雷射
        if (step == 0) {
            laserAngle = frand(0, 2 * PI);
            laserWarn = 1.0f;
            laserOn = 3.0f;
            step = 1;
            w.game.audio.play("laser", 0.8f, 0.7f);
        } else if (laserWarn <= 0 && laserOn <= 0) {
            pattern = -1;
            patternTimer = 1.0f;
        }
        break;
    case 1:  // 螺旋彈幕
        if (actionTimer <= 0) {
            angle += 0.42f;
            fire(w, x, y - 14, angle, 85, PROJ_BULLET, 11);
            fire(w, x, y - 14, angle + PI, 85, PROJ_BULLET, 11);
            actionTimer = 0.07f;
            if (++step > 32) { pattern = -1; patternTimer = 1.0f; }
        }
        break;
    case 2:  // 召喚分身（時間異常體）
        if (w.enemies.size() < 3) {
            for (int i = 0; i < 2; i++) {
                Enemy* e = w.spawnEnemy(EN_ANOMALY, x + (i ? 40.0f : -40.0f), y + 20);
                if (e) e->state = AI_CHASE;
            }
            w.fx.text(x, y - 40, "DUPLICATE", draw::hex(draw::ANOMALY));
            w.game.audio.play("teleport");
            pose(BA_CAST, 0.9f);
        }
        pattern = -1;
        patternTimer = 1.4f;
        break;
    case 3:  // 扇形瞄準彈
        if (actionTimer <= 0) {
            for (int i = -2; i <= 2; i++) fire(w, x, y - 14, toP + i * 0.18f, 110, PROJ_ORB, 13);
            w.game.audio.play("enemy_shoot", 0.6f);
            actionTimer = 0.5f;
            if (++step >= 3) { pattern = -1; patternTimer = 1.2f; }
        }
        break;
    default:
        pattern = -1;
    }
}

// ---------------- 時間主宰 ----------------
void Boss::updateChronos(World& w, float dt) {
    Player& p = w.player;
    x = homeX + std::sin(clock * 0.5f) * 50;
    y = homeY + std::sin(clock * 1.0f) * 16;
    if (vulnerable > 0) return;

    if (pattern < 0) {
        patternTimer -= dt;
        if (patternTimer <= 0) choosePattern(w);
        return;
    }
    actionTimer -= dt;
    float toP = std::atan2(p.y - (y - 14), p.x - x);
    switch (pattern) {
    case 0:  // 雙螺旋 / 第三階段倒轉彈
        if (actionTimer <= 0) {
            angle += 0.33f;
            int k = phase == 3 ? PROJ_REWIND : PROJ_BULLET;
            for (int i = 0; i < 3; i++) fire(w, x, y - 14, angle + i * 2 * PI / 3, 80, k, 12);
            actionTimer = 0.09f;
            if (++step > 30) { pattern = -1; patternTimer = 0.9f; }
        }
        break;
    case 1:  // 地面預警：圍著玩家落下
        if (actionTimer <= 0) {
            if (step < 3) {
                for (int i = 0; i < 6; i++) {
                    float a = i * PI / 3 + step * 0.5f;
                    w.strikeCircle(p.x + std::cos(a) * 34, p.y + std::sin(a) * 26, 16, 1.0f, 18, draw::ANOMALY);
                }
                w.strikeCircle(p.x, p.y, 14, 1.2f, 18, draw::ANOMALY);
                actionTimer = 0.8f;
                step++;
            } else {
                pattern = -1;
                patternTimer = 1.0f;
            }
        }
        break;
    case 2:  // 時針掃射（旋轉雷射）
        if (step == 0) {
            laserAngle = toP - 1.0f;
            laserWarn = 1.1f;
            laserOn = 3.2f;
            step = 1;
            w.game.audio.play("laser", 0.8f, 0.6f);
        } else if (laserWarn <= 0 && laserOn <= 0) {
            pattern = -1;
            patternTimer = 0.9f;
        }
        break;
    case 3:  // 衝擊波 + 環形彈
        if (actionTimer <= 0) {
            if (step < 3) {
                w.addWave(x, y, 100, 260, 15, draw::ANOMALY);
                ringOfShots(w, phase == 1 ? 12 : 16, 70, step * 0.2f, PROJ_SLOW, 11);
                w.game.audio.play("shockwave", 0.7f, 0.8f);
                actionTimer = 0.9f;
                step++;
            } else {
                if (phase >= 2 && w.enemies.size() < 4) {
                    for (int i = 0; i < 3; i++) {
                        Enemy* e = w.spawnEnemy(EN_MINION, x + frand(-40, 40), y + frand(10, 30));
                        if (e) e->state = AI_CHASE;
                    }
                }
                pattern = -1;
                patternTimer = 1.0f;
            }
        }
        break;
    default:
        pattern = -1;
    }
}

// ============================================================
//  受擊與護盾節點
// ============================================================
void Boss::takeHit(World& w, const Hit& hit) {
    if (!alive) return;
    if (shieldUp()) {
        flash = 0.05f;
        w.fx.text(x, y - 40, "SHIELDED", draw::hex(draw::ANOMALY));
        w.game.audio.play("shield", 0.5f);
        return;
    }
    bool broken = stun > 0 || vulnerable > 0;
    float dmg = hit.damage * (broken ? cfg::BOSS_BREAK_DAMAGE : 1.0f);  // 破防時傷害加倍
    hp -= dmg;
    flash = 0.1f;
    w.progress().stats.damageDealt += (int)dmg;
    if (!hit.fromEcho) w.player.rift = std::min(100.0f, w.player.rift + 1.2f);
    unsigned c = (hit.crit || broken) ? draw::GOLD : (hit.fromEcho ? draw::TIME : draw::WHITE);
    // 破防中的傷害數字用大字顯示，讓反擊更有感
    w.fx.text(x + frand(-8, 8), y - 36, std::to_string((int)std::ceil(dmg)) + (hit.crit ? "!" : ""), draw::hex(c),
              hit.crit || broken);
    if (broken) w.fx.shake(hit.heavy ? 3 : 1.5f);
    w.fx.burst(x, y - 14, 8, draw::hex(hit.fromEcho ? draw::TIME : draw::HERO), 80, 1.3f, 0.3f);
    w.game.audio.play(hit.heavy ? "hit_heavy" : "hit", 0.5f, 0.8f);
    w.fx.hitstop(hit.heavy ? 4 : 2);
    if (hp <= 0) {
        hp = 0;
        alive = false;
        w.onBossKilled();
    }
}

void Boss::hitNode(World& w, size_t i, const Hit& hit) {
    if (i >= nodes.size() || vulnerable > 0 || !hit.melee) return;
    ShieldNode& n = nodes[i];
    n.chargedUntil = w.time + 1.0f;
    n.flash = 0.2f;
    w.fx.ring(n.x, n.y - 10, 3, 16, 0.3f, draw::hex(hit.fromEcho ? draw::TIME : draw::HERO), 2);
    w.game.audio.play("plate", 0.6f);
    int charged = 0;
    for (const ShieldNode& o : nodes) charged += (o.chargedUntil > w.time) ? 1 : 0;
    if (charged >= 2) {
        // 兩個節點同時充能 → 破盾
        vulnerable = (kind == BOSS_CHRONOS) ? 8.0f : 7.0f;
        stun = 2.0f;
        laserOn = laserWarn = 0;
        pattern = -1;
        patternTimer = 2.5f;
        for (ShieldNode& o : nodes) o.chargedUntil = -1;
        w.fx.flash(draw::hex(draw::TIME), 0.5f);
        w.fx.shake(10);
        w.fx.hitstop(8);
        w.game.audio.play("explode");
        w.fx.ring(x, y - 14, 10, 80, 0.6f, draw::hex(draw::TIME), 4);
        w.fx.text(x, y - 48, "SHIELD BROKEN", draw::hex(draw::TIME), true);
    }
}

// ============================================================
//  動畫（純視覺）
// ============================================================
// 每列格數、播放速度見 BossFrames.h

static int atlasIndex(BossKind k) { return k == BOSS_PARADOX ? 1 : k == BOSS_CHRONOS ? 2 : k == BOSS_FORGE ? 3 : 0; }

const char* Boss::atlas() const {
    static const char* names[BOSS_ATLAS_COUNT] = {"sprites/boss_warden", "sprites/boss_paradox",
                                                  "sprites/boss_chronos", "sprites/boss_forge"};
    return names[atlasIndex(kind)];
}

int Boss::frameOf(BossAnim a, float t) const { return bossFrame(atlasIndex(kind), a, t); }

void Boss::pose(BossAnim a, float seconds) {
    poseAnim = a;
    poseTimer = seconds;
    anim = a;          // 立刻切換並從第 0 格開始
    animClock = 0;
}

float Boss::footY() const {
    // 格子圖裡：走路 Boss 的腳底在格子底邊往上 8 素材像素；
    // 浮空 Boss 的身體底部往上 72（下面留空間給地面法陣，見 tools/process_generated.py 的 FLOAT_GAP）
    bool floating = (kind == BOSS_PARADOX || kind == BOSS_CHRONOS);
    float bob = floating ? std::sin(animTime * 2) * 3 - 10 : 0;
    return y + bob + (floating ? 72 : 8) * cfg::SPRITE_SCALE;
}

bool Boss::facingLeft(const World& w) const {
    if (pattern == 1 && step == 2 && (kind == BOSS_WARDEN || kind == BOSS_FORGE)) return chargeVX < 0;  // 衝鋒中鎖定方向
    return w.player.x < x;
}

BossAnim Boss::pickAnim() const {
    if (stun > 0 || vulnerable > 0) return BA_HURT;
    if (poseTimer > 0) return poseAnim;
    if (kind == BOSS_WARDEN || kind == BOSS_FORGE) {
        switch (pattern) {
        case -1: return BA_MOVE;                         // 待機時會走向玩家
        case 0: return BA_WINDUP;                        // 重擊之間舉拳（落拳由 pose 播放）
        case 1: return step == 2 ? BA_DASH : BA_WINDUP;  // 預警 → 衝鋒
        default: return BA_CAST;                         // 衝擊波、熔岩雨
        }
    }
    if (laserWarn > 0) return BA_WINDUP;                 // 雷射蓄力
    if (laserOn > 0) return BA_ATTACK;                   // 雷射發射
    if (kind == BOSS_PARADOX) return (pattern == 1 || pattern == 3) ? BA_ATTACK : BA_IDLE;
    // 時間主宰
    if (pattern == 0) return BA_WINDUP;                  // 螺旋彈幕
    if (pattern == 1 || pattern == 3) return BA_CAST;    // 地面預警、衝擊波
    return BA_IDLE;
}

void Boss::spawnDeathAnim(World& w) const {
    w.fx.sprite({atlas(), cfg::BOSS_CELL, BA_DEATH, BOSS_FRAMES[atlasIndex(kind)][BA_DEATH], x, footY(),
                 cfg::SPRITE_SCALE, facingLeft(w), false, 1.8f, 1.8f, al_map_rgb(255, 255, 255)});
}

// ============================================================
//  繪製（若 assets/sprites/boss_*.png 存在就用正式美術，否則用暫時素材）
// ============================================================
void Boss::draw(World& w) {
    const Assets& a = w.game.assets;
    ALLEGRO_BITMAP* tiles = a.bmp("sprites/tileset");
    ALLEGRO_BITMAP* glow = a.bmp("fx/glow");
    bool floating = (kind == BOSS_PARADOX || kind == BOSS_CHRONOS);
    float bob = floating ? std::sin(animTime * 2) * 3 - 10 : 0;

    // 護盾節點與連線
    for (const ShieldNode& n : nodes) {
        bool charged = n.chargedUntil > w.time;
        unsigned c = charged ? draw::TIME : draw::ANOMALY;
        if (vulnerable <= 0) al_draw_line(n.x, n.y - 10, x, y - 14 + bob, draw::hex(c, 0.35f), 1);
        al_draw_filled_ellipse(n.x, n.y, 6, 2.5f, draw::col(0, 0, 0, 0.45f));
        draw::sprite(tiles, 224, 16, 16, 16, n.x - 8, n.y - 16, false,
                     vulnerable > 0 ? draw::col(120, 120, 120) : al_map_rgb(255, 255, 255));
        if (vulnerable <= 0) {
            draw::glow(glow, n.x, n.y - 12, charged ? 34.0f : 22.0f, draw::hex(c, charged ? 0.9f : 0.5f));
            if (charged) {
                float remain = (n.chargedUntil - w.time) / 1.0f;
                al_draw_arc(n.x, n.y - 12, 9, -PI / 2, remain * 2 * PI, draw::hex(draw::TIME), 2);
            }
        }
    }

    // 影子
    al_draw_filled_ellipse(x, y, floating ? 14.0f : 16.0f, 5, draw::col(0, 0, 0, 0.5f));

    ALLEGRO_BITMAP* sheet = a.bmp(atlas());
    int f = frameOf(anim, animClock);
    bool left = facingLeft(w);
    ALLEGRO_COLOR tint = al_map_rgb(255, 255, 255);

    // Boss 背後的光
    unsigned aura = kind == BOSS_PARADOX ? draw::ANOMALY : kind == BOSS_CHRONOS ? draw::TIME
                    : kind == BOSS_FORGE ? 0xFF7A3A : draw::ENEMY;
    draw::glow(glow, x, y - 22 + bob, 100, draw::hex(aura, phase >= 2 ? 0.45f : 0.3f));
    if (kind == BOSS_CHRONOS) {
        // 巨大時鐘紋章緩慢旋轉
        draw::glow(a.bmp("fx/symbol"), x, y - 34 + bob, 120, draw::hex(draw::GOLD, 0.3f), animTime * 0.3f);
        draw::glow(a.bmp("fx/twirl"), x, y - 34 + bob, 100, draw::hex(draw::TIME, 0.25f), -animTime * 0.6f);
    }

    draw::cell(sheet, cfg::BOSS_CELL, f, anim, x, footY(), cfg::SPRITE_SCALE, left, tint);
    if (flash > 0) {   // 受擊白閃
        draw::additive();
        draw::cell(sheet, cfg::BOSS_CELL, f, anim, x, footY(), cfg::SPRITE_SCALE, left,
                   draw::col(255, 255, 255, std::min(1.0f, flash * 8)));
        draw::normal();
    }

    // 護盾泡泡
    if (shieldUp()) {
        float pulse = 0.35f + 0.1f * std::sin(animTime * 6);
        draw::glow(a.bmp("fx/ring"), x, y - 26 + bob, 96, draw::hex(draw::ANOMALY, pulse));
    }
    // 暈眩星星
    if (stun > 0) {
        for (int i = 0; i < 3; i++) {
            float sa = animTime * 4 + i * 2.1f;
            draw::glow(a.bmp("fx/star"), x + std::cos(sa) * 16, footY() - 62 + std::sin(sa) * 4, 10, draw::hex(draw::GOLD));
        }
    }

    // 雷射
    if (laserWarn > 0 || laserOn > 0) {
        int beams = (kind == BOSS_PARADOX) ? (phase >= 2 ? 4 : 2) : 3;
        for (int i = 0; i < beams; i++) {
            float la = laserAngle + i * 2 * PI / beams;
            float ex = x + std::cos(la) * 320, ey = y - 14 + std::sin(la) * 320;
            if (laserWarn > 0) {
                al_draw_line(x, y - 14 + bob, ex, ey, draw::hex(draw::DANGER, 0.3f + 0.3f * std::sin(animTime * 30)), 1);
            } else {
                draw::additive();
                al_draw_line(x, y - 14 + bob, ex, ey, draw::hex(aura, 0.5f), 9);
                al_draw_line(x, y - 14 + bob, ex, ey, draw::hex(0xFFFFFF, 0.9f), 3);
                draw::normal();
            }
        }
    }
}
