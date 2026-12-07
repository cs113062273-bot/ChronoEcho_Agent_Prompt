#pragma once
#include "Entity.h"

// 8 種一般敵人 + 特殊物件。每一種的「數值」寫在 Enemy.cpp 的 ENEMY_TABLE；
// 「行為」在 Enemy::update 的有限狀態機（FSM）裡依種類分支。
enum EnemyType {
    EN_PATROLLER,   // 巡邏者：沿路巡邏，發現玩家後追擊、近身重擊
    EN_HUNTER,      // 追獵者：蓄力後高速衝刺
    EN_SENTRY,      // 哨兵：保持距離，發射三連彈
    EN_BULWARK,     // 重裝守衛：正面護盾，背後是弱點
    EN_BOMBER,      // 自爆機械：靠近後倒數爆炸
    EN_ASSASSIN,    // 相位刺客：隱形後出現在目標背後
    EN_DRONE,       // 修復無人機：替附近敵人回血、會逃離玩家
    EN_ANOMALY,     // 時間異常體：發射環狀減速彈幕
    EN_BARREL,      // 炸藥桶（被打破會爆炸）
    EN_DUMMY,       // 訓練假人
    EN_MINION,      // Boss 召喚的小怪
    EN_TYPE_COUNT
};

// 有限狀態機的狀態（對照 references/enemy-fsm.svg）
enum AIState { AI_PATROL, AI_CHASE, AI_WINDUP, AI_ATTACK, AI_RECOVER, AI_DEAD };

struct EnemyInfo {
    const char* name;
    const char* lore;       // 圖鑑說明
    float hp, speed, damage;
    float sight;            // 發現玩家的距離
    float attackRange;      // 進入這個距離就開始蓄力
    float windup;           // 蓄力（預警）時間
    float recover;          // 攻擊後的硬直時間
    int exp, shards;
    int sx, sy;             // tileset 上第一格的座標（16x16，往下 16 像素是第二格）
    float scale;
};
const EnemyInfo& enemyInfo(int type);

class Enemy : public Entity {
public:
    Enemy(EnemyType type, float x, float y);
    void update(World& w, float dt) override;
    void draw(World& w) override;
    void takeHit(World& w, const Hit& hit);
    bool isEnemyLike() const { return type != EN_BARREL && type != EN_DUMMY; }

    EnemyType type;
    AIState state = AI_PATROL;
    float stateTimer = 0;
    float homeX, homeY;          // 巡邏中心
    float patrolAngle = 0;
    float attackAngle = 0;       // 蓄力時鎖定的方向
    float targetX = 0, targetY = 0;
    float flash = 0;             // 受擊閃白
    float hitTimer = 0;          // 受擊後的後仰與壓扁（純視覺，0.15 秒）
    float hitDirX = 0, hitDirY = 0;   // 被打的方向（往這個方向後仰）
    float actionTimer = 0;       // 通用計時（無人機治療、刺客隱形…）
    float lastHitByPlayer = -9, lastHitByEcho = -9;  // 共鳴判定用（世界時間）
    int lastDashId = -1;
    bool invisible = false;
    bool countsForStats = true;  // Boss 召喚物也算擊殺
    float animTime = 0;

private:
    void changeState(AIState s, float timer) { state = s; stateTimer = timer; }
    void chaseStep(World& w, float dt, float speedMul);
    void startAttack(World& w);
    void die(World& w);
};
