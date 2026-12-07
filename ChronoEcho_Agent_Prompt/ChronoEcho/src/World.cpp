#include "World.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include "Config.h"
#include "Draw.h"
#include "Game.h"
#include "MapRenderer.h"

static float frand(float a, float b) { return a + (b - a) * (std::rand() / (float)RAND_MAX); }
static float tileCenter(int t) { return t * cfg::TILE + cfg::TILE * 0.5f; }

World::World(Game& g) : game(g) { player.data = &g.progress.player; }

Progress& World::progress() { return game.progress; }

void World::request(RequestType t, const std::string& text, int a, int b) {
    requests.push_back({t, text, a, b});
}

// ============================================================
//  載入地圖：把字元轉成物件
// ============================================================
bool World::loadMap(const std::string& name, int spawnTx, int spawnTy) {
    if (!map.load(name)) return false;
    enemies.clear();
    boss.reset();
    echoes.clear();
    projectiles.clear();
    newProjectiles.clear();
    npcs.clear();
    chests.clear();
    strikes.clear();
    waves.clear();
    zones.clear();
    pickups.clear();
    fx.clear();
    recorder.clear();   // 殘影不能把上一張地圖的動作帶過來
    requests.clear();
    time = 0;
    riftTimer = 0;
    rewindUsed = false;
    for (float& t : relicFxReady) t = 0;
    bossFight = false;
    tookDamageInBoss = false;

    // 檔頭的 chest 行：寶箱內容（依 $ 出現順序）
    std::vector<std::string> chestContents;
    {
        std::ifstream in("assets/maps/" + name + ".txt");
        std::string line;
        while (std::getline(in, line) && line.rfind("---", 0) != 0) {
            if (line.rfind("chest ", 0) == 0) chestContents.push_back(line.substr(6));
        }
    }

    int defaultTx = 1, defaultTy = 1, npcIndex = 0, chestIndex = 0;
    for (int ty = 0; ty < map.h; ty++) {
        for (int tx = 0; tx < map.w; tx++) {
            char c = map.at(tx, ty);
            float px = tileCenter(tx), py = tileCenter(ty) + 4;
            bool consumed = true;
            if (c == '@') { defaultTx = tx; defaultTy = ty; }
            else if (c >= '1' && c <= '8') spawnEnemy((EnemyType)(c - '1'), px, py);
            else if (c == 'x') spawnEnemy(EN_BARREL, px, py);
            else if (c == 'd') spawnEnemy(EN_DUMMY, px, py);
            else if (c == 'N') {
                // npc 格式：id、id@flag（需要旗標才出現）、id!flag（有旗標就消失）
                std::string spec = npcIndex < (int)map.npcIds.size() ? map.npcIds[npcIndex] : "iris";
                npcIndex++;
                std::string id = spec, cond;
                char mode = 0;
                size_t p = spec.find_first_of("@!");
                if (p != std::string::npos) { id = spec.substr(0, p); cond = spec.substr(p + 1); mode = spec[p]; }
                bool show = mode == 0 || (mode == '@' && progress().has(cond)) || (mode == '!' && !progress().has(cond));
                if (show) npcs.emplace_back(id, px, py);
            } else if (c == '$') {
                std::string content = chestIndex < (int)chestContents.size() ? chestContents[chestIndex] : "shards 30";
                std::string flag = "chest_" + name + "_" + std::to_string(chestIndex);
                chestIndex++;
                chests.emplace_back(flag, content, px, py);
                chests.back().opened = progress().has(flag);
            } else if (c == 'W') {
                BossKind k = BOSS_WARDEN;
                if (map.bossKind == "paradox") k = BOSS_PARADOX;
                else if (map.bossKind == "forge") k = BOSS_FORGE;
                else if (map.bossKind == "chronos") k = BOSS_CHRONOS;
                auto b = std::make_unique<Boss>(k, px, py);
                if (challenge || !progress().has(b->flag())) {
                    boss = std::move(b);
                    bossFight = true;
                }
            } else {
                consumed = false;
            }
            if (consumed) map.setTile(tx, ty, '.');
        }
    }

    int sx = spawnTx >= 0 ? spawnTx : defaultTx;
    int sy = spawnTy >= 0 ? spawnTy : defaultTy;
    player.x = tileCenter(sx);
    player.y = tileCenter(sy) + 4;
    player.resetForMap();
    updateCamera(0, true);
    return true;
}

