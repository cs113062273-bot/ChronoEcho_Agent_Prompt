#include "Player.h"
#include <allegro5/allegro_primitives.h>
#include <cmath>
#include "Config.h"
#include "Draw.h"
#include "Game.h"
#include "World.h"

void Player::resetForMap() {
    attackTimer = attackAnim = comboWindow = 0;
    dashTimer = 0;
    dashCharges = data && data->relics[RELIC_PHASE_ENGINE] ? 2 : 1;
    parryTimer = 0;
    invuln = 1.0f;   // 剛進地圖給 1 秒無敵
    slowTimer = hurtFlash = 0;
    kx = ky = 0;
    dead = false;
    deathTimer = 0;
}

float Player::cooldownMul() const {
    return data->relics[RELIC_FRACTURED_CLOCK] ? 0.7f : 1.0f;
}

// ============================================================
//  每影格更新
// ============================================================
void Player::update(World& w, float dt) {
    PlayerData& d = *data;
    pendingAction = ACT_NONE;

    if (dead) {
        deathTimer += dt;
        if (deathTimer > 1.4f && deathTimer - dt <= 1.4f) w.request(REQ_PLAYER_DIED);
        return;
    }

    // ---- 冷卻與計時器 ----
    float cd = dt / cooldownMul();   // 有碎裂時鐘時冷卻跑得比較快
    attackTimer -= dt;
    attackAnim -= dt;
    comboWindow -= dt;
    dashCooldown -= cd;
    parryTimer -= dt;
    parryCooldown -= dt;
    skillCooldown -= cd;
    echoCooldown -= cd;
    invuln -= dt;
    aegisTimer -= dt;
    slowTimer -= dt;
    hurtFlash -= dt;
    int maxDash = d.relics[RELIC_PHASE_ENGINE] ? 2 : 1;
    if (dashCooldown <= 0 && dashCharges < maxDash) {
        dashCharges++;
        dashCooldown = dashCharges < maxDash ? cfg::DASH_COOLDOWN : 0;
    }
    d.energy = std::min(d.maxEnergy, d.energy + 4.0f * dt);   // 能量自然回復

    // ---- 方向：用鍵盤決定（不跟著滑鼠）----
    // 只有 A / D 會讓人物轉身；攻擊方向 = 最後一次移動的方向（按 W / S 可以往上、往下打）
    Input& in = w.game.input;
    float ix = (in.down(ALLEGRO_KEY_D) ? 1.0f : 0.0f) - (in.down(ALLEGRO_KEY_A) ? 1.0f : 0.0f);
    float iy = (in.down(ALLEGRO_KEY_S) ? 1.0f : 0.0f) - (in.down(ALLEGRO_KEY_W) ? 1.0f : 0.0f);
    if (ix != 0) facing = ix > 0 ? 1 : -1;
    if (ix != 0 || iy != 0) aim = std::atan2(iy, ix);

    handleActions(w);
    handleMovement(w, dt);
    handleHazards(w, dt);
    pickAnimation(dt);

    // ---- 記錄這一格給時間殘影 ----
    EchoFrame f;
    f.x = x;
    f.y = y;
    f.aim = aim;
    f.facing = facing;
    f.animFrame = animFrame;
    f.action = pendingAction;
    f.weapon = d.weapon;
    f.combo = combo;
    w.recorder.record(f);
}

