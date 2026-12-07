#include "MenuScene.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>
#include "Config.h"
#include "Dialogue.h"
#include "Draw.h"
#include "Game.h"
#include "Panels.h"
#include "PlayScene.h"
#include "StoryScene.h"

using namespace draw;

static const char* OPTIONS[] = {"New Game", "Continue", "Boss Rush", "Settings", "Language", "About", "Exit"};
static const int OPTION_COUNT = 7;
static const int OPT_LANGUAGE = 4;

// 切換語言（英文 ↔ 繁體中文），立刻生效並寫進 settings.txt
static void switchLanguage(Game& g) {
    g.settings.language = (g.settings.language + 1) % LANG_COUNT;
    setLanguage(g.settings.language);
    g.settings.save(cfg::SETTINGS_FILE);
}

MenuScene::MenuScene(Game& g) : Scene(g) {
    g.audio.playMusic("menu");
    cursor = g.hasSave() ? 1 : 0;
}

// ---------------- 動態背景 ----------------
static float hash01(int i) {
    unsigned h = (unsigned)i * 2654435761u;
    h ^= h >> 15;
    return (h % 10000) / 10000.0f;
}

void drawBackdrop(Game& g, float t, unsigned tint) {
    const Assets& a = g.assets;
    ALLEGRO_BITMAP* bg = a.bmp("ui/menu_bg");
    if (bg) {
        // 正式主選單背景（ChatGPT 生成後放入 assets/ui/menu_bg.png）
        float bw = (float)al_get_bitmap_width(bg), bh = (float)al_get_bitmap_height(bg);
        float s = std::max(cfg::SCREEN_W / bw, cfg::SCREEN_H / bh) * 1.04f;
        float ox = std::sin(t * 0.05f) * 12;   // 緩慢平移
        al_draw_scaled_bitmap(bg, 0, 0, bw, bh, cfg::SCREEN_W / 2.0f - bw * s / 2 + ox, cfg::SCREEN_H / 2.0f - bh * s / 2,
                              bw * s, bh * s, 0);
        return;
    }
    // 暫時背景：程式繪製（漸層天空 + 星星 + 時間核心 + 兩層城市剪影）
    ALLEGRO_VERTEX sky[4] = {
        {0, 0, 0, 0, 0, hex(0x05080F)}, {(float)cfg::SCREEN_W, 0, 0, 0, 0, hex(0x05080F)},
        {(float)cfg::SCREEN_W, (float)cfg::SCREEN_H, 0, 0, 0, hex(0x123038)}, {0, (float)cfg::SCREEN_H, 0, 0, 0, hex(0x123038)}};
    al_draw_prim(sky, nullptr, nullptr, 0, 4, ALLEGRO_PRIM_TRIANGLE_FAN);
    for (int i = 0; i < 140; i++) {
        float x = hash01(i) * cfg::SCREEN_W, y = hash01(i + 999) * cfg::SCREEN_H * 0.7f;
        float tw = 0.4f + 0.6f * (0.5f + 0.5f * std::sin(t * (1 + hash01(i + 5) * 2) + i));
        al_draw_filled_rectangle(x, y, x + 2, y + 2, hex(0xCFE8FF, tw * 0.8f));
    }
    // 天空中破碎的時間核心
    float cx = 900, cy = 230;
    glow(a.bmp("fx/glow"), cx, cy, 520, hex(tint, 0.35f));
    glow(a.bmp("fx/symbol"), cx, cy, 380, hex(GOLD, 0.35f), t * 0.08f);
    glow(a.bmp("fx/twirl"), cx, cy, 300, hex(tint, 0.45f), -t * 0.2f);
    glow(a.bmp("fx/ring"), cx, cy, 200 + std::sin(t) * 8, hex(0xFFFFFF, 0.35f));
    // 城市剪影（兩層視差）
    for (int layer = 0; layer < 2; layer++) {
        float base = layer == 0 ? 520.0f : 600.0f;
        unsigned c = layer == 0 ? 0x0C1E26 : 0x071016;
        float speed = layer == 0 ? 6.0f : 14.0f;
        float off = std::fmod(t * speed, 80.0f);
        for (int i = -1; i < 18; i++) {
            int id = i + (int)(t * speed / 80.0f) + layer * 50;
            float w = 50 + hash01(id) * 40, h = 60 + hash01(id + 7) * (layer == 0 ? 220 : 140);
            float x = i * 80.0f - off;
            al_draw_filled_rectangle(x, base - h, x + w, cfg::SCREEN_H, hex(c));
            // 窗戶燈光
            for (int k = 0; k < 6; k++)
                if (hash01(id * 13 + k) > 0.6f)
                    al_draw_filled_rectangle(x + 8 + (k % 3) * 14, base - h + 14 + (k / 3) * 22, x + 14 + (k % 3) * 14,
                                             base - h + 22 + (k / 3) * 22, hex(tint, 0.25f + layer * 0.15f));
        }
    }
    // 漂浮的光點
    for (int i = 0; i < 40; i++) {
        float x = std::fmod(hash01(i + 300) * cfg::SCREEN_W + t * (8 + hash01(i) * 10), (float)cfg::SCREEN_W);
        float y = cfg::SCREEN_H - std::fmod(hash01(i + 600) * cfg::SCREEN_H + t * (15 + hash01(i + 1) * 20), (float)cfg::SCREEN_H);
        glow(a.bmp("fx/glow"), x, y, 10 + hash01(i + 2) * 10, hex(tint, 0.5f));
    }
}