// ============================================================
//  每影格更新
// ============================================================
void World::update(float dt) {
    if (fx.hitstopFrames > 0) {
        // 打擊停頓：世界凍結幾幀，只更新畫面震動
        fx.hitstopFrames--;
        fx.shakeAmount = std::max(0.0f, fx.shakeAmount - 30.0f * dt);
        return;
    }
    time += dt;
    riftTimer -= dt;
    map.update(dt);
    progress().stats.playTime += dt;

    // 導航距離場：以玩家所在格為目標
    map.buildDistanceField((int)std::floor(player.x / cfg::TILE), (int)std::floor(player.y / cfg::TILE));

    player.update(*this, dt);
    for (size_t i = 0; i < echoes.size(); i++) echoes[i]->update(*this, dt);
    for (size_t i = 0; i < enemies.size(); i++) enemies[i]->update(*this, dt);
    if (boss) boss->update(*this, dt);

    // 主角和敵人（含訓練假人）的身體不能重疊：重疊時把主角往外推。
    // 衝刺中可以穿過去（Thorn Matrix 遺物就是衝刺穿過敵人造成傷害）
    if (!player.isDashing() && !player.isDead()) {
        for (auto& e : enemies) {
            if (!e->alive) continue;
            float dx = player.x - e->x, dy = player.y - e->y, d = std::sqrt(dx * dx + dy * dy);
            float minD = player.radius + e->radius;
            if (d < minD && d > 0.01f) player.moveBy(map, dx / d * (minD - d), dy / d * (minD - d), false);
        }
    }
    for (Npc& n : npcs) n.update(*this, dt);
    for (Chest& c : chests) c.update(*this, dt);
    for (Projectile& p : projectiles) p.update(*this, dt);
    projectiles.insert(projectiles.end(), newProjectiles.begin(), newProjectiles.end());
    newProjectiles.clear();

    updateCombatObjects(dt);
    updatePickups(dt);
    updateMechanisms(dt);
    findInteraction();

    // 環境漂浮粒子（每個主題不同）
    static const unsigned moteColor[5] = {0xFFD27A, 0x78F4DF, 0xB49AEB, 0xFF8A3A, 0x9FC8FF};
    if (std::rand() % 4 == 0) {
        float px = camX + frand(0, cfg::VIEW_W), py = camY + frand(0, cfg::VIEW_H);
        float vy = map.theme == 3 ? -18.0f : -5.0f;
        fx.particles.push_back({px, py, frand(-4, 4), vy, 3.0f, 3.0f, 0.6f,
                                draw::hex(moteColor[map.theme % 5], 0.5f), 0, 0.0f});
    }

    fx.update(dt);
    cleanup();
    updateCamera(dt, false);
}

void World::cleanup() {
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
                                 [](const std::unique_ptr<Enemy>& e) { return !e->alive; }),
                  enemies.end());
    echoes.erase(std::remove_if(echoes.begin(), echoes.end(),
                                [](const std::unique_ptr<Echo>& e) { return !e->alive; }),
                 echoes.end());
    projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
                                     [](const Projectile& p) { return !p.alive; }),
                      projectiles.end());
}

void World::updateCamera(float dt, bool snap) {
    float tx = player.x - cfg::VIEW_W / 2, ty = player.centerY() - cfg::VIEW_H / 2;
    // 打 Boss 時鏡頭稍微往 Boss 偏，方便看到招式
    if (boss && boss->alive) {
        // 取兩者中點，但限制偏移量，保證主角不會跑出畫面
        tx += std::clamp((boss->x - player.x) * 0.5f, -cfg::VIEW_W / 2.0f + 60, cfg::VIEW_W / 2.0f - 60);
        // 用 Boss 身體的中心（浮空 Boss 比較高）；上下最多偏 72 px，主角才不會被技能列擋住
        bool floating = boss->kind == BOSS_PARADOX || boss->kind == BOSS_CHRONOS;
        float bossMid = boss->y - (floating ? 45.0f : 28.0f);
        ty += std::clamp((bossMid - player.y) * 0.5f, -cfg::VIEW_H / 2.0f + 48, cfg::VIEW_H / 2.0f - 48);
    }
    float mapW = (float)map.w * cfg::TILE, mapH = (float)map.h * cfg::TILE;
    tx = mapW < cfg::VIEW_W ? (mapW - cfg::VIEW_W) / 2 : std::clamp(tx, 0.0f, mapW - cfg::VIEW_W);
    ty = mapH < cfg::VIEW_H ? (mapH - cfg::VIEW_H) / 2 : std::clamp(ty, -8.0f, mapH - cfg::VIEW_H + 30);   // 下方多留 30px 給技能列
    if (snap) { camX = tx; camY = ty; return; }
    float k = std::min(1.0f, dt * 8.0f);
    camX += (tx - camX) * k;
    camY += (ty - camY) * k;
}

// ---------------- 延遲攻擊、衝擊波、持續傷害區 ----------------
void World::updateCombatObjects(float dt) {
    float es = enemyTimeScale();
    for (Strike& s : strikes) {
        s.delay -= dt * es;
        if (s.delay > 0 || s.damage <= 0) continue;
        bool hitP = false;
        if (s.line) {
            float dx = player.x - s.x, dy = player.y - s.y;
            float t = dx * std::cos(s.angle) + dy * std::sin(s.angle);
            float perp = std::fabs(dx * std::sin(s.angle) - dy * std::cos(s.angle));
            hitP = t > 0 && t < s.length && perp < s.r + player.radius;
        } else {
            hitP = player.distTo(s.x, s.y) < s.r + player.radius;
        }
        if (s.hurtsPlayer && hitP) hurtPlayer(s.damage, s.x, s.y, true);
        if (s.hurtsEnemies)
            for (auto& e : enemies)
                if (e->alive && e->distTo(s.x, s.y) < s.r + e->radius) {
                    Hit h;
                    h.damage = s.damage;
                    h.srcX = s.x;
                    h.srcY = s.y;
                    h.knockback = 120;
                    e->takeHit(*this, h);
                }
        if (!s.line) {
            fx.burst(s.x, s.y, 10, draw::hex(s.color), 60, 1.5f, 0.35f);
            fx.ring(s.x, s.y, s.r * 0.5f, s.r * 1.1f, 0.25f, draw::hex(s.color), 2);
            fx.shake(2);
        }
    }
    strikes.erase(std::remove_if(strikes.begin(), strikes.end(), [](const Strike& s) { return s.delay <= 0; }),
                  strikes.end());

    for (Wave& wv : waves) {
        wv.r += wv.speed * dt * es;
        float d = player.distTo(wv.x, wv.y);
        if (!wv.hitPlayer && std::fabs(d - wv.r) < 5) {
            wv.hitPlayer = true;   // 不管有沒有閃過，每道波只判定一次
            hurtPlayer(wv.damage, wv.x, wv.y, false);
        }
    }
    waves.erase(std::remove_if(waves.begin(), waves.end(), [](const Wave& w) { return w.r > w.maxR; }), waves.end());

    for (Zone& z : zones) {
        z.delay -= dt;
        z.life -= dt;
        if (z.delay > 0) continue;
        z.tick -= dt;
        if (z.tick <= 0 && player.distTo(z.x, z.y) < z.r && !player.isDashing()) {
            z.tick = 0.5f;
            hurtPlayer(z.dps * 0.5f, z.x, z.y, false);
        }
    }
    zones.erase(std::remove_if(zones.begin(), zones.end(), [](const Zone& z) { return z.life <= 0; }), zones.end());
}

