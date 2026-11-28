#pragma once
#include <string>
#include <vector>
#include "Scene.h"

// 結局與結算畫面：結局文字 → 通關統計 → Restart / Title
class EndingScene : public Scene {
public:
    enum class Kind { TrueEnding, NormalEnding, BossRush };
    EndingScene(Game& g, Kind kind, float rushTime);
    void update(float dt) override;
    void draw() override;

private:
    Kind kind;
    float rushTime;
    std::vector<std::string> pages;
    size_t page = 0;
    float chars = 0;
    float time = 0;
    bool showStats = false;
    int cursor = 0;
    std::string rank;
};
