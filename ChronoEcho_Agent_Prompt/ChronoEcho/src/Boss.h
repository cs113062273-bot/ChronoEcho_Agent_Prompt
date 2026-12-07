#pragma once
#include <deque>
#include <vector>
#include "BossFrames.h"
#include "Entity.h"

enum BossKind { BOSS_WARDEN, BOSS_PARADOX, BOSS_FORGE, BOSS_CHRONOS, BOSS_KIND_COUNT };


// 護盾節點：兩個節點必須「同時」處於充能狀態才會破盾 → 需要時間殘影幫忙
struct ShieldNode {
    float x, y;
    float chargedUntil = -1;   // 世界時間；被近戰命中後充能 1 秒
    float flash = 0;
};

// 時間主宰第三階段會「重播」自己 2.5 秒前發射過的子彈（Boss 版的時間殘影）
struct BossShot {
    float time;
    float x, y, vx, vy;
};

class Boss : public Entity {
public:
    Boss(BossKind kind, float x, float y);
    void update(World& w, float dt) override;
    void draw(World& w) override;
    void takeHit(World& w, const Hit& hit);
    void hitNode(World& w, size_t index, const Hit& hit);
    bool shieldUp() const { return !nodes.empty() && vulnerable <= 0; }
    void spawnDeathAnim(World& w) const;   // 死亡動畫（純視覺特效，Boss 本身已經消失）

    const char* name() const;
    const char* subtitle() const;
    const char* flag() const;      // 打倒後設定的旗標，例如 "boss_warden"

    BossKind kind;
    int phase = 1;
    float flash = 0, stun = 0, vulnerable = 0;
    float animTime = 0;
    std::vector<ShieldNode> nodes;
    float homeX, homeY;            // 競技場中心

private:
    void choosePattern(World& w);
    void updateWarden(World& w, float dt, bool forge);
    void updateParadox(World& w, float dt);
    void updateChronos(World& w, float dt);
    void fire(World& w, float x, float y, float angle, float speed, int kind, float dmg);
    void ringOfShots(World& w, int count, float speed, float offset, int kind, float dmg);
    void setupNodes(int count, float radius);

    // ---- 動畫（只影響畫面，不影響戰鬥判定）----
    BossAnim pickAnim() const;               // 依目前招式決定要播哪個動畫
    void pose(BossAnim a, float seconds);    // 短暫強制播放某個動畫（例如落拳那一下）
    int frameOf(BossAnim a, float t) const;  // 動畫播放 t 秒時是第幾格
    const char* atlas() const;               // 這隻 Boss 的格子圖名稱
    float footY() const;                     // 格子底邊要放的 y（浮空 Boss 會上下飄）
    bool facingLeft(const World& w) const;
    BossAnim anim = BA_IDLE;
    float animClock = 0;                     // 目前動畫已播放幾秒
    BossAnim poseAnim = BA_IDLE;
    float poseTimer = 0;

    int pattern = -1;          // -1 = 待機中
    float patternTimer = 2.0f;
    float actionTimer = 0;
    int step = 0;
    float angle = 0;               // 旋轉雷射、彈幕角度
    float chargeVX = 0, chargeVY = 0;
    float laserAngle = 0;
    float laserWarn = 0, laserOn = 0;
    float clock = 0;
    std::deque<BossShot> shotHistory;
};
