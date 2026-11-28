#pragma once
// ============================================================
//  遊戲中的介面視窗。PlayScene 一次只開一個 Panel（其他排隊），
//  Panel 開啟時世界暫停。每個 Panel：
//    update() 回傳 false 代表要關閉
//    draw()   在螢幕座標畫出介面
// ============================================================
#include <functional>
#include <string>
#include <vector>
#include "Dialogue.h"
#include "Progress.h"

class PlayScene;
class Game;

class Panel {
public:
    virtual ~Panel() = default;
    virtual bool update(PlayScene& s) = 0;
    virtual void draw(PlayScene& s) = 0;
};

// NPC 對話：打字機效果、立繪
class DialogPanel : public Panel {
public:
    DialogPanel(Conversation c, std::string npcId) : convo(std::move(c)), npc(std::move(npcId)) {}
    bool update(PlayScene& s) override;
    void draw(PlayScene& s) override;

private:
    Conversation convo;
    std::string npc;
    size_t line = 0;
    float chars = 0;
    float blipTimer = 0;
};

// 簡單訊息（告示牌、獲得物品）
class MessagePanel : public Panel {
public:
    MessagePanel(std::string title, std::string text, unsigned color = 0x78F4DF)
        : title(std::move(title)), text(std::move(text)), color(color) {}
    bool update(PlayScene& s) override;
    void draw(PlayScene& s) override;

private:
    std::string title, text;
    unsigned color;
    float timer = 0;
};

// 選項清單（存檔終端等）
class ChoicePanel : public Panel {
public:
    using Callback = std::function<void(PlayScene&, int)>;
    ChoicePanel(std::string title, std::vector<std::string> options, Callback onPick)
        : title(std::move(title)), options(std::move(options)), onPick(std::move(onPick)) {}
    bool update(PlayScene& s) override;
    void draw(PlayScene& s) override;

private:
    std::string title;
    std::vector<std::string> options;
    Callback onPick;
    int cursor = 0;
};

class ShopPanel : public Panel {
public:
    bool update(PlayScene& s) override;
    void draw(PlayScene& s) override;

private:
    struct Entry { int kind; int id; };   // kind: 0 道具 1 武器 2 遺物 3 生命強化
    std::vector<Entry> entries();
    int cursor = 0;
    float flash = 0;
    std::string message;
};

class InventoryPanel : public Panel {
public:
    bool update(PlayScene& s) override;
    void draw(PlayScene& s) override;

private:
    int tab = 0;      // 0 武器 1 遺物 2 道具
    int cursor = 0;
};

class LevelUpPanel : public Panel {
public:
    explicit LevelUpPanel(unsigned seed) : cards(rollUpgrades(seed)) {}
    bool update(PlayScene& s) override;
    void draw(PlayScene& s) override;

private:
    std::vector<UpgradeCard> cards;
    int cursor = 1;
    float anim = 0;
};

class PausePanel : public Panel {
public:
    bool update(PlayScene& s) override;
    void draw(PlayScene& s) override;

private:
    int cursor = 0;
};

class QuestPanel : public Panel {
public:
    bool update(PlayScene& s) override;
    void draw(PlayScene& s) override;
};

class CodexPanel : public Panel {
public:
    bool update(PlayScene& s) override;
    void draw(PlayScene& s) override;

private:
    int tab = 0;      // 0 敵人 1 Boss 2 成就 3 統計
    int cursor = 0;
};

class MapPanel : public Panel {
public:
    bool update(PlayScene& s) override;
    void draw(PlayScene& s) override;

private:
    int cursor = 1;
    float anim = 0;
};

class SettingsPanel : public Panel {
public:
    bool update(PlayScene& s) override;
    void draw(PlayScene& s) override;

private:
    int cursor = 0;
};

class GameOverPanel : public Panel {
public:
    bool update(PlayScene& s) override;
    void draw(PlayScene& s) override;

private:
    int cursor = 0;
    float anim = 0;
};

// 設定畫面（主選單與暫停選單共用）
bool updateSettingsUI(Game& g, int& cursor);   // 回傳 false = 返回
void drawSettingsUI(Game& g, int cursor, float x, float y);

// 圖示繪製（商店、背包共用）
void drawWeaponIcon(Game& g, int weapon, float cx, float cy, float scale);
void drawItemIcon(Game& g, int item, float cx, float cy, float scale);
void drawRelicIcon(Game& g, int relic, float cx, float cy, float size);
