#pragma once
#include <string>
#include "Entity.h"

// 可以對話的 NPC
class Npc : public Entity {
public:
    Npc(const std::string& id, float x, float y);
    void update(World& w, float dt) override;
    void draw(World& w) override;

    std::string id;     // 對話資料用的 id，例如 "iris"
    std::string name;   // 顯示名稱
    int spriteRow;      // npcs.png 的第幾列；-1 = 商人機器人（用 tileset）
    float animTime = 0;
    bool facingLeft = false;
};

// 寶箱：內容由地圖檔頭的 chest 行決定，開過的寶箱記在 Progress 旗標
class Chest : public Entity {
public:
    Chest(const std::string& flag, const std::string& content, float x, float y);
    void update(World& w, float dt) override;
    void draw(World& w) override;

    std::string flag;       // 例如 "chest_ch1_0"
    std::string content;    // 例如 "shards 60"、"relic 4"、"gear"
    bool opened = false;
    float glowTime = 0;
};
