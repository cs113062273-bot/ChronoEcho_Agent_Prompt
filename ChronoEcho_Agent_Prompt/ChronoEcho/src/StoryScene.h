#pragma once
#include <string>
#include <vector>
#include "Scene.h"

// 劇情頁：逐頁打字顯示文字，結束後進入下一個場景
class StoryScene : public Scene {
public:
    enum class Next { NewGame, Title };
    StoryScene(Game& g, std::vector<std::string> pages, Next next, std::string cg = "cg/chapter0");
    void update(float dt) override;
    void draw() override;

private:
    void finish();
    std::vector<std::string> pages;
    Next next;
    std::string cg;
    size_t page = 0;
    float chars = 0;
    float time = 0;
    bool done = false;
};
