#include "Game.h"
#include <allegro5/allegro_acodec.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_ttf.h>
#include <cstdio>
#include "Config.h"
#include "Draw.h"
#include "Lang.h"
#include "MenuScene.h"
#include "ShotTour.h"

Game::Game() = default;   // ShotTour 只有前置宣告，建構/解構要寫在 .cpp

Game::~Game() {
    // 先刪場景（場景可能還借用 assets），再釋放 Allegro 物件
    tour.reset();
    scene.reset();
    pending.reset();
    if (canvas) al_destroy_bitmap(canvas);
    if (timer) al_destroy_timer(timer);
    if (queue) al_destroy_event_queue(queue);
    if (display) al_destroy_display(display);
}

bool Game::init() {
    if (!al_init()) return false;
    al_init_primitives_addon();
    al_init_image_addon();
    al_init_font_addon();
    al_init_ttf_addon();
    al_install_keyboard();
    al_install_mouse();
    bool audioOk = al_install_audio() && al_init_acodec_addon();

    // 讓相對路徑 assets/... 永遠以執行檔所在資料夾為準
    ALLEGRO_PATH* dir = al_get_standard_path(ALLEGRO_RESOURCES_PATH);
    al_change_directory(al_path_cstr(dir, ALLEGRO_NATIVE_PATH_SEP));
    al_destroy_path(dir);

    settings.load(cfg::SETTINGS_FILE);
    loadTranslations("assets/lang/zh_TW.txt");   // 讀不到檔案也沒關係，只是一直顯示英文
    setLanguage(settings.language);

    al_set_new_display_flags(ALLEGRO_WINDOWED | ALLEGRO_RESIZABLE);
    al_set_new_display_option(ALLEGRO_VSYNC, 1, ALLEGRO_SUGGEST);
    display = al_create_display(cfg::SCREEN_W, cfg::SCREEN_H);
    if (!display) {
        std::fprintf(stderr, "Failed to create display\n");
        return false;
    }
    al_set_window_title(display, "CHRONO ECHO");

    // 所有畫面都先畫到 1280x720 的畫布，再縮放到視窗（支援全螢幕與調整視窗大小）
    al_set_new_bitmap_flags(ALLEGRO_VIDEO_BITMAP | ALLEGRO_MIN_LINEAR | ALLEGRO_MAG_LINEAR);
    canvas = al_create_bitmap(cfg::SCREEN_W, cfg::SCREEN_H);

    if (!assets.loadAll()) {
        std::fprintf(stderr, "Missing assets. Run the game from the ChronoEcho folder.\n");
        return false;
    }
    if (audioOk) audio.init();
    applySettings();

    timer = al_create_timer(1.0 / cfg::FPS);
    queue = al_create_event_queue();
    al_register_event_source(queue, al_get_display_event_source(display));
    al_register_event_source(queue, al_get_timer_event_source(timer));
    al_register_event_source(queue, al_get_keyboard_event_source());
    al_register_event_source(queue, al_get_mouse_event_source());

    scene = std::make_unique<MenuScene>(*this);
    return true;
}

void Game::applySettings() {
    audio.setMusicVolume(settings.musicVolume);
    audio.setSfxVolume(settings.sfxVolume);
    if (settings.fullscreen != isFullscreen) {
        al_set_display_flag(display, ALLEGRO_FULLSCREEN_WINDOW, settings.fullscreen);
        isFullscreen = settings.fullscreen;
    }
}

void Game::startShotTour(bool chinese) { tour = std::make_unique<ShotTour>(*this, chinese); }

bool Game::hasSave() const { return al_filename_exists(cfg::SAVE_FILE); }

void Game::changeScene(std::unique_ptr<Scene> next) {
    pending = std::move(next);
    fadeDir = 1;   // 開始淡出
}