void Player::handleActions(World& w) {
    PlayerData& d = *data;
    Input& in = w.game.input;
    Audio& audio = w.game.audio;

    // 切換武器：1 2 3 或 Tab
    for (int i = 0; i < WEAPON_COUNT; i++)
        if (in.pressed(ALLEGRO_KEY_1 + i) && d.weapons[i] && d.weapon != i) {
            d.weapon = i;
            audio.play("select");
            w.fx.text(x, y - 20, weaponInfo(i).name, draw::hex(draw::HERO));
        }
    if (in.pressed(ALLEGRO_KEY_TAB)) {
        for (int k = 1; k <= WEAPON_COUNT; k++) {
            int next = (d.weapon + k) % WEAPON_COUNT;
            if (d.weapons[next]) {
                if (next != d.weapon) {
                    d.weapon = next;
                    audio.play("select");
                    w.fx.text(x, y - 20, weaponInfo(next).name, draw::hex(draw::HERO));
                }
                break;
            }
        }
    }

    // 衝刺：Space / Shift
    if ((in.pressed(ALLEGRO_KEY_SPACE) || in.pressed(ALLEGRO_KEY_LSHIFT)) && dashCharges > 0 && dashTimer <= 0) {
        float mxIn = (in.down(ALLEGRO_KEY_D) ? 1.0f : 0.0f) - (in.down(ALLEGRO_KEY_A) ? 1.0f : 0.0f);
        float myIn = (in.down(ALLEGRO_KEY_S) ? 1.0f : 0.0f) - (in.down(ALLEGRO_KEY_W) ? 1.0f : 0.0f);
        if (mxIn == 0 && myIn == 0) { mxIn = std::cos(aim); myIn = std::sin(aim); }
        float len = std::sqrt(mxIn * mxIn + myIn * myIn);
        dashX = mxIn / len;
        dashY = myIn / len;
        dashTimer = cfg::DASH_TIME;
        dashCharges--;
        if (dashCooldown <= 0) dashCooldown = cfg::DASH_COOLDOWN;
        dashId++;
        pendingAction = ACT_DASH;
        audio.play("dash", 0.6f);
        w.fx.ring(x, y - 4, 2, 14, 0.25f, draw::hex(draw::TIME), 1.5f);
        // Phase Engine：身後噴出雙尾焰（原圖尾焰朝右，往右衝時翻轉成朝左）
        if (d.relics[RELIC_PHASE_ENGINE]) w.relicFx(RELIC_PHASE_ENGINE, x - dashX * 14, centerY() - dashY * 8, 30, dashX > 0);
    }

    // 攻擊：滑鼠左鍵 / J（按住可以連續攻擊）
    bool attackInput = in.mouseDown(1) || in.down(ALLEGRO_KEY_J);
    if (attackInput && attackTimer <= 0 && dashTimer <= 0) {
        const WeaponInfo& wi = weaponInfo(d.weapon);
        if (d.weapon == WEAPON_SWORD) combo = comboWindow > 0 ? (combo + 1) % 3 : 0;
        else combo = 0;
        attackTimer = wi.cooldown * (combo == 2 ? 1.5f : 1.0f);
        attackAnim = 0.16f;
        comboWindow = attackTimer + 0.3f;
        pendingAction = ACT_ATTACK;
        w.weaponAttack(x, centerY(), aim, d.weapon, combo, false);
    }

    // 完美格擋：滑鼠右鍵 / K
    if ((in.mousePressed(2) || in.pressed(ALLEGRO_KEY_K)) && parryCooldown <= 0) {
        parryTimer = cfg::PARRY_WINDOW;
        parryCooldown = cfg::PARRY_COOLDOWN;
        w.fx.ring(x, centerY(), 4, 12, 0.2f, draw::hex(draw::GOLD), 1.5f);
    }

    // 時空震盪：Q
    float cost = cfg::SHOCKWAVE_COST - (d.relics[RELIC_OVERCLOCK_COIL] ? 10.0f : 0.0f);
    if (in.pressed(ALLEGRO_KEY_Q)) {
        if (skillCooldown <= 0 && d.energy >= cost) {
            d.energy -= cost;
            skillCooldown = cfg::SHOCKWAVE_COOLDOWN;
            pendingAction = ACT_SKILL;
            if (d.relics[RELIC_OVERCLOCK_COIL]) rift = std::min(100.0f, rift + 15);
            w.shockwave(x, centerY(), false);
            if (d.relics[RELIC_FRACTURED_CLOCK]) w.relicFx(RELIC_FRACTURED_CLOCK, x, y - 4, 48);
            if (d.relics[RELIC_OVERCLOCK_COIL]) w.relicFx(RELIC_OVERCLOCK_COIL, x, centerY(), 40);
        } else {
            audio.play("error", 0.5f);
        }
    }

    // 召喚時間殘影：E
    if (in.pressed(ALLEGRO_KEY_E)) {
        if (echoCooldown <= 0 && d.energy >= cfg::ECHO_ENERGY_COST && w.recorder.canSummon()) {
            d.energy -= cfg::ECHO_ENERGY_COST;
            echoCooldown = cfg::ECHO_COOLDOWN;
            w.summonEcho();
        } else {
            audio.play("error", 0.5f);
            if (!w.recorder.canSummon()) w.fx.text(x, y - 22, "Not enough timeline", draw::hex(draw::TIME));
        }
    }

    // 時間裂解：R（需要充能 100）
    if (in.pressed(ALLEGRO_KEY_R)) {
        if (rift >= 100) {
            rift = 0;
            w.riftTimer = cfg::RIFT_DURATION;
            audio.play("rift");
            w.fx.ring(x, centerY(), 4, 220, 0.8f, draw::hex(draw::ANOMALY), 4);
            w.fx.flash(draw::hex(draw::ANOMALY), 0.35f);
            w.fx.text(x, y - 24, "TIME RIFT", draw::hex(draw::ANOMALY), true);
        } else {
            audio.play("error", 0.5f);
        }
    }

    // 快速使用修復套件：H
    if (in.pressed(ALLEGRO_KEY_H)) {
        if (d.items[ITEM_REPAIR_KIT] > 0 && d.hp < d.maxHp) {
            d.items[ITEM_REPAIR_KIT]--;
            d.hp = std::min(d.maxHp, d.hp + 45);
            audio.play("heal");
            w.fx.burst(x, centerY(), 14, draw::hex(0x7CFF9A), 40, 1.5f, 0.6f);
            w.fx.text(x, y - 20, "+45", draw::hex(0x7CFF9A));
        } else {
            audio.play("error", 0.5f);
        }
    }
}

