#include "PlayScene.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "Config.h"
#include "Draw.h"
#include "EndingScene.h"
#include "Game.h"
#include "MenuScene.h"

using namespace draw;

static const char* RUSH_MAPS[4] = {"ch1_boss", "ch2_boss", "ch3_boss", "core_boss"};

PlayScene::PlayScene(Game& g, Start m) : Scene(g), world(g), mode(m) {
    if (m == Start::NewGame) {
        g.progress.reset();
        loadMap("hub", -1, -1);
        hintTimer = 20;
        autosave();
    } else if (m == Start::Continue) {
        if (!g.progress.load(cfg::SAVE_FILE)) g.progress.reset();
        loadMap(g.progress.mapName, g.progress.spawnX, g.progress.spawnY);
    } else {
        startBossRush();
    }
}

void PlayScene::loadMap(const std::string& map, int tx, int ty) {
    if (!world.loadMap(map, tx, ty)) world.loadMap("hub", -1, -1);   // 地圖檔壞掉時退回庇護所
    panel.reset();
    queued.clear();
    if (world.boss) {
        // Boss 登場演出：鏡頭先對準 Boss，之後自動平移回玩家
        introTimer = 3.0f;
        world.camX = world.boss->x - cfg::VIEW_W / 2;
        world.camY = world.boss->y - cfg::VIEW_H / 2 - 10;
        game.audio.playMusic(world.boss->kind == BOSS_CHRONOS ? "final_boss" : "boss");
        game.audio.play("boom", 0.6f);
    } else {
        game.audio.playMusic(world.map.music);
    }
    std::string visited = "visited_" + world.map.name;
    if (!world.map.title.empty() && !game.progress.has(visited) && !world.boss) {
        game.progress.set(visited);
        titleText = world.map.title;
        titleSub = "";
        titleTimer = 4.0f;
    } else if (!world.boss) {
        banner(world.map.title);
    }
}

void PlayScene::travel(const std::string& map, int tx, int ty) {
    if (travelDir != 0) return;
    travelMap = map;
    travelTx = tx;
    travelTy = ty;
    travelDir = 1;
}

void PlayScene::autosave() {
    if (challenge()) return;   // Boss Rush 不覆蓋正式存檔
    Progress& p = game.progress;
    p.mapName = world.map.name;
    p.spawnX = (int)std::floor(world.player.x / cfg::TILE);
    p.spawnY = (int)std::floor((world.player.y - 4) / cfg::TILE);
    p.save(cfg::SAVE_FILE);
}

void PlayScene::banner(const std::string& text) {
    if (text.empty()) return;
    banners.push_back({text, 3.0f});
    if (banners.size() > 4) banners.pop_front();
}

void PlayScene::openPanel(std::unique_ptr<Panel> p) {
    if (!panel) panel = std::move(p);
    else queued.push_back(std::move(p));
}

void PlayScene::returnToTitle() {
    autosave();
    game.changeScene(std::make_unique<MenuScene>(game));
}

void PlayScene::retry() {
    if (challenge()) {
        startBossRush();
        return;
    }
    int deaths = game.progress.stats.deaths;
    if (!game.progress.load(cfg::SAVE_FILE)) game.progress.reset();
    game.progress.stats.deaths = std::max(deaths, game.progress.stats.deaths);
    game.progress.player.hp = game.progress.player.maxHp;
    loadMap(game.progress.mapName, game.progress.spawnX, game.progress.spawnY);
}

