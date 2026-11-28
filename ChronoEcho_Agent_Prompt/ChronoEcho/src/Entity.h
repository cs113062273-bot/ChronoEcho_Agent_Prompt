#pragma once
#include <cmath>

class World;
class TileMap;

// 一次攻擊命中的資訊
struct Hit {
    float damage = 0;
    float srcX = 0, srcY = 0;   // 攻擊來源（用來算擊退方向、背刺）
    float knockback = 0;        // 擊退速度
    bool fromEcho = false;      // 是否由時間殘影造成
    bool heavy = false;         // 重擊：可破盾
    bool melee = true;          // 近戰（悖論之眼的護盾節點只吃近戰）
    bool crit = false;
};

// 所有遊戲物件的共同基底類別（多型：World 用 Entity* 統一做 Y-sort 繪製）
class Entity {
public:
    virtual ~Entity() = default;
    virtual void update(World& w, float dt) = 0;
    virtual void draw(World& w) = 0;

    float x = 0, y = 0;       // 腳底中心（世界座標）
    float kx = 0, ky = 0;     // 擊退速度，會逐漸衰減
    float radius = 5;         // 碰撞半徑
    float hp = 1, maxHp = 1;
    bool alive = true;

    float centerY() const { return y - 7; }   // 身體中心（命中判定用）
    float distTo(float ox, float oy) const { return std::sqrt((x - ox) * (x - ox) + (y - oy) * (y - oy)); }

    // 先移動 X 再移動 Y，各自檢查碰撞 → 撞牆時可以沿著牆滑動
    // 回傳是否有撞到牆
    bool moveBy(const TileMap& map, float dx, float dy, bool enemy);
};
