#pragma once
#include <allegro5/allegro.h>

// 鍵盤與滑鼠狀態。
//  down()    : 這一刻是否按住
//  pressed() : 這一個邏輯影格「剛按下」（每次 update 後清除）
class Input {
public:
    void onEvent(const ALLEGRO_EVENT& e);
    void endFrame();  // 每次邏輯更新結束時呼叫，清除 pressed 狀態

    bool down(int key) const { return keys[key]; }
    bool pressed(int key) const { return pressedKeys[key]; }
    bool mouseDown(int button) const { return mouse[button]; }
    bool mousePressed(int button) const { return mousePressedBtn[button]; }

    // 常用組合
    bool confirm() const { return pressed(ALLEGRO_KEY_ENTER) || pressed(ALLEGRO_KEY_SPACE) || pressed(ALLEGRO_KEY_F); }
    bool back() const { return pressed(ALLEGRO_KEY_ESCAPE); }
    bool up() const { return pressed(ALLEGRO_KEY_UP) || pressed(ALLEGRO_KEY_W); }
    bool downKey() const { return pressed(ALLEGRO_KEY_DOWN) || pressed(ALLEGRO_KEY_S); }
    bool left() const { return pressed(ALLEGRO_KEY_LEFT) || pressed(ALLEGRO_KEY_A); }
    bool right() const { return pressed(ALLEGRO_KEY_RIGHT) || pressed(ALLEGRO_KEY_D); }

    float mouseX = 0, mouseY = 0;   // 螢幕座標
    int wheel = 0;                  // 本影格滾輪變化

private:
    bool keys[ALLEGRO_KEY_MAX] = {};
    bool pressedKeys[ALLEGRO_KEY_MAX] = {};
    bool mouse[8] = {};
    bool mousePressedBtn[8] = {};
    int lastWheel = 0;
};