void PlayScene::startBossRush() {
    // 挑戰模式：固定配裝連打四隻 Boss
    Progress& p = game.progress;
    p.reset();
    PlayerData& d = p.player;
    d.level = 8;
    d.maxHp = d.hp = 180;
    d.attack = 18;
    d.defense = 2;
    d.maxEnergy = d.energy = 130;
    for (bool& w : d.weapons) w = true;
    int relics[] = {RELIC_ECHO_BATTERY, RELIC_PHANTOM_BLADE, RELIC_GOLDEN_CIRCUIT, RELIC_PHASE_ENGINE,
                    RELIC_QUANTUM_LENS, RELIC_RESONANCE_CRYSTAL};
    for (int r : relics) d.relics[r] = true;
    d.items[ITEM_REPAIR_KIT] = 3;
    d.items[ITEM_ENERGY_CELL] = 2;
    rushIndex = 0;
    rushTime = 0;
    world.challenge = true;
    loadMap(RUSH_MAPS[0], -1, -1);
}

// ============================================================
//  更新
// ============================================================
void PlayScene::update(float dt) {
    Input& in = game.input;

    // 換地圖淡出淡入
    if (travelDir != 0) {
        travelFade += dt * 3.5f * travelDir;
        if (travelDir == 1 && travelFade >= 1) {
            travelFade = 1;
            loadMap(travelMap, travelTx, travelTy);
            autosave();
            travelDir = -1;
        } else if (travelDir == -1 && travelFade <= 0) {
            travelFade = 0;
            travelDir = 0;
        }
        return;
    }

    for (Banner& b : banners) b.life -= dt;
    while (!banners.empty() && banners.front().life <= 0) banners.pop_front();

    // Boss 登場演出
    if (introTimer > 0) {
        introTimer -= dt;
        if (in.confirm() || in.back()) introTimer = 0;
        return;
    }

    // 有介面開啟時世界暫停（只有純視覺特效繼續播放，例如 Boss 倒下的動畫）
    if (panel) {
        world.fx.update(dt);
        if (!panel->update(*this)) {
            panel.reset();
            if (!queued.empty()) {
                panel = std::move(queued.front());
                queued.pop_front();
            }
        }
        return;
    }
    if (!queued.empty()) {
        panel = std::move(queued.front());
        queued.pop_front();
        return;
    }

    if (in.back()) { game.audio.play("select", 0.5f); openPanel(std::make_unique<PausePanel>()); return; }
    if (in.pressed(ALLEGRO_KEY_I)) { openPanel(std::make_unique<InventoryPanel>()); return; }
    if (in.pressed(ALLEGRO_KEY_L)) { openPanel(std::make_unique<QuestPanel>()); return; }
    if (in.pressed(ALLEGRO_KEY_M)) showMinimap = !showMinimap;
    if (in.pressed(ALLEGRO_KEY_F3)) showFps = !showFps;

    world.update(dt);
    handleRequests();

    titleTimer -= dt;
    hintTimer -= dt;
    if (challenge() && (world.boss && world.boss->alive)) rushTime += dt;

    // Boss 倒下後延遲一下再前進
    if (nextStepDelay >= 0) {
        nextStepDelay -= dt;
        if (nextStepDelay < 0) {
            if (challenge()) {
                rushIndex++;
                if (rushIndex < 4) {
                    game.progress.player.hp = game.progress.player.maxHp;
                    game.progress.player.energy = game.progress.player.maxEnergy;
                    travel(RUSH_MAPS[rushIndex], -1, -1);
                } else {
                    // 挑戰完成：成就寫回正式存檔
                    Progress saved;
                    if (saved.load(cfg::SAVE_FILE)) {
                        saved.unlock(ACH_BOSS_RUSH);
                        saved.save(cfg::SAVE_FILE);
                    }
                    game.changeScene(std::make_unique<EndingScene>(game, EndingScene::Kind::BossRush, rushTime));
                }
            } else if (pendingBossKind == BOSS_CHRONOS) {
                Conversation c;
                c.lines = chronosFinalWords();
                c.after = "ending";
                openPanel(std::make_unique<DialogPanel>(c, "chronos"));
            } else {
                // 前三隻 Boss：遺言對話 → 獎勵清單（openPanel 會排隊，前一個關掉才開下一個）
                Conversation c;
                c.lines = bossLastWords(pendingBossKind);
                titleTimer = 0;   // 收起 VICTORY 大字
                openPanel(std::make_unique<DialogPanel>(c, "boss"));
                openPanel(std::make_unique<MessagePanel>("VICTORY REWARDS", rewardText, GOLD));
            }
        }
    }
}

