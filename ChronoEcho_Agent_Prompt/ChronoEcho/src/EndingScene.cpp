#include "EndingScene.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "Config.h"
#include "Dialogue.h"
#include "Draw.h"
#include "Game.h"
#include "MenuScene.h"
#include "PlayScene.h"
#include "StoryScene.h"

using namespace draw;

EndingScene::EndingScene(Game& g, Kind k, float rt) : Scene(g), kind(k), rushTime(rt) {
    if (k == Kind::BossRush) {
        showStats = true;
        g.audio.playMusic("victory", false);
        rank = rt < 240 ? "S" : rt < 360 ? "A" : rt < 540 ? "B" : "C";
    } else {
        pages = endingStory(k == Kind::TrueEnding);
        for (std::string& page : pages) page = tr(page);   // 打字機效果要用翻譯後的長度
        g.audio.playMusic("ending");
        const PlayStats& s = g.progress.stats;
        int score = 0;
        score += s.deaths == 0 ? 3 : (s.deaths < 4 ? 2 : (s.deaths < 10 ? 1 : 0));
        score += g.progress.survivorsRescued() == 3 ? 2 : 0;
        score += g.progress.player.relicCount() >= 8 ? 1 : 0;
        rank = score >= 6 ? "S" : score >= 4 ? "A" : score >= 2 ? "B" : "C";
    }
}

void EndingScene::update(float dt) {
    time += dt;
    Input& in = game.input;
    if (!showStats) {
        chars += dt * 35;
        if (in.confirm() || in.mousePressed(1)) {
            if (chars < pages[page].size()) chars = (float)pages[page].size();
            else if (++page >= pages.size()) { showStats = true; time = 0; }
            else chars = 0;
        }
        if (in.back()) { showStats = true; time = 0; }
        return;
    }
    if (time < 1.0f) return;
    if (in.left() || in.right() || in.up() || in.downKey()) { cursor = 1 - cursor; game.audio.play("select", 0.5f); }
    if (in.confirm()) {
        game.audio.play("confirm");
        if (cursor == 0) {
            if (kind == Kind::BossRush) game.changeScene(std::make_unique<PlayScene>(game, PlayScene::Start::BossRush));
            else game.changeScene(std::make_unique<StoryScene>(game, introStory(), StoryScene::Next::NewGame));
        } else {
            game.changeScene(std::make_unique<MenuScene>(game));
        }
    }
}

void EndingScene::draw() {
    const Assets& a = game.assets;
    float cx = cfg::SCREEN_W / 2.0f;
    std::string cgName = kind == Kind::TrueEnding ? "cg/ending_true" : "cg/ending_normal";
    ALLEGRO_BITMAP* art = kind == Kind::BossRush ? nullptr : a.bmp(cgName);
    if (art) {
        float bw = (float)al_get_bitmap_width(art), bh = (float)al_get_bitmap_height(art);
        float s = std::max(cfg::SCREEN_W / bw, cfg::SCREEN_H / bh);
        al_draw_scaled_bitmap(art, 0, 0, bw, bh, cx - bw * s / 2, cfg::SCREEN_H / 2.0f - bh * s / 2, bw * s, bh * s, 0);
    } else {
        drawBackdrop(game, time + 20, kind == Kind::NormalEnding ? HERO : TIME);
    }
    al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, col(0, 0, 0, showStats ? 0.65f : 0.35f));

    if (!showStats) {
        float y = 470;
        panel(140, y, 1000, 170, hex(kind == Kind::TrueEnding ? TIME : HERO), 0.8f);
        wrapped(a.medium, hex(WHITE), 180, y + 34, 920, 44, pages[page], (int)chars);
        text(a.small, hex(0x8FA8B0), 1110, y + 132, ALLEGRO_ALIGN_RIGHT, "[F] Next   [Esc] Skip");
        return;
    }

    // ---- 結算 ----
    const Progress& p = game.progress;
    const PlayStats& s = p.stats;
    std::string title = kind == Kind::BossRush ? "BOSS RUSH COMPLETE"
                        : kind == Kind::TrueEnding ? "ECHOES HOME" : "LONE EMBER";
    textShadow(a.title, hex(kind == Kind::NormalEnding ? HERO : TIME), cx, 50, ALLEGRO_ALIGN_CENTRE, title);
    panel(240, 190, 800, 380, hex(GOLD));
    char buf[96];
    // 每列分成「名稱」和「數值」兩段畫，數值對齊同一個 x（字型不是等寬，不能用空白補齊）
    std::vector<std::pair<std::string, std::string>> rows;
    if (kind == Kind::BossRush) {
        int t = (int)rushTime;
        std::snprintf(buf, sizeof buf, "%02d:%02d", t / 60, t % 60);
        rows = {{"Clear time", buf}, {"Bosses defeated", "4 / 4"}, {"Perfect parries", std::to_string(s.parries)},
                {"Damage taken", std::to_string(s.damageTaken)}};
    } else {
        int t = (int)s.playTime;
        std::snprintf(buf, sizeof buf, "%dh %02dm %02ds", t / 3600, (t / 60) % 60, t % 60);
        int relics = p.player.relicCount(), seen = 0;
        for (int i = 0; i < ENEMY_KINDS; i++) seen += p.enemyKilled[i] > 0 ? 1 : 0;
        int achs = 0;
        for (bool b : p.achievement) achs += b ? 1 : 0;
        int collection = (relics + seen) * 100 / (RELIC_COUNT + ENEMY_KINDS);
        rows = {{"Play time", buf},
                {"Enemies defeated", std::to_string(s.kills) + "  (Echo: " + std::to_string(s.echoKills) + ")"},
                {"Damage dealt", std::to_string(s.damageDealt)},
                {"Deaths", std::to_string(s.deaths)},
                {"Survivors rescued", std::to_string(p.survivorsRescued()) + " / 3"},
                {"Collection", std::to_string(collection) + "%"},
                {"Achievements", std::to_string(achs) + " / " + std::to_string(ACH_COUNT)}};
    }
    for (size_t i = 0; i < rows.size(); i++) {
        float k = std::min(1.0f, std::max(0.0f, time * 3 - i * 0.3f));   // 逐行出現
        text(a.medium, hex(0x9FB8C0, k), 290, 220 + i * 46.0f, 0, rows[i].first);
        text(a.medium, hex(WHITE, k), 610, 220 + i * 46.0f, 0, rows[i].second);
    }
    float rk = std::min(1.0f, std::max(0.0f, time - 1.5f) * 2);
    glow(a.bmp("fx/glow"), 930, 330, 260 * rk, hex(GOLD, 0.5f));
    text(a.small, hex(GOLD, rk), 930, 230, ALLEGRO_ALIGN_CENTRE, "RANK");
    textShadow(a.title, hex(GOLD, rk), 930, 270, ALLEGRO_ALIGN_CENTRE, rank);

    const char* opts[2] = {kind == Kind::BossRush ? "Retry" : "Restart (New Game)", "Return to Title"};
    for (int i = 0; i < 2; i++) {
        float x = cx - 200 + i * 400;
        bool sel = i == cursor;
        if (sel) al_draw_filled_rounded_rectangle(x - 170, 600, x + 170, 650, 4, 4, hex(TIME, 0.25f));
        text(a.medium, hex(sel ? GOLD : WHITE), x, 608, ALLEGRO_ALIGN_CENTRE, opts[i]);
    }
}
