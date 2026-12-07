#pragma once
#include <allegro5/allegro.h>
#include <memory>
#include <string>
#include "Assets.h"
#include "Audio.h"
#include "Input.h"
#include "Progress.h"
#include "Scene.h"

class ShotTour;

// 遊戲主體：初始化 Allegro、跑主迴圈、管理場景切換。
// 擁有：視窗、計時器、事件佇列、Assets、Audio、Progress、目前場景。
class Game {
public:
    Game();
    ~Game();
    bool init();
    void run();

    // 切換場景（淡出 → 換場景 → 淡入）。
    // 不會立刻刪除舊場景，等目前這一幀結束才換，避免「正在執行的物件把自己刪掉」。
    void changeScene(std::unique_ptr<Scene> next);
    void quit() { running = false; }
    void applySettings();       // 套用音量、全螢幕
    bool hasSave() const;
    Scene* currentScene() { return scene.get(); }
    void requestScreenshot(const std::string& name) { shotName = name; }   // 這一幀畫完後存成 PNG
    void startShotTour(bool chinese);   // 命令列參數 --shots / --shots-zh（見 ShotTour.h）

    Input input;
    Assets assets;
    Audio audio;
    Progress progress;
    Settings settings;
    float fps = 60;

private:
    void computeViewport(float& scale, float& ox, float& oy) const;
    ALLEGRO_DISPLAY* display = nullptr;
    ALLEGRO_BITMAP* canvas = nullptr;   // 1280x720 的畫布
    ALLEGRO_TIMER* timer = nullptr;
    ALLEGRO_EVENT_QUEUE* queue = nullptr;
    std::unique_ptr<Scene> scene;
    std::unique_ptr<Scene> pending;
    float fadeAlpha = 1.0f;  // 1 = 全黑
    int fadeDir = -1;        // -1 淡入中，+1 淡出中，0 不動
    bool running = true;
    bool isFullscreen = false;
    std::string shotName;                 // 非空字串 = 這一幀要截圖
    std::unique_ptr<ShotTour> tour;
};