void PlayScene::handleRequests() {
    std::vector<Request> reqs;
    reqs.swap(world.requests);   // 先取出，處理過程中產生的新請求留到下一幀
    Progress& p = game.progress;
    for (const Request& r : reqs) {
        switch (r.type) {
        case REQ_TALK:
            openPanel(std::make_unique<DialogPanel>(talkTo(r.text, p), r.text));
            break;
        case REQ_SIGN:
            game.audio.play("blip", 0.5f);
            openPanel(std::make_unique<MessagePanel>("TERMINAL LOG", r.text));
            break;
        case REQ_SAVE: {
            std::vector<std::string> opts = {"Rest & Save"};
            if (world.map.name != "hub") opts.push_back("Return to the Sanctuary");
            opts.push_back("Leave");
            bool inHub = world.map.name == "hub";
            openPanel(std::make_unique<ChoicePanel>("SAVE TERMINAL", opts, [inHub](PlayScene& s, int i) {
                Game& g = s.getGame();
                if (i == 0 || (!inHub && i == 1)) {
                    g.progress.player.hp = g.progress.player.maxHp;
                    g.progress.player.energy = g.progress.player.maxEnergy;
                    s.world.fx.ring(s.world.player.x, s.world.player.centerY(), 4, 40, 0.5f, hex(TIME), 3);
                    g.audio.play("heal");
                    s.autosave();
                    s.banner("Progress saved. HP and Energy restored.");
                }
                if (!inHub && i == 1) s.travel("hub", -1, -1);
            }));
            break;
        }
        case REQ_TIMEGATE:
            game.audio.play("teleport", 0.6f);
            openPanel(std::make_unique<MapPanel>());
            break;
        case REQ_EXIT:
            if (!challenge()) travel(r.text, r.a, r.b);
            break;
        case REQ_BOSS_DEFEATED:
            onBossDefeated(r.a);
            break;
        case REQ_PLAYER_DIED:
            game.audio.playMusic("gameover");
            openPanel(std::make_unique<GameOverPanel>());
            break;
        case REQ_LEVEL_UP:
            openPanel(std::make_unique<LevelUpPanel>((unsigned)std::rand()));
            break;
        case REQ_BANNER:
            banner(r.text);
            break;
        case REQ_ITEM_GET:
            openPanel(std::make_unique<MessagePanel>("ACQUIRED", r.text, GOLD));
            break;
        }
    }
}

