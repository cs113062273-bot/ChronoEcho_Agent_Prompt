#pragma once
#include <functional>
#include <string>
#include <vector>

class Game;
class PlayScene;

// ============================================================
//  自動截圖巡覽（除錯工具）：ChronoEcho.exe --shots
//  依序打開選單、每張地圖、各種介面與結局，模擬按鍵戰鬥，
//  把畫面存到 screenshots/*.png，最後自動關閉遊戲。
//  用途：(1) 確認所有地圖都能載入、不會當機  (2) 產生 README 用的真實截圖
//  一般遊玩不會用到這個檔案；遊戲中按 F12 也可以手動截圖。
// ============================================================
class ShotTour {
public:
    ShotTour(Game& g, bool chinese);   // chinese = true 時切成繁體中文，截圖檔名加 zh_
    ~ShotTour();
    void update();   // 每個邏輯影格呼叫一次（在場景 update 之前）

private:
    struct Step {
        int frames;                    // 執行 action 後等幾格
        std::function<void()> action;  // 這一步要做的事
        std::string shot;              // 等完之後存的截圖名稱（空字串 = 不截圖）
        bool fight = false;            // 等待期間是否自動攻擊最近的敵人
        bool advance = false;          // 等待期間每 15 格按一次 F（自動翻對話）
    };
    PlayScene* play();
    void buffPlayer();
    void fightNearest();
    void moveNearEnemy();
    void killBoss();                   // 直接打倒 Boss，用來檢查「打倒 Boss 之後」的流程
    void readySkills();                // 補滿能量、清除技能冷卻
    void key(int keycode);             // 模擬按一下鍵盤
    void mouseButton(bool down);

    Game& game;
    std::string prefix;   // 截圖檔名前綴（中文版是 "zh_"）
    std::vector<Step> steps;
    size_t index = 0;
    int timer = 0;
    bool started = false;
    bool holding = false;
};
