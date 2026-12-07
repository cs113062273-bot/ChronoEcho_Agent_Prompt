#pragma once
#include <deque>
#include <memory>
#include <string>
#include "Dialogue.h"
#include "Panels.h"
#include "Scene.h"
#include "World.h"

// 遊戲進行中的場景：擁有 World（地圖與所有物件）與目前開啟的介面 Panel。
class PlayScene : public Scene {
public:
    enum class Start { NewGame, Continue, BossRush };
    PlayScene(Game& g, Start mode);
    void update(float dt) override;
    void draw() override;

    // 給 Panel 使用的操作
    void openPanel(std::unique_ptr<Panel> p);
    void closePanels() { panel.reset(); queued.clear(); }
    void travel(const std::string& map, int tx, int ty);   // 淡出 → 換地圖 → 淡入
    void autosave();
    void banner(const std::string& text);
    void onDialogueFinished(const std::string& after, const std::string& npcId, const std::string& reward);
    void returnToTitle();
    void retry();
    bool challenge() const { return mode == Start::BossRush; }
    Game& getGame() { return game; }

    World world;

private:
    void handleRequests();
    void onBossDefeated(int kind);
    void loadMap(const std::string& map, int tx, int ty);
    void startBossRush();
    void drawHUD();
    void drawBossBar();
    void drawMinimap();
    void drawSkillBar();

    Start mode;
    std::unique_ptr<Panel> panel;
    std::deque<std::unique_ptr<Panel>> queued;

    // 換地圖的淡出淡入
    std::string travelMap;
    int travelTx = -1, travelTy = -1;
    float travelFade = 0;
    int travelDir = 0;

    float introTimer = 0;      // Boss 登場演出
    float titleTimer = 0;      // 章節標題
    std::string titleText, titleSub;
    struct Banner {
        std::string text;
        float life;
    };
    std::deque<Banner> banners;
    float hintTimer = 0;       // 操作教學提示
    bool showMinimap = true;
    bool showFps = false;

    int rushIndex = 0;
    float rushTime = 0;
    float nextStepDelay = -1;  // Boss 死後延遲幾秒再前進（遺言對話 / 下一場 Boss / 結局）
    std::string rewardText;    // 打倒 Boss 的獎勵清單（已經翻譯好，一行一項）
    int pendingBossKind = -1;
};