// ---------------- 掉落物 ----------------
void World::updatePickups(float dt) {
    PlayerData& d = *player.data;
    float magnet = d.relics[RELIC_CHRONO_MAGNET] ? 84.0f : 28.0f;
    for (Pickup& p : pickups) {
        p.life -= dt;
        float dx = player.x - p.x, dy = (player.y - 6) - p.y, dist = std::sqrt(dx * dx + dy * dy);
        if (dist < magnet && !player.isDead()) {
            p.vx += dx / dist * 600 * dt;
            p.vy += dy / dist * 600 * dt;
        }
        p.vx *= 0.9f;
        p.vy *= 0.9f;
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        if (dist < 7 && !player.isDead()) {
            p.life = 0;
            if (p.kind == PICK_SHARD) {
                int amount = d.relics[RELIC_CHRONO_MAGNET] ? (int)std::ceil(p.amount * 1.25f) : p.amount;
                d.shards += amount;
                if (d.relics[RELIC_CHRONO_MAGNET]) relicFx(RELIC_CHRONO_MAGNET, player.x, player.centerY() + 6, 26, false, 0.7f);
                progress().stats.shardsEarned += amount;
                game.audio.play("shard", 0.35f, 1.0f + frand(0, 0.3f));
            } else if (p.kind == PICK_HEAL) {
                d.hp = std::min(d.maxHp, d.hp + 12);
                fx.text(player.x, player.y - 20, "+12", draw::hex(0x7CFF9A));
                game.audio.play("heal", 0.5f);
            } else {
                d.energy = std::min(d.maxEnergy, d.energy + 20);
                game.audio.play("heal", 0.4f, 1.3f);
            }
        }
    }
    pickups.erase(std::remove_if(pickups.begin(), pickups.end(), [](const Pickup& p) { return p.life <= 0; }),
                  pickups.end());
}

// ---------------- 壓力板、出口 ----------------
void World::updateMechanisms(float) {
    std::vector<std::pair<float, float>> standers;
    if (!player.isDead()) standers.push_back({player.x, player.y - 2});
    for (auto& e : echoes)
        if (e->isActive()) standers.push_back({e->x, e->y - 2});
    int opened = map.updatePlates(standers);
    if (opened >= 0) {
        game.audio.play("door");
        fx.shake(4);
        fx.flash(draw::hex(draw::TIME), 0.2f);
        request(REQ_BANNER, "A sealed gate grinds open.");
        for (auto [gx, gy] : map.findAll((char)('A' + opened)))
            fx.burst(tileCenter(gx), tileCenter(gy), 12, draw::hex(draw::TIME), 50, 1.5f, 0.6f);
    }

    // 站在出口格上 → 換地圖
    if (player.isDead()) return;
    int tx = (int)std::floor(player.x / cfg::TILE), ty = (int)std::floor((player.y - 2) / cfg::TILE);
    char c = map.at(tx, ty);
    if (c >= 'X' && c <= 'Z') {
        for (const MapExit& e : map.exits) {
            if (e.id != c) continue;
            bool bossAlive = boss && boss->alive;
            if ((!e.needFlag.empty() && !progress().has(e.needFlag)) || bossAlive) {
                if (!exitWarned) {
                    exitWarned = true;
                    game.audio.play("error", 0.5f);
                    fx.text(player.x, player.y - 24, "SEALED", draw::hex(draw::DANGER), true);
                }
            } else {
                request(REQ_EXIT, e.target, e.tx, e.ty);
            }
        }
    } else {
        exitWarned = false;
    }
}

