#pragma once
// ============================================================
//  Boss 動畫表（純資料，不依賴 Allegro，所以單元測試也能檢查）
//  boss_*.png 是 256 x 256 的格子圖：一列 = 一個動畫，一格 = 一張畫面。
//  格數由 tools/process_generated.py 產生時印出來，改圖時兩邊要一起改。
// ============================================================

// 動畫列的順序（和 tools/process_generated.py 的 ANIMS 一樣）
enum BossAnim { BA_IDLE, BA_MOVE, BA_WINDUP, BA_ATTACK, BA_DASH, BA_CAST, BA_HURT, BA_DEATH, BA_COUNT };

constexpr int BOSS_ATLAS_COUNT = 4;   // 0 守衛、1 悖論之眼、2 時間主宰、3 熔爐守衛

// 每隻 Boss 每一列有幾格
constexpr int BOSS_FRAMES[BOSS_ATLAS_COUNT][BA_COUNT] = {
    // IDLE MOVE WINDUP ATTACK DASH CAST HURT DEATH
    {4, 4, 3, 2, 3, 3, 4, 4},   // 守衛
    {4, 4, 2, 1, 4, 4, 3, 3},   // 悖論之眼
    {4, 4, 4, 1, 4, 1, 1, 4},   // 時間主宰
    {4, 4, 3, 2, 3, 3, 4, 4},   // 熔爐守衛（和守衛同樣的版面）
};

constexpr float BOSS_ANIM_FPS[BA_COUNT] = {6, 8, 6, 10, 12, 8, 6, 5};                          // 每秒幾格
constexpr bool BOSS_ANIM_LOOP[BA_COUNT] = {true, true, false, false, true, true, true, false};  // 是否循環

// 動畫播放 t 秒時是第幾格：循環的動畫從頭再來，不循環的停在最後一格
inline int bossFrame(int atlas, int anim, float t) {
    int count = BOSS_FRAMES[atlas][anim];
    int f = t > 0 ? (int)(t * BOSS_ANIM_FPS[anim]) : 0;
    return BOSS_ANIM_LOOP[anim] ? f % count : (f < count - 1 ? f : count - 1);
}
