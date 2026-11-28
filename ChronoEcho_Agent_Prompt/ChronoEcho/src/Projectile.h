#pragma once
#include <vector>
#include "Entity.h"

enum ProjectileKind {
    PROJ_BOLT,      // 玩家脈衝槍
    PROJ_BULLET,    // 一般敵彈
    PROJ_SLOW,      // 時間異常體：命中會減速
    PROJ_ORB,       // Boss 大型能量球
    PROJ_REWIND,    // 時間主宰：飛一段時間後倒轉方向
};

class Projectile : public Entity {
public:
    Projectile(ProjectileKind kind, float x, float y, float vx, float vy, float damage, bool fromPlayer);
    void update(World& w, float dt) override;
    void draw(World& w) override;

    ProjectileKind kind;
    float vx, vy, damage;
    float life = 2.5f, age = 0;
    bool fromPlayer;
    bool fromEcho = false;
    bool pierce = false;
    std::vector<const void*> alreadyHit;  // 穿透子彈：同一個目標只打一次
};
