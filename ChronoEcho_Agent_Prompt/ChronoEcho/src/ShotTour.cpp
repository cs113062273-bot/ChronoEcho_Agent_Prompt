#include "ShotTour.h"
#include <allegro5/allegro.h>
#include <cmath>
#include <cstdio>
#include "Config.h"
#include "Dialogue.h"
#include "EndingScene.h"
#include "Game.h"
#include "Lang.h"
#include "PlayScene.h"
#include "StoryScene.h"

ShotTour::ShotTour(Game& g, bool chinese) : game(g), prefix(chinese ? "zh_" : "") {
    setLanguage(chinese ? LANG_ZH : LANG_EN);   // 只改這次執行，不寫進 settings.txt
    // 巡覽會自動存檔，先把玩家原本的存檔改名備份，結束時再還原
    std::rename(cfg::SAVE_FILE, "save_tour_backup.txt");
    al_make_directory("screenshots");
    game.audio.setMusicVolume(0);
    game.audio.setSfxVolume(0);

    auto travel = [this](const char* map) { return [this, map]() { if (play()) play()->travel(map, -1, -1); }; };
    auto open = [this](std::function<std::unique_ptr<Panel>()> make) {
        return [this, make]() { if (play()) { play()->closePanels(); play()->openPanel(make()); } };
    };

    steps = {
        {100, nullptr, "01_menu"},
        {90, [this]() { game.changeScene(std::make_unique<StoryScene>(game, introStory(), StoryScene::Next::NewGame)); }, "02_story"},
        {150, [this]() { game.changeScene(std::make_unique<PlayScene>(game, PlayScene::Start::NewGame)); }, "03_hub"},
        {120, [this]() { buffPlayer(); if (play()) play()->openPanel(std::make_unique<DialogPanel>(talkTo("iris", game.progress), "iris")); }, "04_dialogue"},
        {40, open([]() { return std::make_unique<InventoryPanel>(); }), "05_inventory"},
        {40, open([]() { return std::make_unique<ShopPanel>(); }), "06_shop"},
        {60, open([]() { return std::make_unique<LevelUpPanel>(7); }), "07_levelup"},
        {40, open([]() { return std::make_unique<QuestPanel>(); }), "08_quests"},
        {40, open([]() { return std::make_unique<CodexPanel>(); }), "09_codex"},
        {40, open([]() { return std::make_unique<MapPanel>(); }), "10_worldmap"},
        {110, travel("ch1"), "11_city"},
        {170, [this]() { moveNearEnemy(); }, "12_city_combat", true},
        {14, [this]() { readySkills(); key(ALLEGRO_KEY_Q); }, "12b_relic_fx"},
        {20, [this]() { game.progress.player.weapon = WEAPON_GUN; }, "12c_lens_fx", true},   // Quantum Lens 槍口特效
        {1, [this]() { game.progress.player.weapon = WEAPON_SWORD; }, ""},
        {130, travel("ch1_boss"), "13_warden_intro"},
        {320, nullptr, "14_warden_fight", true},
        {45, [this]() { killBoss(); }, "14b_warden_falling"},
        {60, nullptr, "14c_warden_victory"},                 // VICTORY 大字 + 勝利音樂
        {100, nullptr, "14d_warden_words"},                  // 3 秒後：Boss 遺言對話
        {100, nullptr, "14e_warden_rewards", false, true},   // 翻完對話 → 獎勵清單
        {110, travel("ch2"), "15_lab"},
        {170, [this]() { moveNearEnemy(); }, "16_lab_combat", true},
        {300, travel("ch2_boss"), "17_paradox_fight", true},
        {110, travel("ch3"), "18_foundry"},
        {170, [this]() { moveNearEnemy(); }, "19_foundry_combat", true},
        {300, travel("ch3_boss"), "20_forge_fight", true},
        {110, travel("core"), "21_core"},
        {170, [this]() { moveNearEnemy(); }, "22_core_combat", true},
        {130, travel("core_boss"), "23_chronos_intro"},
        {360, nullptr, "24_chronos_fight", true},
        // 打倒 Chronos → 最終對話 → 應該自動進入結局場景（檢查整條流程）
        {900, [this]() { killBoss(); }, "25_ending", false, true},
        {150, [this]() { key(ALLEGRO_KEY_ESCAPE); }, "26_results"},
        {10, [this]() { game.quit(); }, ""},
    };
}

ShotTour::~ShotTour() {
    std::remove(cfg::SAVE_FILE);
    std::rename("save_tour_backup.txt", cfg::SAVE_FILE);   // 還原玩家存檔（沒有備份時什麼都不做）
}

PlayScene* ShotTour::play() { return dynamic_cast<PlayScene*>(game.currentScene()); }

void ShotTour::buffPlayer() {
    // 巡覽時不要死掉，並展示多一點裝備
    PlayerData& d = game.progress.player;
    d.maxHp = d.hp = 99999;
    d.level = 6;
    d.shards = 640;
    d.attack = 16;
    for (bool& w : d.weapons) w = true;
    for (int i = 0; i < RELIC_COUNT; i++) d.relics[i] = (i != RELIC_REWIND_HEART);   // 展示遺物特效
}

