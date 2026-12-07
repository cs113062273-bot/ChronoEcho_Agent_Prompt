#include "Assets.h"
#include <allegro5/allegro_ttf.h>
#include <cstdio>

Assets::~Assets() {
    for (auto& kv : bitmaps) al_destroy_bitmap(kv.second);
    ALLEGRO_FONT* fonts[] = {small, medium, large, title, number, titleCjk, numberCjk};
    for (ALLEGRO_FONT* f : fonts)
        if (f) al_destroy_font(f);
}

bool Assets::loadBitmap(const std::string& name, bool required) {
    std::string path = "assets/" + name + ".png";
    if (!al_filename_exists(path.c_str())) {
        if (required) std::fprintf(stderr, "[Assets] missing required file: %s\n", path.c_str());
        return !required;
    }
    ALLEGRO_BITMAP* b = al_load_bitmap(path.c_str());
    if (!b) {
        std::fprintf(stderr, "[Assets] failed to load: %s\n", path.c_str());
        return !required;
    }
    bitmaps[name] = b;
    return true;
}

ALLEGRO_BITMAP* Assets::bmp(const std::string& name) const {
    auto it = bitmaps.find(name);
    return it == bitmaps.end() ? nullptr : it->second;
}

bool Assets::loadAll() {
    bool ok = true;
    // 像素圖使用最近鄰取樣（不模糊）
    al_set_new_bitmap_flags(ALLEGRO_VIDEO_BITMAP);
    // 角色與道具的格子圖（由 tools/process_generated.py 從 assets_src/generated/ 產生）
    const char* required[] = {"sprites/tileset", "sprites/hero", "sprites/npcs", "sprites/props",
                              "sprites/boss_warden", "sprites/boss_paradox", "sprites/boss_chronos", "sprites/boss_forge",
                              "fx/relic_vfx"};
    for (const char* n : required) ok = loadBitmap(n, true) && ok;
    // 遺物圖示常被縮小顯示：縮小時用線性取樣避免鋸齒，放大時仍保持像素感
    al_set_new_bitmap_flags(ALLEGRO_VIDEO_BITMAP | ALLEGRO_MIN_LINEAR);
    ok = loadBitmap("ui/relics", true) && ok;

    // 特效貼圖用線性取樣（柔和光暈）
    al_set_new_bitmap_flags(ALLEGRO_VIDEO_BITMAP | ALLEGRO_MIN_LINEAR | ALLEGRO_MAG_LINEAR);
    const char* fx[] = {"glow", "ring", "slash", "spark", "star", "smoke", "magic",
                        "twirl", "flare", "scorch", "trace", "symbol"};
    for (const char* n : fx) ok = loadBitmap(std::string("fx/") + n, true) && ok;

    // 插畫：缺少時程式會改畫替代畫面，所以是選用的
    const char* optional[] = {
        "ui/menu_bg", "ui/logo",
        "portraits/iris", "portraits/kai", "portraits/mina", "portraits/bolt",
        "portraits/researcher", "portraits/worker", "portraits/watcher", "portraits/hero",
        "cg/chapter0", "cg/chapter1", "cg/chapter2", "cg/chapter3", "cg/chapter4",
        "cg/ending_true", "cg/ending_normal"};
    for (const char* n : optional) loadBitmap(n, false);
    al_set_new_bitmap_flags(ALLEGRO_VIDEO_BITMAP);

    // 字型：Cubic 11 是 11px 像素字，用 11 的倍數大小才會銳利
    int mono = ALLEGRO_TTF_MONOCHROME;
    small = al_load_ttf_font("assets/fonts/Cubic_11.ttf", 22, mono);
    medium = al_load_ttf_font("assets/fonts/Cubic_11.ttf", 33, mono);
    large = al_load_ttf_font("assets/fonts/Cubic_11.ttf", 44, mono);
    title = al_load_ttf_font("assets/fonts/Oxanium.ttf", 84, 0);
    number = al_load_ttf_font("assets/fonts/Oxanium.ttf", 22, 0);
    if (!small || !medium || !large || !title || !number) {
        std::fprintf(stderr, "[Assets] failed to load fonts\n");
        return false;
    }
    // 中文模式時，標題、數字字型（Oxanium）裡沒有的中文字由 Cubic 11 補上
    titleCjk = al_load_ttf_font("assets/fonts/Cubic_11.ttf", 66, mono);
    numberCjk = al_load_ttf_font("assets/fonts/Cubic_11.ttf", 22, mono);
    if (titleCjk) al_set_fallback_font(title, titleCjk);
    if (numberCjk) al_set_fallback_font(number, numberCjk);
    return ok;
}
