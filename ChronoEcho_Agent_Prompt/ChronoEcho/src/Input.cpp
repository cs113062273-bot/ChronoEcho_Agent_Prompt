#include "Input.h"
#include "Config.h"

void Input::onEvent(const ALLEGRO_EVENT& e) {
    switch (e.type) {
    case ALLEGRO_EVENT_KEY_DOWN:
        keys[e.keyboard.keycode] = true;
        pressedKeys[e.keyboard.keycode] = true;
        break;
    case ALLEGRO_EVENT_KEY_UP:
        keys[e.keyboard.keycode] = false;
        break;
    case ALLEGRO_EVENT_MOUSE_AXES:
        mouseX = (float)e.mouse.x;
        mouseY = (float)e.mouse.y;
        wheel += e.mouse.z - lastWheel;
        lastWheel = e.mouse.z;
        break;
    case ALLEGRO_EVENT_MOUSE_BUTTON_DOWN:
        if (e.mouse.button < 8) {
            mouse[e.mouse.button] = true;
            mousePressedBtn[e.mouse.button] = true;
        }
        break;
    case ALLEGRO_EVENT_MOUSE_BUTTON_UP:
        if (e.mouse.button < 8) mouse[e.mouse.button] = false;
        break;
    case ALLEGRO_EVENT_DISPLAY_SWITCH_OUT:
        // 切換視窗時放開所有按鍵，避免角色一直走
        for (bool& k : keys) k = false;
        for (bool& m : mouse) m = false;
        break;
    default:
        break;
    }
}

void Input::endFrame() {
    for (bool& k : pressedKeys) k = false;
    for (bool& m : mousePressedBtn) m = false;
    wheel = 0;
}