// ---------------- 互動提示 ----------------
void World::findInteraction() {
    interactType = -1;
    interactText.clear();
    if (player.isDead()) return;
    float best = 22;
    for (Npc& n : npcs) {
        float d = n.distTo(player.x, player.y);
        if (d < best) { best = d; interactType = 0; interactArg = n.id; interactText = "[F] Talk to " + n.name; }
    }
    for (size_t i = 0; i < chests.size(); i++) {
        float d = chests[i].distTo(player.x, player.y);
        if (!chests[i].opened && d < best) { best = d; interactType = 1; interactA = (int)i; interactText = "[F] Open"; }
    }
    // 存檔終端、時間之門、告示牌（地圖格子）
    int ptx = (int)std::floor(player.x / cfg::TILE), pty = (int)std::floor(player.y / cfg::TILE);
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            int tx = ptx + dx, ty = pty + dy;
            char c = map.at(tx, ty);
            if (c != 'S' && c != 'T' && c != '?') continue;
            float d = std::sqrt(std::pow(tileCenter(tx) - player.x, 2.0f) + std::pow(tileCenter(ty) + 6 - player.y, 2.0f));
            if (d >= best) continue;
            best = d;
            interactA = tx;
            interactB = ty;
            if (c == 'S') { interactType = 2; interactText = "[F] Save & Restore"; }
            else if (c == 'T') { interactType = 3; interactText = "[F] Open the Time Gate"; }
            else { interactType = 4; interactText = "[F] Read"; }
        }

    if (interactType < 0 || !game.input.pressed(ALLEGRO_KEY_F)) return;
    switch (interactType) {
    case 0: request(REQ_TALK, interactArg); break;
    case 1: {
        Chest& ch = chests[interactA];
        ch.opened = true;
        progress().set(ch.flag);
        progress().stats.chestsOpened++;
        game.audio.play("chest");
        fx.burst(ch.x, ch.y - 8, 20, draw::hex(draw::GOLD), 70, 1.5f, 0.6f);
        std::istringstream ss(ch.content);
        std::string kind;
        ss >> kind;
        PlayerData& d = *player.data;
        if (kind == "shards") {
            int n = 30;
            ss >> n;
            dropLoot(ch.x, ch.y - 6, n, 0);
            request(REQ_ITEM_GET, std::to_string(n) + " Chrono Shards");
        } else if (kind == "relic") {
            int r = 0;
            ss >> r;
            if (d.relics[r]) {   // 已經有了（例如先在商店買過）→ 改給碎片
                dropLoot(ch.x, ch.y - 6, 60, 0);
                request(REQ_ITEM_GET, "60 Chrono Shards (relic already owned)");
                break;
            }
            d.relics[r] = true;
            request(REQ_ITEM_GET, std::string("Relic: ") + relicInfo(r).name, 1, r);
            if (d.relicCount() >= 6 && progress().unlock(ACH_RELICS)) request(REQ_BANNER, "Achievement: Relic Keeper");
        } else if (kind == "item") {
            int it = 0, n = 1;
            ss >> it >> n;
            d.items[it] += n;
            request(REQ_ITEM_GET, std::string(itemInfo(it).name) + " x" + std::to_string(n));
        } else if (kind == "weapon") {
            int wpn = 0;
            ss >> wpn;
            d.weapons[wpn] = true;
            request(REQ_ITEM_GET, std::string("Weapon: ") + weaponInfo(wpn).name + "  (press " + std::to_string(wpn + 1) + ")");
        } else if (kind == "gear") {
            int count = 1;
            while (progress().has("gear_" + std::to_string(count))) count++;
            progress().set("gear_" + std::to_string(count));
            request(REQ_ITEM_GET, "Chrono Gear (" + std::to_string(count) + "/3)");
        }
        break;
    }
    case 2:
        // 時間錨啟動動畫（props.png 第 1 列），疊加在原本的時間錨上
        fx.sprite({"sprites/props", cfg::PROP_CELL, 1, 6, tileCenter(interactA), interactB * (float)cfg::TILE + 15,
                   cfg::SPRITE_SCALE, false, true, 0.9f, 0.9f, al_map_rgb(255, 255, 255)});
        request(REQ_SAVE);
        break;
    case 3: request(REQ_TIMEGATE); break;
    case 4: {
        // 找出這是第幾個告示牌（由上到下、由左到右）
        int index = 0;
        for (auto [sx, sy] : map.findAll('?')) {
            if (sx == interactA && sy == interactB) break;
            index++;
        }
        request(REQ_SIGN, index < (int)map.signs.size() ? map.signs[index] : "...");
        break;
    }
    }
}

// ============================================================
//  戰鬥
// ============================================================
Entity* World::targetFor(float x, float y) {
    Entity* best = &player;
    float bestD = player.distTo(x, y);
    for (auto& e : echoes) {
        if (!e->isActive()) continue;
        float d = e->distTo(x, y) * 0.8f;   // 殘影稍微更吸引敵人（誘餌）
        if (d < bestD) { bestD = d; best = e.get(); }
    }
    return best;
}

float World::enemyTimeScale() const { return riftTimer > 0 ? cfg::RIFT_SLOW : 1.0f; }

float World::playerDamage(float mul, bool fromEcho, bool& crit) {
    const PlayerData& d = *player.data;
    float dmg = d.attack * mul;
    if (d.relics[RELIC_BLOODLESS_CORE] && d.hp < d.maxHp * 0.35f) dmg *= 1.5f;
    crit = frand(0, 1) < d.crit;
    if (crit) dmg *= 1.8f;
    if (fromEcho) dmg *= (d.relics[RELIC_PHANTOM_BLADE] ? 1.0f : cfg::ECHO_DAMAGE_RATIO) * d.echoPower;
    return dmg;
}

