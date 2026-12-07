#include "StoryScene.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>
#include "Config.h"
#include "Draw.h"
#include "Lang.h"
#include "Game.h"
#include "MenuScene.h"
#include "PlayScene.h"

using namespace draw;

StoryScene::StoryScene(Game& g, std::vector<std::string> p, Next n, std::string c)
    : Scene(g), pages(std::move(p)), next(n), cg(std::move(c)) {
    for (std::string& page : pages) page = tr(page);   // 打字機效果要用翻譯後的長度
    g.audio.playMusic("ending");
}

void StoryScene::finish() {
    if (done) return;
    done = true;
    if (next == Next::NewGame) game.changeScene(std::make_unique<PlayScene>(game, PlayScene::Start::NewGame));
    else game.changeScene(std::make_unique<MenuScene>(game));
}

void StoryScene::update(float dt) {
    time += dt;
    Input& in = game.input;
    if (page >= pages.size()) { finish(); return; }
    chars += dt * 40;
    if (in.back()) { finish(); return; }   // Esc 跳過整段劇情
    if (in.confirm() || in.mousePressed(1)) {
        if (chars < pages[page].size()) chars = (float)pages[page].size();
        else {
            page++;
            chars = 0;
            game.audio.play("blip", 0.4f);
            if (page >= pages.size()) finish();
        }
    }
}

void StoryScene::draw() {
    const Assets& a = game.assets;
    ALLEGRO_BITMAP* art = a.bmp(cg);
    if (art) {
        float bw = (float)al_get_bitmap_width(art), bh = (float)al_get_bitmap_height(art);
        float s = std::max(cfg::SCREEN_W / bw, cfg::SCREEN_H / bh) * (1.0f + time * 0.004f);   // 緩慢推近
        al_draw_scaled_bitmap(art, 0, 0, bw, bh, cfg::SCREEN_W / 2.0f - bw * s / 2, cfg::SCREEN_H / 2.0f - bh * s / 2,
                              bw * s, bh * s, 0);
        al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, col(0, 0, 0, 0.35f));
    } else {
        drawBackdrop(game, time, TIME);
        al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, col(0, 0, 0, 0.45f));
    }
    if (page >= pages.size()) return;
    float y = 470;
    panel(140, y, 1000, 170, hex(TIME), 0.8f);
    wrapped(a.medium, hex(WHITE), 180, y + 34, 920, 44, pages[page], (int)chars);
    text(a.small, hex(0x8FA8B0), 1110, y + 132, ALLEGRO_ALIGN_RIGHT,
         std::to_string(page + 1) + " / " + std::to_string(pages.size()) + "    [F] Next   [Esc] Skip");
}