void Player::handleMovement(World& w, float dt) {
    PlayerData& d = *data;
    Input& in = w.game.input;
    float dx = 0, dy = 0;

    if (dashTimer > 0) {
        dashTimer -= dt;
        dx = dashX * cfg::DASH_SPEED * dt;
        dy = dashY * cfg::DASH_SPEED * dt;
        w.fx.afterImage(x, y, 10, facing < 0, draw::hex(draw::TIME), 0.25f);
        if (d.relics[RELIC_THORN_MATRIX]) w.dashContact(x, centerY(), dashId);
    } else {
        float ix = (in.down(ALLEGRO_KEY_D) ? 1.0f : 0.0f) - (in.down(ALLEGRO_KEY_A) ? 1.0f : 0.0f);
        float iy = (in.down(ALLEGRO_KEY_S) ? 1.0f : 0.0f) - (in.down(ALLEGRO_KEY_W) ? 1.0f : 0.0f);
        float len = std::sqrt(ix * ix + iy * iy);
        if (len > 0) { ix /= len; iy /= len; }
        float speed = d.speed;
        if (slowTimer > 0) speed *= 0.55f;
        if (attackAnim > 0 && d.weapon == WEAPON_BLADE) speed *= 0.4f;
        dx = ix * speed * dt;
        dy = iy * speed * dt;
        if (len > 0) {
            stepTimer -= dt;
            if (stepTimer <= 0) {
                stepTimer = 0.32f;
                w.game.audio.play("step", 0.18f);
            }
        }
    }

    // 輸送帶
    int tx = (int)std::floor(x / cfg::TILE), ty = (int)std::floor(y / cfg::TILE);
    dx += w.map.conveyor(tx, ty) * 45.0f * dt;

    // 擊退
    dx += kx * dt;
    dy += ky * dt;
    kx *= 0.85f;
    ky *= 0.85f;

    moveBy(w.map, dx, dy, false);
}