// ---------------- 更新 ----------------
void MenuScene::update(float dt) {
    time += dt;
    Input& in = game.input;
    Audio& au = game.audio;

    if (page == Page::Settings) {
        if (!updateSettingsUI(game, subCursor)) page = Page::Main;
        return;
    }
    if (page == Page::About) {
        if (in.left() || in.right()) { aboutPage = 1 - aboutPage; au.play("select", 0.5f); }
        if (in.back() || in.confirm()) { page = Page::Main; au.play("back", 0.6f); }
        return;
    }
    if (page == Page::ConfirmNew) {
        if (in.left() || in.right() || in.up() || in.downKey()) { subCursor = 1 - subCursor; au.play("select", 0.5f); }
        if (in.back()) page = Page::Main;
        if (in.confirm()) {
            if (subCursor == 0) {
                au.play("confirm");
                game.changeScene(std::make_unique<StoryScene>(game, introStory(), StoryScene::Next::NewGame));
            } else {
                page = Page::Main;
            }
        }
        return;
    }

    if (in.up()) { cursor = (cursor + OPTION_COUNT - 1) % OPTION_COUNT; au.play("select", 0.5f); }
    if (in.downKey()) { cursor = (cursor + 1) % OPTION_COUNT; au.play("select", 0.5f); }
    if (cursor == OPT_LANGUAGE && (in.left() || in.right())) { switchLanguage(game); au.play("select", 0.5f); }
    if (in.confirm()) {
        switch (cursor) {
        case 0:
            if (game.hasSave()) { page = Page::ConfirmNew; subCursor = 1; au.play("select"); }
            else { au.play("confirm"); game.changeScene(std::make_unique<StoryScene>(game, introStory(), StoryScene::Next::NewGame)); }
            break;
        case 1:
            if (game.hasSave()) { au.play("confirm"); game.changeScene(std::make_unique<PlayScene>(game, PlayScene::Start::Continue)); }
            else au.play("error");
            break;
        case 2:
            au.play("confirm");
            game.changeScene(std::make_unique<PlayScene>(game, PlayScene::Start::BossRush));
            break;
        case 3: page = Page::Settings; subCursor = 0; au.play("select"); break;
        case OPT_LANGUAGE: switchLanguage(game); au.play("confirm", 0.6f); break;
        case 5: page = Page::About; aboutPage = 0; au.play("select"); break;
        case 6: game.quit(); break;
        }
    }
    if (in.back()) cursor = OPTION_COUNT - 1;
}

