#pragma once

class Game;

// 場景基底類別：主選單、遊戲、劇情、結局都繼承它
class Scene {
public:
    explicit Scene(Game& g) : game(g) {}
    virtual ~Scene() = default;
    virtual void update(float dt) = 0;  // 每秒固定呼叫 60 次
    virtual void draw() = 0;

protected:
    Game& game;  // 借用：Game 一定比 Scene 活得久
};