void World::weaponAttack(float x, float y, float aim, int weapon, int combo, bool fromEcho) {
    const WeaponInfo& wi = weaponInfo(weapon);
    unsigned color = fromEcho ? draw::TIME : draw::HERO;
    Hit hit;
    hit.fromEcho = fromEcho;
    hit.srcX = x;
    hit.srcY = y;
    float vol = fromEcho ? 0.25f : 0.45f;
    if (weapon == WEAPON_SWORD) {
        bool finisher = combo == 2;
        hit.damage = playerDamage(wi.damageMul * (finisher ? 1.6f : 1.0f), fromEcho, hit.crit);
        hit.knockback = finisher ? 170.0f : 60.0f;
        meleeArc(x, y, aim, wi.range, 1.9f, hit);
        fx.slash(x + std::cos(aim) * 10, y + std::sin(aim) * 10, aim, finisher ? 46.0f : 34.0f, draw::hex(color),
                 combo == 1);
        game.audio.play("swing", vol, 1.1f + combo * 0.12f);
        if (finisher && !fromEcho) fx.shake(2);
        if (fromEcho && player.data->relics[RELIC_PHANTOM_BLADE])
            relicFx(RELIC_PHANTOM_BLADE, x + std::cos(aim) * 14, y + std::sin(aim) * 10, 36, std::cos(aim) < 0);
        if (!fromEcho && player.data->relics[RELIC_BLOODLESS_CORE] && player.data->hp < player.data->maxHp * 0.35f)
            relicFx(RELIC_BLOODLESS_CORE, player.x, player.centerY(), 34, false, 0.8f);
    } else if (weapon == WEAPON_GUN) {
        bool lens = player.data->relics[RELIC_QUANTUM_LENS];
        float range = wi.range * (lens ? 1.6f : 1.0f);
        Projectile p(PROJ_BOLT, x + std::cos(aim) * 8, y + std::sin(aim) * 8, std::cos(aim) * 260,
                     std::sin(aim) * 260, playerDamage(wi.damageMul, fromEcho, hit.crit), true);
        p.life = range / 260.0f;
        p.pierce = lens;
        p.fromEcho = fromEcho;
        spawnProjectile(p);
        if (lens && !fromEcho)   // Quantum Lens：槍口的瞄準掃描光
            relicFx(RELIC_QUANTUM_LENS, x + std::cos(aim) * 14, y + std::sin(aim) * 14, 32, false, 0.3f);
        fx.burst(x + std::cos(aim) * 10, y + std::sin(aim) * 10, 3, draw::hex(color), 40, 1, 0.15f);
        game.audio.play("shoot", vol * 0.8f, 1.0f + frand(0, 0.1f));
    } else {
        hit.damage = playerDamage(wi.damageMul, fromEcho, hit.crit);
        hit.knockback = 220;
        hit.heavy = true;
        meleeArc(x, y, aim, wi.range, 2.8f, hit);
        fx.slash(x + std::cos(aim) * 12, y + std::sin(aim) * 12, aim, 60, draw::hex(color));
        game.audio.play("swing", vol, 0.7f);
        if (!fromEcho) fx.shake(3);
    }
}

int World::meleeArc(float x, float y, float aim, float range, float arcRad, const Hit& hit) {
    int count = 0;
    auto inArc = [&](float tx, float ty, float r) {
        float dx = tx - x, dy = ty - y, d = std::sqrt(dx * dx + dy * dy);
        if (d > range + r) return false;
        if (d < 6) return true;
        float diff = std::fabs(std::remainder(std::atan2(dy, dx) - aim, 6.2832f));
        return diff <= arcRad / 2;
    };
    for (size_t i = 0; i < enemies.size(); i++) {
        Enemy& e = *enemies[i];
        if (!e.alive || e.invisible) continue;
        if (inArc(e.x, e.centerY(), e.radius)) {
            e.takeHit(*this, hit);
            count++;
        }
    }
    if (boss && boss->alive) {
        for (size_t i = 0; i < boss->nodes.size(); i++)
            if (inArc(boss->nodes[i].x, boss->nodes[i].y - 10, 7)) boss->hitNode(*this, i, hit);
        if (inArc(boss->x, boss->y - 14, 14)) {
            boss->takeHit(*this, hit);
            count++;
        }
    }
    // 近戰可以把敵人的子彈砍掉
    if (hit.melee)
        for (Projectile& p : projectiles)
            if (!p.fromPlayer && p.alive && inArc(p.x, p.y, 2)) {
                p.alive = false;
                fx.burst(p.x, p.y, 5, draw::hex(draw::GOLD), 40, 1, 0.2f);
            }
    return count;
}