void Player::handleHazards(World& w, float dt) {
    int tx = (int)std::floor(x / cfg::TILE), ty = (int)std::floor(y / cfg::TILE);
    char c = w.map.at(tx, ty);
    if (c == '~' && dashTimer <= 0) {
        // 危險池：持續扣血（衝刺中可以飛越）
        hazardTick -= dt;
        if (hazardTick <= 0) {
            hazardTick = 0.25f;
            if (aegisTimer <= 0) {
                data->hp -= 6;
                hurtFlash = 0.1f;
                w.fx.burst(x, y, 4, draw::hex(0xFF8A3A), 30);
                if (data->hp <= 0) takeDamage(w, 1, x, y, false);
            }
        }
    }
    if (w.map.ventFiring(tx, ty)) takeDamage(w, 16, x, y + 4, false);
    if (w.map.laserOn(tx, ty)) takeDamage(w, 14, x, y, false);
}

// ============================================================
//  受傷與完美格擋
// ============================================================
bool Player::takeDamage(World& w, float dmg, float srcX, float srcY, bool parryable) {
    PlayerData& d = *data;
    if (dead) return false;

    if (parryable && parryTimer > 0) {
        // 完美格擋成功
        parryTimer = 0;
        parryCooldown = 0;
        float gain = 15 + (d.relics[RELIC_GOLDEN_CIRCUIT] ? 15.0f : 0.0f);
        d.energy = std::min(d.maxEnergy, d.energy + gain);
        if (d.relics[RELIC_GOLDEN_CIRCUIT]) d.hp = std::min(d.maxHp, d.hp + 8);
        rift = std::min(100.0f, rift + 10);
        invuln = 0.3f;
        w.progress().stats.parries++;
        if (w.progress().stats.parries >= 10 && w.progress().unlock(ACH_PARRY_MASTER))
            w.request(REQ_BANNER, "Achievement: Perfect Timing");
        w.game.audio.play("parry", 0.8f);
        w.fx.hitstop(6);
        w.fx.shake(3);
        w.fx.ring(x, centerY(), 6, 30, 0.3f, draw::hex(draw::GOLD), 3);
        w.fx.burst(x, centerY(), 16, draw::hex(draw::GOLD), 90, 1.5f, 0.4f, 2);
        w.fx.text(x, y - 22, "PERFECT", draw::hex(draw::GOLD), true);
        if (d.relics[RELIC_GOLDEN_CIRCUIT]) w.relicFx(RELIC_GOLDEN_CIRCUIT, x, centerY(), 36);
        return true;
    }
    if (invuln > 0 || dashTimer > 0 || aegisTimer > 0) return false;

    if (w.bossFight) dmg *= cfg::BOSS_DAMAGE_TAKEN;   // Boss 戰受到的傷害較低（見 Config.h）
    float real = std::max(1.0f, dmg - d.defense);
    d.hp -= real;
    invuln = cfg::INVULN_AFTER_HIT;
    hurtFlash = 0.25f;
    w.progress().stats.damageTaken += (int)real;
    if (w.bossFight) w.tookDamageInBoss = true;
    float ang = std::atan2(y - srcY, x - srcX);
    kx = std::cos(ang) * 140;
    ky = std::sin(ang) * 140;
    w.game.audio.play("hurt", 0.8f);
    w.fx.shake(4);
    w.fx.hitstop(3);
    w.fx.flash(draw::hex(draw::DANGER), 0.25f);
    w.fx.burst(x, centerY(), 10, draw::hex(draw::DANGER), 60);
    w.fx.text(x, y - 18, "-" + std::to_string((int)real), draw::hex(draw::DANGER));

    if (d.hp <= 0) {
        // 倒帶之心：回到 3 秒前（直接使用殘影記錄器的資料）
        const EchoFrame* past = w.recorder.framesAgo(180);
        if (d.relics[RELIC_REWIND_HEART] && !w.rewindUsed && past) {
            w.rewindUsed = true;
            d.hp = 1;
            w.fx.ring(x, centerY(), 4, 40, 0.5f, draw::hex(draw::TIME), 3);
            x = past->x;
            y = past->y;
            kx = ky = 0;
            invuln = 2.0f;
            w.game.audio.play("rift");
            w.fx.flash(draw::hex(draw::TIME), 0.6f);
            w.fx.text(x, y - 24, "REWIND", draw::hex(draw::TIME), true);
            w.relicFx(RELIC_REWIND_HEART, x, centerY(), 44);
        } else {
            d.hp = 0;
            dead = true;
            deathTimer = 0;
            w.progress().stats.deaths++;
            w.fx.burst(x, centerY(), 40, draw::hex(draw::HERO), 80, 2, 1.0f);
            w.fx.burst(x, centerY(), 20, draw::hex(draw::TIME), 50, 3, 1.2f, 1);
            w.fx.shake(8);
        }
    }
    return false;
}