// 畫布在視窗中的位置（保持 16:9，多出來的地方留黑邊）
void Game::computeViewport(float& scale, float& ox, float& oy) const {
    float dw = (float)al_get_display_width(display), dh = (float)al_get_display_height(display);
    scale = std::min(dw / cfg::SCREEN_W, dh / cfg::SCREEN_H);
    ox = (dw - cfg::SCREEN_W * scale) / 2;
    oy = (dh - cfg::SCREEN_H * scale) / 2;
}

void Game::run() {
    al_start_timer(timer);
    bool redraw = true;
    double lastFpsTime = al_get_time();
    int frames = 0;

    while (running) {
        ALLEGRO_EVENT ev;
        al_wait_for_event(queue, &ev);
        if (ev.type == ALLEGRO_EVENT_MOUSE_AXES || ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN ||
            ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP) {
            // 把視窗座標換算成 1280x720 畫布座標
            float s, ox, oy;
            computeViewport(s, ox, oy);
            ev.mouse.x = (int)((ev.mouse.x - ox) / s);
            ev.mouse.y = (int)((ev.mouse.y - oy) / s);
        }
        input.onEvent(ev);

        switch (ev.type) {
        case ALLEGRO_EVENT_DISPLAY_CLOSE:
            running = false;
            break;
        case ALLEGRO_EVENT_DISPLAY_RESIZE:
            al_acknowledge_resize(display);
            break;
        case ALLEGRO_EVENT_TIMER:
            // ---- 固定時間步長的邏輯更新 ----
            if (tour) tour->update();
            if (input.pressed(ALLEGRO_KEY_F12)) {   // F12 手動截圖
                char name[64];
                std::snprintf(name, sizeof name, "shot_%d", (int)(al_get_time() * 1000));
                requestScreenshot(name);
            }
            if (fadeDir == 1) {
                fadeAlpha += cfg::DT * 4.0f;
                if (fadeAlpha >= 1.0f) {
                    fadeAlpha = 1.0f;
                    scene = std::move(pending);   // 舊場景在這裡被釋放（unique_ptr）
                    fadeDir = -1;
                }
            } else {
                if (fadeDir == -1) {
                    fadeAlpha -= cfg::DT * 3.0f;
                    if (fadeAlpha <= 0) { fadeAlpha = 0; fadeDir = 0; }
                }
                if (scene) scene->update(cfg::DT);
            }
            input.endFrame();
            redraw = true;
            break;
        default:
            break;
        }

        if (redraw && al_is_event_queue_empty(queue)) {
            redraw = false;
            al_set_target_bitmap(canvas);
            ALLEGRO_TRANSFORM id;
            al_identity_transform(&id);
            al_use_transform(&id);
            if (scene) scene->draw();
            al_identity_transform(&id);
            al_use_transform(&id);
            if (fadeAlpha > 0)
                al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, draw::col(0, 0, 0, fadeAlpha));
            if (!shotName.empty()) {
                al_make_directory("screenshots");
                std::string path = "screenshots/" + shotName + ".png";
                if (!al_save_bitmap(path.c_str(), canvas)) std::fprintf(stderr, "Cannot save %s\n", path.c_str());
                shotName.clear();
            }

            al_set_target_backbuffer(display);
            al_identity_transform(&id);
            al_use_transform(&id);
            al_clear_to_color(al_map_rgb(0, 0, 0));
            float s, ox, oy;
            computeViewport(s, ox, oy);
            al_draw_scaled_bitmap(canvas, 0, 0, cfg::SCREEN_W, cfg::SCREEN_H, ox, oy, cfg::SCREEN_W * s,
                                  cfg::SCREEN_H * s, 0);
            al_flip_display();

            frames++;
            double now = al_get_time();
            if (now - lastFpsTime >= 1.0) {
                fps = (float)(frames / (now - lastFpsTime));
                frames = 0;
                lastFpsTime = now;
            }
        }
    }
    settings.save(cfg::SETTINGS_FILE);
}