void World::shockwave(float x, float y, bool fromEcho) {
    Hit hit;
    hit.damage = playerDamage(1.5f, fromEcho, hit.crit);
    hit.knockback = 230;
    hit.heavy = true;
    hit.fromEcho = fromEcho;
    hit.srcX = x;
    hit.srcY = y;
    meleeArc(x, y, 0, cfg::SHOCKWAVE_RADIUS, 6.3f, hit);
    for (Projectile& p : projectiles)
        if (!p.fromPlayer && p.distTo(x, y) < cfg::SHOCKWAVE_RADIUS) p.alive = false;

    unsigned color = fromEcho ? draw::TIME : 0x9FF8EC;
    fx.ring(x, y, 4, cfg::SHOCKWAVE_RADIUS, 0.35f, draw::hex(color), 4);
    fx.ring(x, y, 2, cfg::SHOCKWAVE_RADIUS * 0.7f, 0.25f, draw::hex(0xFFFFFF), 2);
    fx.burst(x, y, 24, draw::hex(color), 140, 1.5f, 0.4f);
    fx.shake(fromEcho ? 2 : 5);
    game.audio.play("shockwave", fromEcho ? 0.35f : 0.7f);

    // 時空震盪可以打破隱藏牆
    int r = (int)(cfg::SHOCKWAVE_RADIUS / cfg::TILE) + 1;
    int ctx = (int)(x / cfg::TILE), cty = (int)(y / cfg::TILE);
    for (int ty = cty - r; ty <= cty + r; ty++)
        for (int tx = ctx - r; tx <= ctx + r; tx++) {
            if (map.at(tx, ty) != '%') continue;
            float d = std::sqrt(std::pow(tileCenter(tx) - x, 2.0f) + std::pow(tileCenter(ty) - y, 2.0f));
            if (d > cfg::SHOCKWAVE_RADIUS + 10) continue;
            map.setTile(tx, ty, '.');
            fx.burst(tileCenter(tx), tileCenter(ty), 20, draw::hex(0x8AA0A8), 80, 2, 0.7f);
            game.audio.play("explode", 0.6f);
            if (!progress().has("secret_" + map.name)) {
                progress().set("secret_" + map.name);
                request(REQ_BANNER, "A hidden passage!");
                if (progress().unlock(ACH_SECRET)) request(REQ_BANNER, "Achievement: Buried Past");
            }
        }
}

void World::dashContact(float x, float y, int dashId) {
    for (auto& e : enemies) {
        if (!e->alive || e->lastDashId == dashId || e->distTo(x, y + 7) > e->radius + 8) continue;
        e->lastDashId = dashId;
        Hit h;
        h.damage = playerDamage(0.8f, false, h.crit);
        h.srcX = x;
        h.srcY = y;
        h.knockback = 80;
        e->takeHit(*this, h);
        relicFx(RELIC_THORN_MATRIX, e->x, e->centerY(), 34);
    }
}

bool World::hurtPlayer(float dmg, float srcX, float srcY, bool parryable) {
    return player.takeDamage(*this, dmg, srcX, srcY, parryable);
}

void World::explode(float x, float y, float radius, float damage, bool hurtsPlayer) {
    fx.burst(x, y, 30, draw::hex(0xFF9A4A), 120, 2, 0.6f);
    fx.burst(x, y, 10, draw::hex(0xFFE0A0), 60, 10, 0.5f, 1);
    fx.burst(x, y, 6, draw::col(80, 80, 80, 0.6f), 30, 14, 1.0f, 3);
    fx.ring(x, y, 4, radius, 0.3f, draw::hex(0xFFB060), 3);
    fx.shake(6);
    game.audio.play("explode", 0.7f);
    Hit h;
    h.damage = damage;
    h.srcX = x;
    h.srcY = y;
    h.knockback = 200;
    h.heavy = true;
    h.melee = false;
    for (size_t i = 0; i < enemies.size(); i++) {
        Enemy& e = *enemies[i];
        if (e.alive && e.distTo(x, y) < radius + e.radius) e.takeHit(*this, h);
    }
    if (boss && boss->alive && boss->distTo(x, y) < radius + boss->radius) boss->takeHit(*this, h);
    if (hurtsPlayer && player.distTo(x, y) < radius + player.radius) hurtPlayer(damage, x, y, false);
}

void World::strikeCircle(float x, float y, float r, float delay, float dmg, unsigned color, bool hurtsEnemies) {
    strikes.push_back({false, x, y, r, 0, 0, delay, delay, dmg, true, hurtsEnemies, color});
}

void World::strikeLine(float x, float y, float angle, float length, float halfW, float delay, float dmg,
                       unsigned color) {
    strikes.push_back({true, x, y, halfW, angle, length, delay, delay, dmg, true, false, color});
}

void World::addWave(float x, float y, float speed, float maxR, float dmg, unsigned color) {
    waves.push_back({x, y, 4, speed, maxR, dmg, false, color});
}

void World::addZone(float x, float y, float r, float life, float dps, unsigned color) {
    zones.push_back({x, y, r, life + 0.9f, dps, color, 0.9f, 0});
}

Enemy* World::spawnEnemy(EnemyType t, float x, float y) {
    enemies.push_back(std::make_unique<Enemy>(t, x, y));
    return enemies.back().get();
}

void World::dropLoot(float x, float y, int shards, int healChance) {
    while (shards > 0) {
        int amount = std::min(shards, shards > 20 ? 10 : 3);
        shards -= amount;
        float a = frand(0, 6.28f), sp = frand(30, 90);
        pickups.push_back({x, y, std::cos(a) * sp, std::sin(a) * sp, PICK_SHARD, amount, 20});
    }
    if (std::rand() % 100 < healChance) {
        float a = frand(0, 6.28f);
        pickups.push_back({x, y, std::cos(a) * 50, std::sin(a) * 50, PICK_HEAL, 12, 20});
    }
    if (std::rand() % 100 < healChance / 2) {
        float a = frand(0, 6.28f);
        pickups.push_back({x, y, std::cos(a) * 50, std::sin(a) * 50, PICK_ENERGY, 20, 20});
    }
}

void World::gainExp(int amount) {
    int ups = player.data->addExp(amount);
    for (int i = 0; i < ups; i++) request(REQ_LEVEL_UP);
    if (ups > 0) {
        game.audio.play("levelup");
        fx.text(player.x, player.y - 30, "LEVEL UP", draw::hex(draw::GOLD), true);
        fx.ring(player.x, player.centerY(), 4, 40, 0.5f, draw::hex(draw::GOLD), 3);
    }
}