// 補滿能量、清除冷卻，讓下一次按 Q 一定會放出技能（才拍得到遺物特效）
void ShotTour::readySkills() {
    PlayScene* p = play();
    if (!p) return;
    p->world.player.skillCooldown = 0;
    game.progress.player.energy = game.progress.player.maxEnergy;
}

void ShotTour::killBoss() {
    PlayScene* p = play();
    if (!p || !p->world.boss || !p->world.boss->alive) return;
    Boss& b = *p->world.boss;
    b.vulnerable = 1;   // 暫時解除護盾
    Hit hit;
    hit.damage = b.hp + 1;
    b.takeHit(p->world, hit);
}

void ShotTour::key(int keycode) {
    ALLEGRO_EVENT ev{};
    ev.type = ALLEGRO_EVENT_KEY_DOWN;
    ev.keyboard.keycode = keycode;
    game.input.onEvent(ev);
    ev.type = ALLEGRO_EVENT_KEY_UP;
    game.input.onEvent(ev);   // 放開：pressed 這一格仍然有效
}

void ShotTour::mouseButton(bool down) {
    if (holding == down) return;
    holding = down;
    ALLEGRO_EVENT ev{};
    ev.type = down ? ALLEGRO_EVENT_MOUSE_BUTTON_DOWN : ALLEGRO_EVENT_MOUSE_BUTTON_UP;
    ev.mouse.button = 1;
    game.input.onEvent(ev);
}

// 把主角放到最近的敵人旁邊，讓截圖有戰鬥畫面
void ShotTour::moveNearEnemy() {
    PlayScene* p = play();
    if (!p) return;
    World& w = p->world;
    Enemy* best = nullptr;
    float bestD = 1e9f;
    for (auto& e : w.enemies)
        if (e->alive && e->type < ENEMY_KINDS) {
            float d = e->distTo(w.player.x, w.player.y);
            if (d < bestD) { bestD = d; best = e.get(); }
        }
    if (!best) return;
    const float offs[4][2] = {{-36, 0}, {36, 0}, {0, 36}, {0, -36}};
    for (auto& o : offs)
        if (!w.map.boxBlocked(best->x + o[0], best->y + o[1] - 2, 4, false)) {
            w.player.x = best->x + o[0];
            w.player.y = best->y + o[1];
            return;
        }
}

// 瞄準最近的敵人（或 Boss）並按住攻擊；偶爾召喚殘影、放震盪
void ShotTour::fightNearest() {
    PlayScene* p = play();
    if (!p) return;
    World& w = p->world;
    Entity* target = nullptr;
    float bestD = 200;
    if (w.boss && w.boss->alive) { target = w.boss.get(); bestD = w.boss->distTo(w.player.x, w.player.y); }
    for (auto& e : w.enemies)
        if (e->alive) {
            float d = e->distTo(w.player.x, w.player.y);
            if (d < bestD) { bestD = d; target = e.get(); }
        }
    if (!target) { mouseButton(false); return; }
    // 像真正的玩家一樣慢慢走近 Boss（保持一段距離）
    if (w.boss && w.boss->alive && w.boss->distTo(w.player.x, w.player.y) > 80) {
        float dx = w.boss->x - w.player.x, dy = w.boss->y - w.player.y, d = std::sqrt(dx * dx + dy * dy);
        w.player.moveBy(w.map, dx / d * 1.2f, dy / d * 1.2f, false);
    }
    // 直接把攻擊方向轉向目標（玩家是用 WASD 轉向，巡覽沒有按方向鍵）
    w.player.aim = std::atan2(target->centerY() - w.player.centerY(), target->x - w.player.x);
    w.player.facing = std::cos(w.player.aim) >= 0 ? 1 : -1;
    mouseButton(true);
    if (timer == 70) key(ALLEGRO_KEY_E);
    if (timer == 120) key(ALLEGRO_KEY_Q);
    if (timer == 200) key(ALLEGRO_KEY_R);
}

void ShotTour::update() {
    if (index >= steps.size()) return;
    Step& s = steps[index];
    if (!started) {
        started = true;
        timer = 0;
        if (s.action) s.action();
        return;
    }
    timer++;
    if (s.fight) fightNearest();
    if (s.advance && play() && timer % 15 == 0) key(ALLEGRO_KEY_F);   // 只在 PlayScene 翻對話，結局畫面不按
    if (timer >= s.frames) {
        mouseButton(false);
        if (!s.shot.empty()) game.requestScreenshot(prefix + s.shot);
        const char* where = play() ? "PlayScene" : dynamic_cast<EndingScene*>(game.currentScene()) ? "EndingScene" : "other";
        std::printf("tour: %-22s scene=%s\n", s.shot.c_str(), where);
        std::fflush(stdout);
        index++;
        started = false;
    }
}