// 打倒 Boss 的流程：
//   1. 立刻：勝利音樂 + 大字「VICTORY」，獎勵直接加進存檔（不用撿、不用選）
//   2. 3 秒後（update 裡的 nextStepDelay，先讓倒下動畫播完）：Boss 遺言對話 → 獎勵清單
void PlayScene::onBossDefeated(int kind) {
    Progress& p = game.progress;
    game.audio.stopMusic();
    game.audio.playMusic("victory", false);
    titleText = "VICTORY";
    titleSub = world.boss ? world.boss->name() : "";
    titleTimer = 4.0f;
    pendingBossKind = kind;
    nextStepDelay = 3.0f;
    if (challenge()) {
        titleText = "BOSS " + std::to_string(rushIndex + 1) + " / 4 DOWN";
        nextStepDelay = 3.0f;
        return;
    }
    if (kind == BOSS_CHRONOS) {
        titleText = "THE HOUR IS BROKEN";   // 之後播放最終對話 → 結局
        autosave();
        return;
    }

    // ---- 獎勵直接加入；每一項記成一行（先翻譯好），之後一起顯示 ----
    std::vector<std::string> lines;
    int exp = 120 + 40 * kind, shards = 120 + 40 * kind;
    p.player.shards += shards;
    lines.push_back(tr("+" + std::to_string(shards) + " Chrono Shards"));
    lines.push_back(tr("+" + std::to_string(exp) + " EXP"));
    int oldLevel = p.player.level;
    int ups = p.player.addExp(exp);
    for (int i = 0; i < ups; i++) {
        UpgradeCard c = rollUpgrades((unsigned)std::rand())[0];   // 升級時自動拿一張卡
        applyUpgrade(p.player, c);
        lines.push_back(tr("Level Up! Lv " + std::to_string(oldLevel + i + 1)) + "   " + tr(upgradeText(c)));
    }
    auto relic = [&](int r) {
        if (p.player.relics[r]) { p.player.shards += 150; lines.push_back(tr("150 Chrono Shards (relic already owned)")); }
        else { p.player.relics[r] = true; lines.push_back(tr("Relic: ") + tr(relicInfo(r).name)); }
    };
    p.player.hp = p.player.maxHp;   // 打贏就補滿
    p.player.energy = p.player.maxEnergy;
    if (ups > 0) game.audio.play("levelup");
    switch (kind) {
    case BOSS_WARDEN:
        p.quest[Q_MAIN_CITY] = QUEST_DONE;
        p.quest[Q_MAIN_LAB] = QUEST_ACTIVE;
        p.quest[Q_SIDE_RESEARCHER] = QUEST_ACTIVE;
        relic(RELIC_BLOODLESS_CORE);
        lines.push_back(tr("The Forbidden Lab is now open at the Time Gate."));
        break;
    case BOSS_PARADOX:
        p.quest[Q_MAIN_LAB] = QUEST_DONE;
        p.quest[Q_MAIN_FACTORY] = QUEST_ACTIVE;
        p.quest[Q_SIDE_WORKER] = QUEST_ACTIVE;
        relic(RELIC_REWIND_HEART);
        lines.push_back(tr("The Molten Foundry is now open at the Time Gate."));
        break;
    case BOSS_FORGE:
        p.quest[Q_MAIN_FACTORY] = QUEST_DONE;
        p.quest[Q_MAIN_CORE] = QUEST_ACTIVE;
        relic(RELIC_OVERCLOCK_COIL);
        lines.push_back(tr("The path to the Time Core is open."));
        break;
    default:
        break;
    }
    if (p.player.relicCount() >= 6 && p.unlock(ACH_RELICS)) lines.push_back(tr("Achievement: Relic Keeper"));
    lines.push_back(tr("HP and Energy fully restored"));
    lines.push_back(tr("A portal home has opened."));
    // 通知全部放進獎勵清單，不用浮動通知（才不會蓋住 VICTORY 大字）
    rewardText.clear();
    for (const std::string& l : lines) rewardText += (rewardText.empty() ? "" : "\n") + l;
    autosave();
}

void PlayScene::onDialogueFinished(const std::string& after, const std::string& npcId, const std::string& reward) {
    Progress& p = game.progress;
    if (!reward.empty()) {
        game.audio.play("levelup");
        openPanel(std::make_unique<MessagePanel>("REWARD", reward, GOLD));
    }
    if (after == "shop") {
        openPanel(std::make_unique<ShopPanel>());
    } else if (after == "quest") {
        game.audio.play("quest");
        banner("Quest log updated  [L]");
    } else if (after == "rescue") {
        for (size_t i = 0; i < world.npcs.size(); i++) {
            if (world.npcs[i].id != npcId) continue;
            world.fx.ring(world.npcs[i].x, world.npcs[i].centerY(), 4, 30, 0.5f, hex(TIME), 3);
            world.fx.burst(world.npcs[i].x, world.npcs[i].centerY(), 30, hex(TIME), 60, 1.5f, 0.8f);
            banner(world.npcs[i].name + " was sent back to the Sanctuary.");
            world.npcs.erase(world.npcs.begin() + i);
            break;
        }
        game.audio.play("teleport");
        autosave();
    } else if (after == "ending") {
        bool trueEnding = p.survivorsRescued() == 3;
        p.unlock(ACH_CLEAR);
        if (trueEnding) p.unlock(ACH_TRUE_ENDING);
        autosave();
        game.changeScene(std::make_unique<EndingScene>(
            game, trueEnding ? EndingScene::Kind::TrueEnding : EndingScene::Kind::NormalEnding, 0));
        return;
    }
    bool allSide = true;
    for (int q = Q_SIDE_MINA; q <= Q_SIDE_TRAINING; q++) allSide = allSide && p.quest[q] == QUEST_DONE;
    if (allSide && p.unlock(ACH_ALL_SIDE)) banner("Achievement: No One Left Behind");
}