void World::onEnemyKilled(Enemy& e, bool byEcho) {
    if (!e.isEnemyLike()) return;
    const EnemyInfo& info = enemyInfo(e.type);
    Progress& p = progress();
    p.stats.kills++;
    if (e.type < ENEMY_KINDS) {
        p.enemyKilled[e.type]++;
        p.enemySeen[e.type] = 1;
    }
    if (byEcho) {
        p.stats.echoKills++;
        if (p.stats.echoKills >= 20 && p.unlock(ACH_ECHO_HUNTER)) request(REQ_BANNER, "Achievement: Echo Hunter");
    }
    fx.shake(2);
    gainExp(info.exp);
    dropLoot(e.x, e.y - 6, info.shards, 18);
}

void World::onBossKilled() {
    Progress& p = progress();
    boss->spawnDeathAnim(*this);   // 純視覺：Boss 倒下的動畫交給特效系統播放
    p.set(boss->flag());
    p.bossKilled[boss->kind]++;
    bossFight = false;
    fx.flash(draw::hex(0xFFFFFF), 0.9f);
    fx.shake(14);
    fx.hitstop(20);
    game.audio.play("boom");
    for (int i = 0; i < 4; i++)
        fx.burst(boss->x, boss->y - 16, 30, draw::hex(i % 2 ? draw::TIME : draw::GOLD), 160, 2, 1.2f);
    fx.ring(boss->x, boss->y - 16, 8, 140, 1.0f, draw::hex(draw::TIME), 5);
    for (auto& e : enemies) e->alive = false;   // Boss 死亡時召喚物一起消失
    strikes.clear();
    waves.clear();
    for (Projectile& pr : projectiles)
        if (!pr.fromPlayer) pr.alive = false;
    if (!tookDamageInBoss && p.unlock(ACH_FLAWLESS_BOSS)) request(REQ_BANNER, "Achievement: Untouched");
    // 經驗、碎片、遺物由 PlayScene::onBossDefeated 直接加入（不用撿、不用選）
    request(REQ_BOSS_DEFEATED, boss->name(), boss->kind);
}

void World::relicFx(int relic, float x, float y, float size, bool flip, float minGap) {
    if (relic < 0 || relic >= RELIC_COUNT || time < relicFxReady[relic]) return;
    relicFxReady[relic] = time + minGap;
    const int cell = 96;   // relic_vfx.png 每格 96 x 96，每列 8 格
    float scale = size / cell;
    fx.sprite({"fx/relic_vfx", cell, relic, 8, x, y + size / 2, scale, flip, true, 0.45f, 0.45f,
               al_map_rgb(255, 255, 255)});
}

void World::summonEcho() {
    std::vector<EchoFrame> frames = recorder.snapshot();
    int loops = player.data->relics[RELIC_ECHO_BATTERY] ? 2 : 1;
    if (echoes.size() >= 2) echoes.erase(echoes.begin());   // 最多同時兩個殘影
    echoes.push_back(std::make_unique<Echo>(std::move(frames), loops));
    Echo& e = *echoes.back();
    game.audio.play("echo", 0.8f);
    if (loops > 1) relicFx(RELIC_ECHO_BATTERY, e.x, e.centerY(), 34);   // Echo Battery：充能脈衝
    fx.ring(e.x, e.centerY(), 2, 26, 0.4f, draw::hex(draw::TIME), 3);
    fx.burst(e.x, e.centerY(), 20, draw::hex(draw::TIME), 60, 1.5f, 0.6f);
    fx.ring(player.x, player.centerY(), 2, 18, 0.3f, draw::hex(draw::TIME), 2);
    fx.text(player.x, player.y - 24, "ECHO", draw::hex(draw::TIME), true);
}