void Player::pickAnimation(float dt) {
    animTime += dt;
    // 用上一幀到這一幀的位移判斷是否在走路（不需要再讀一次輸入）
    bool moving = std::fabs(x - prevX) + std::fabs(y - prevY) > 0.3f;
    prevX = x;
    prevY = y;
    if (hurtFlash > 0.1f) animFrame = 11;
    else if (dashTimer > 0) animFrame = 10;
    else if (attackAnim > 0) animFrame = attackAnim > 0.08f ? 8 : 9;
    else if (moving) animFrame = 4 + (int)(animTime / 0.1f) % 4;
    else animFrame = (int)(animTime / 0.22f) % 4;
}

// ============================================================
//  繪製
// ============================================================
void Player::draw(World& w) {
    const Assets& a = w.game.assets;
    ALLEGRO_BITMAP* hero = a.bmp("sprites/hero");
    ALLEGRO_BITMAP* tiles = a.bmp("sprites/tileset");

    // 陰影
    al_draw_filled_ellipse(x, y, 6, 2.5f, draw::col(0, 0, 0, 0.45f));

    if (dead) {
        float t = std::min(1.0f, deathTimer / 1.0f);
        draw::hero(hero, 11, x, y, facing < 0, draw::col(255, 255, 255, 1 - t));
        return;
    }

    // 受傷無敵時閃爍
    bool blink = invuln > 0 && hurtFlash <= 0 && ((int)(invuln * 20) % 2 == 0) && invuln < cfg::INVULN_AFTER_HIT;
    ALLEGRO_COLOR tint = blink ? draw::col(255, 255, 255, 0.45f) : al_map_rgb(255, 255, 255);

    // 武器（在角色後方或前方，依朝向）
    const WeaponInfo& wi = weaponInfo(data->weapon);
    float handX = x + facing * 3, handY = centerY() + 2;
    float swing = 0;
    if (attackAnim > 0 && data->weapon != WEAPON_GUN) {
        float t = 1.0f - attackAnim / 0.16f;
        swing = (combo % 2 == 0 ? -1.3f : 1.3f) * (1 - 2 * t);
    }
    auto drawWeapon = [&]() {
        if (data->weapon == WEAPON_GUN) {
            al_draw_tinted_scaled_rotated_bitmap_region(tiles, wi.iconX, wi.iconY, wi.iconW, wi.iconH, tint, 4, 8,
                                                        handX, handY, 0.8f, 0.8f, aim,
                                                        facing < 0 ? ALLEGRO_FLIP_VERTICAL : 0);
        } else {
            al_draw_tinted_scaled_rotated_bitmap_region(tiles, wi.iconX, wi.iconY, wi.iconW, wi.iconH, tint, 8, 28,
                                                        handX, handY, 0.55f, 0.55f, aim + swing + 1.5708f, 0);
        }
    };
    bool weaponBehind = std::sin(aim) < 0;
    if (weaponBehind) drawWeapon();
    draw::hero(hero, animFrame, x, y, facing < 0, tint);
    if (hurtFlash > 0) {
        draw::additive();
        draw::hero(hero, animFrame, x, y, facing < 0, draw::col(255, 120, 120, hurtFlash * 3));
        draw::normal();
    }
    if (!weaponBehind) drawWeapon();

    // 格擋與神盾的光效
    if (parryTimer > 0) draw::glow(a.bmp("fx/ring"), x, centerY(), 26, draw::hex(draw::GOLD, 0.8f));
    if (aegisTimer > 0) draw::glow(a.bmp("fx/ring"), x, centerY(), 24, draw::hex(0x6AA8FF, 0.6f));
    draw::glow(a.bmp("fx/glow"), x, centerY(), 26, draw::hex(draw::HERO, 0.18f));
}
