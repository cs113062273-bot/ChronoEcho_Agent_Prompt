#pragma once
#include "Entity.h"
#include "Progress.h"

// 主角：時間修復者
// 永久資料（等級、裝備、生命）放在 Progress::player（PlayerData），這裡只「借用」指標；
// 這個類別只保存冷卻、動畫等「執行期」狀態。
class Player : public Entity {
public:
    Player() { radius = 4.5f; }
    void update(World& w, float dt) override;
    void draw(World& w) override;

    // 受到傷害；回傳是否被完美格擋
    bool takeDamage(World& w, float dmg, float srcX, float srcY, bool parryable);
    void resetForMap();         // 換地圖時重置暫時狀態
    float cooldownMul() const;  // 碎裂時鐘：冷卻 ×0.7
    bool isDead() const { return dead; }
    bool isDashing() const { return dashTimer > 0; }

    PlayerData* data = nullptr;   // 借用（擁有者是 Game::progress）

    // ---- 執行期狀態 ----
    float aim = 0;          // 瞄準角度
    int facing = 1;
    int animFrame = 0;
    float animTime = 0;

    float attackTimer = 0;  // 距離下次可以攻擊的時間
    float attackAnim = 0;   // 攻擊動畫剩餘時間
    float comboWindow = 0;  // 連擊判定時間
    int combo = 0;

    float dashTimer = 0, dashCooldown = 0;
    int dashCharges = 1;
    int dashId = 0;         // 每次衝刺 +1（荊棘矩陣用來避免同一次衝刺重複傷害）
    float dashX = 1, dashY = 0;

    float parryTimer = 0, parryCooldown = 0;
    float skillCooldown = 0, echoCooldown = 0;
    float invuln = 0, aegisTimer = 0, slowTimer = 0, hurtFlash = 0;
    float rift = 0;         // 時間裂解充能 0~100
    float stepTimer = 0;
    float hazardTick = 0;
    bool dead = false;
    float deathTimer = 0;

private:
    void handleActions(World& w);
    void handleMovement(World& w, float dt);
    void handleHazards(World& w, float dt);
    void pickAnimation(float dt);
    int pendingAction = 0;  // 本影格開始的動作（給殘影記錄）
    float prevX = 0, prevY = 0;  // 上一幀位置（判斷走路動畫）
};