// ============================================================
//  繪製
// ============================================================
void World::draw() {
    const MapTheme& theme = mapTheme(map.theme);
    al_clear_to_color(draw::hex(theme.background));

    // 鏡頭震動
    float sx = 0, sy = 0;
    if (game.settings.screenShake && fx.shakeAmount > 0) {
        sx = frand(-fx.shakeAmount, fx.shakeAmount) * 0.35f;
        sy = frand(-fx.shakeAmount, fx.shakeAmount) * 0.35f;
    }
    float cx = std::round((camX + sx) * cfg::PIXEL_SCALE) / cfg::PIXEL_SCALE;
    float cy = std::round((camY + sy) * cfg::PIXEL_SCALE) / cfg::PIXEL_SCALE;

    ALLEGRO_TRANSFORM t;
    al_identity_transform(&t);
    al_translate_transform(&t, -cx, -cy);
    al_scale_transform(&t, cfg::PIXEL_SCALE, cfg::PIXEL_SCALE);
    al_use_transform(&t);

    int tx0 = (int)std::floor(cx / cfg::TILE) - 1, ty0 = (int)std::floor(cy / cfg::TILE) - 1;
    int tx1 = tx0 + (int)(cfg::VIEW_W / cfg::TILE) + 3, ty1 = ty0 + (int)(cfg::VIEW_H / cfg::TILE) + 4;

    // 1) 地面層
    drawGround(*this, tx0, ty0, tx1, ty1);
    const Assets& a = game.assets;
    for (const Zone& z : zones) {
        float pulse = 0.5f + 0.5f * std::sin(time * 8);
        if (z.delay > 0) al_draw_circle(z.x, z.y, z.r, draw::hex(z.color, 0.4f + 0.3f * pulse), 1);
        else {
            al_draw_filled_ellipse(z.x, z.y, z.r, z.r * 0.8f, draw::hex(z.color, 0.35f + 0.1f * pulse));
            draw::glow(a.bmp("fx/glow"), z.x, z.y, z.r * 2.5f, draw::hex(z.color, 0.3f));
        }
    }
    for (const Strike& s : strikes) {
        float prog = 1.0f - s.delay / s.maxDelay;   // 預警逐漸填滿
        ALLEGRO_COLOR edge = draw::hex(s.color, 0.8f), fill = draw::hex(s.color, 0.15f + 0.25f * prog);
        if (s.line) {
            float ca = std::cos(s.angle), sa = std::sin(s.angle);
            float nx = -sa * s.r, ny = ca * s.r;
            float ex = s.x + ca * s.length, ey = s.y + sa * s.length;
            float px = s.x + ca * s.length * prog, py = s.y + sa * s.length * prog;
            al_draw_filled_triangle(s.x + nx, s.y + ny, px + nx, py + ny, px - nx, py - ny, fill);
            al_draw_filled_triangle(s.x + nx, s.y + ny, px - nx, py - ny, s.x - nx, s.y - ny, fill);
            al_draw_line(s.x + nx, s.y + ny, ex + nx, ey + ny, edge, 1);
            al_draw_line(s.x - nx, s.y - ny, ex - nx, ey - ny, edge, 1);
        } else {
            al_draw_filled_ellipse(s.x, s.y, s.r * prog, s.r * prog * 0.85f, fill);
            al_draw_ellipse(s.x, s.y, s.r, s.r * 0.85f, edge, 1);
        }
    }
    for (const Wave& wv : waves) {
        draw::additive();
        al_draw_ellipse(wv.x, wv.y, wv.r, wv.r * 0.85f, draw::hex(wv.color, 0.85f), 4);
        al_draw_ellipse(wv.x, wv.y, wv.r, wv.r * 0.85f, draw::hex(0xFFFFFF, 0.8f), 1.5f);
        draw::normal();
    }
    for (const Pickup& p : pickups) {
        float bob = std::sin(time * 6 + p.x) * 1.5f;
        if (p.kind == PICK_SHARD) {
            draw::sprite(a.bmp("sprites/tileset"), 240, ((int)(time * 6) % 2) ? 64 : 48, 16, 16, p.x - 8, p.y - 10 + bob);
            draw::glow(a.bmp("fx/glow"), p.x, p.y - 2 + bob, 14, draw::hex(0xB8FF6A, 0.5f));
        } else {
            unsigned c = p.kind == PICK_HEAL ? 0x7CFF9A : 0x6AA8FF;
            draw::glow(a.bmp("fx/glow"), p.x, p.y + bob, 18, draw::hex(c, 0.8f));
            al_draw_filled_circle(p.x, p.y + bob, 2, draw::hex(0xFFFFFF));
        }
    }

    // 2) Y-sort：牆、高裝飾、所有角色依照腳底 y 由上往下畫 → 前面的東西會蓋住後面的
    struct DrawItem {
        float y;
        Entity* e;
        int tx, ty;
    };
    std::vector<DrawItem> items;
    for (int ty = ty0; ty <= ty1; ty++)
        for (int tx = tx0; tx <= tx1; tx++)
            if (isTallTile(map, tx, ty)) items.push_back({(ty + 1.0f) * cfg::TILE, nullptr, tx, ty});
    items.push_back({player.y, &player, 0, 0});
    for (auto& e : echoes) items.push_back({e->y, e.get(), 0, 0});
    for (auto& e : enemies) items.push_back({e->y, e.get(), 0, 0});
    for (Npc& n : npcs) items.push_back({n.y, &n, 0, 0});
    for (Chest& c : chests) items.push_back({c.y, &c, 0, 0});
    if (boss && boss->alive) items.push_back({boss->y, boss.get(), 0, 0});
    std::stable_sort(items.begin(), items.end(), [](const DrawItem& l, const DrawItem& r) { return l.y < r.y; });
    for (const DrawItem& it : items) {
        if (it.e) it.e->draw(*this);   // 多型：Player / Enemy / Echo / Boss 各自的 draw
        else drawTallTile(*this, it.tx, it.ty);
    }

    // 3) 上層：子彈、特效、雷射、燈光
    for (Projectile& p : projectiles) p.draw(*this);
    drawOverlay(*this, tx0, ty0, tx1, ty1);
    fx.drawWorld(a);
    drawLights(*this, tx0, ty0, tx1, ty1);

    // 4) 螢幕空間：暗角、時間裂解、閃光、浮動文字
    al_identity_transform(&t);
    al_use_transform(&t);
    drawVignette(theme);
    if (riftTimer > 0) {
        float k = std::min(1.0f, riftTimer) * 0.18f;
        al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, draw::hex(draw::ANOMALY, k));
        draw::glow(a.bmp("fx/symbol"), cfg::SCREEN_W / 2.0f, cfg::SCREEN_H / 2.0f, 900,
                   draw::hex(draw::ANOMALY, k * 0.6f), time * 0.5f);
    }
    if (fx.flashAlpha > 0)
        al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, draw::withAlpha(fx.flashColor, fx.flashAlpha * 0.5f));
    fx.drawTexts(a, cx, cy);
}