// ============================================================
//  繪製
// ============================================================
void PlayScene::draw() {
    world.draw();
    const Assets& a = game.assets;

    if (introTimer > 0 && world.boss) {
        // Boss 登場：上下黑邊 + 名字
        float t = 3.0f - introTimer;
        float bars = std::min(1.0f, t * 3) * 90;
        al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, bars, hex(0x000000));
        al_draw_filled_rectangle(0, cfg::SCREEN_H - bars, cfg::SCREEN_W, cfg::SCREEN_H, hex(0x000000));
        float k = std::min(1.0f, std::max(0.0f, (t - 0.5f) * 2));
        float slide = (1 - k) * 60;
        textShadow(a.title, hex(DANGER, k), cfg::SCREEN_W / 2.0f + slide, 470, ALLEGRO_ALIGN_CENTRE, world.boss->name());
        text(a.medium, hex(WHITE, k), cfg::SCREEN_W / 2.0f - slide, 575, ALLEGRO_ALIGN_CENTRE, world.boss->subtitle());
        al_draw_line(cfg::SCREEN_W / 2.0f - 300 * k, 565, cfg::SCREEN_W / 2.0f + 300 * k, 565, hex(DANGER, k), 2);
        return;
    }

    drawHUD();

    // 章節標題 / 錨點修復
    if (titleTimer > 0) {
        float k = std::min(1.0f, std::min(titleTimer, 4.0f - titleTimer) * 2);
        glow(a.bmp("fx/glow"), cfg::SCREEN_W / 2.0f, 250, 900, hex(TIME, 0.12f * k));
        al_draw_line(cfg::SCREEN_W / 2.0f - 380 * k, 300, cfg::SCREEN_W / 2.0f + 380 * k, 300, hex(TIME, k), 2);
        textShadow(a.large, hex(WHITE, k), cfg::SCREEN_W / 2.0f, 230, ALLEGRO_ALIGN_CENTRE, titleText);
        if (!titleSub.empty()) text(a.medium, hex(GOLD, k), cfg::SCREEN_W / 2.0f, 315, ALLEGRO_ALIGN_CENTRE, titleSub);
    }

    // 浮動通知
    for (size_t i = 0; i < banners.size(); i++) {
        float k = std::min(1.0f, banners[i].life * 2);
        float y = 150 + i * 44.0f;
        float w = al_get_text_width(a.small, tr(banners[i].text).c_str()) + 60.0f;
        al_draw_filled_rounded_rectangle(cfg::SCREEN_W / 2.0f - w / 2, y, cfg::SCREEN_W / 2.0f + w / 2, y + 36, 6, 6,
                                         hex(0x0B1821, 0.85f * k));
        al_draw_rounded_rectangle(cfg::SCREEN_W / 2.0f - w / 2, y, cfg::SCREEN_W / 2.0f + w / 2, y + 36, 6, 6,
                                  hex(TIME, 0.6f * k), 1.5f);
        text(a.small, hex(WHITE, k), cfg::SCREEN_W / 2.0f, y + 7, ALLEGRO_ALIGN_CENTRE, banners[i].text);
    }

    if (panel) panel->draw(*this);
    if (travelFade > 0) al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, col(0, 0, 0, travelFade));
}