// ---------------- 繪製 ----------------
void MenuScene::draw() {
    const Assets& a = game.assets;
    drawBackdrop(game, time, TIME);

    // 主角站在背景圖左下的屋頂上（跟著背景一起緩慢平移）
    float hx = 230 + std::sin(time * 0.05f) * 12, hy = 636;
    int frame = (int)(time / 0.25f) % 4;
    draw::hero(a.bmp("sprites/hero"), frame, hx, hy, false, al_map_rgb(255, 255, 255), 4);
    glow(a.bmp("fx/glow"), hx, hy - 50, 200, hex(HERO, 0.18f));

    // Logo
    ALLEGRO_BITMAP* logo = a.bmp("ui/logo");
    if (logo) {
        float bw = (float)al_get_bitmap_width(logo), bh = (float)al_get_bitmap_height(logo);
        float s = 560 / bw;
        al_draw_scaled_bitmap(logo, 0, 0, bw, bh, 120, 60, bw * s, bh * s, 0);
        textShadow(a.medium, hex(GOLD), 400, 60 + bh * s + 4, ALLEGRO_ALIGN_CENTRE, "Echoes of a Shattered Hour");
    } else {
        glow(a.bmp("fx/glow"), 420, 140, 700, hex(TIME, 0.12f));
        float pulse = 0.85f + 0.15f * std::sin(time * 2);
        textShadow(a.title, hex(TIME, pulse), 120, 70, 0, "CHRONO");
        textShadow(a.title, hex(WHITE), 120, 160, 0, "ECHO");
        al_draw_line(124, 262, 560, 262, hex(GOLD, 0.8f), 2);
        text(a.medium, hex(GOLD), 124, 272, 0, "Echoes of a Shattered Hour");
    }

    if (page == Page::Settings) {
        panel(360, 150, 680, 440, hex(TIME));
        textShadow(a.medium, hex(TIME), 700, 166, ALLEGRO_ALIGN_CENTRE, "SETTINGS");
        drawSettingsUI(game, subCursor, 400, 240);
        text(a.small, hex(0x8FA8B0), 700, 620, ALLEGRO_ALIGN_CENTRE, "[W/S] Select   [A/D] Adjust   [Esc] Back");
        return;
    }
    if (page == Page::About) {
        panel(180, 110, 920, 540, hex(GOLD));
        if (aboutPage == 0) {
            textShadow(a.medium, hex(GOLD), 640, 126, ALLEGRO_ALIGN_CENTRE, "ABOUT  -  HOW TO PLAY");
            const char* lines[] = {
                "You are the last Mender of Aurelia, a city frozen by its own guardian.",
                "Your Echo Gauntlet records the last 5 seconds of your actions.",
                "Summon your Echo to replay them: two of you, fighting in one moment.",
                "",
                "WASD  Move / Face direction (A D turn)",
                "Left Click / J  Attack      Right Click / K  Perfect Parry",
                "Space  Dash                 Q  Shockwave (breaks cracked walls)",
                "E  Summon Echo              R  Time Rift (slows enemies)",
                "1 2 3 / Tab  Switch weapon  H  Use Repair Kit",
                "F  Interact    I  Inventory    L  Quest Log    M  Minimap    Esc  Pause",
            };
            for (int i = 0; i < 10; i++) text(a.small, hex(WHITE), 230, 190 + i * 38, 0, lines[i]);
        } else {
            textShadow(a.medium, hex(GOLD), 640, 126, ALLEGRO_ALIGN_CENTRE, "ABOUT  -  CREDITS");
            const char* lines[] = {
                "CHRONO ECHO  -  an original game written in C++ with Allegro 5.",
                "Course: Introduction to Programming II (I2P2), Final Project 2026.",
                "",
                "Environment, enemy and item sprites: Thetra00 SciFi Dungeon Tileset (CC0)",
                "Characters, bosses, relics, portraits and story art: AI-generated (ChatGPT)",
                "Particles and sound effects: Kenney.nl (CC0)",
                "Music: yd and SRG774 via OpenGameArt (CC0)",
                "Fonts: Cubic 11 and Oxanium (SIL Open Font License)",
                "",
                "Full asset list with sources: ASSET_CREDITS.md",
            };
            for (int i = 0; i < 10; i++) text(a.small, hex(WHITE), 230, 190 + i * 38, 0, lines[i]);
        }
        text(a.small, hex(0x8FA8B0), 640, 610, ALLEGRO_ALIGN_CENTRE, "[A/D] Page " + std::to_string(aboutPage + 1) + "/2   [Esc] Back");
        return;
    }

    // 主選單選項（背後墊一塊半透明底，避免和背景圖混在一起）
    float mx = 960, my = 300;
    al_draw_filled_rounded_rectangle(mx - 200, my - 24, mx + 200, my + OPTION_COUNT * 52.0f + 4, 10, 10,
                                     col(5, 10, 18, 0.62f));
    for (int i = 0; i < OPTION_COUNT; i++) {
        float y = my + i * 52.0f;
        bool sel = i == cursor;
        bool disabled = i == 1 && !game.hasSave();
        if (sel) {
            al_draw_filled_rectangle(mx - 180, y - 6, mx + 180, y + 44, hex(TIME, 0.15f));
            al_draw_filled_rectangle(mx - 180, y - 6, mx - 174, y + 44, hex(TIME));
            glow(a.bmp("fx/glow"), mx - 200, y + 19, 40, hex(TIME));
        }
        std::string label = OPTIONS[i];
        if (i == OPT_LANGUAGE) label = std::string("Language: ") + languageName(language());   // 例如 "Language: English"
        text(a.medium, hex(disabled ? 0x6A7A84 : (sel ? GOLD : WHITE)), mx, y, ALLEGRO_ALIGN_CENTRE, label);
    }
    text(a.small, hex(0x6F8890), cfg::SCREEN_W - 20, cfg::SCREEN_H - 34, ALLEGRO_ALIGN_RIGHT,
         "[W/S] Select   [Enter] Confirm");

    if (page == Page::ConfirmNew) {
        al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, col(0, 0, 0, 0.6f));
        panel(340, 250, 600, 220, hex(DANGER));
        text(a.medium, hex(WHITE), 640, 280, ALLEGRO_ALIGN_CENTRE, "Start over? Your save will be lost.");
        const char* yn[2] = {"Yes, start over", "No"};
        for (int i = 0; i < 2; i++) {
            float x = 500 + i * 280.0f;
            if (i == subCursor) al_draw_filled_rounded_rectangle(x - 130, 370, x + 130, 420, 4, 4, hex(DANGER, 0.3f));
            text(a.medium, hex(i == subCursor ? GOLD : WHITE), x, 378, ALLEGRO_ALIGN_CENTRE, yn[i]);
        }
    }
}
