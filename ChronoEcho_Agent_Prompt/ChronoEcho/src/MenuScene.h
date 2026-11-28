#pragma once
#include "Scene.h"

// 主選單：New Game / Continue / Boss Rush / Settings / About / Exit
class MenuScene : public Scene {
public:
    explicit MenuScene(Game& g);
    void update(float dt) override;
    void draw() override;

private:
    enum class Page { Main, Settings, About, ConfirmNew };
    Page page = Page::Main;
    int cursor = 0;
    int subCursor = 0;
    int aboutPage = 0;
    float time = 0;
};

// 主選單、劇情、結局共用的動態背景（星空、城市剪影、時間核心）
void drawBackdrop(Game& g, float time, unsigned tint);
