#pragma once
// ============================================================
//  全域常數：Demo 時最常被要求修改的數值都集中在這裡
// ============================================================

namespace cfg {

// ---- 畫面 ----
constexpr int SCREEN_W = 1280;
constexpr int SCREEN_H = 720;
constexpr int PIXEL_SCALE = 3;                 // 世界像素 → 螢幕像素的放大倍率
constexpr float VIEW_W = SCREEN_W / (float)PIXEL_SCALE;  // 鏡頭可視寬度（世界像素）
constexpr float VIEW_H = SCREEN_H / (float)PIXEL_SCALE;
constexpr int TILE = 16;                       // 一格地圖 = 16 世界像素

// ---- 角色圖片（格子大小由 tools/process_generated.py 決定）----
// 1 個素材像素畫成 2/3 世界像素 = 剛好 2 個螢幕像素，像素才會整齊
constexpr float SPRITE_SCALE = 2.0f / 3.0f;
constexpr int CHAR_CELL = 32;                  // 主角、NPC：每格 32 x 32
constexpr int BOSS_CELL = 256;                 // Boss：每格 256 x 256
constexpr int PROP_CELL = 48;                  // 存檔點、告示牌：每格 48 x 48

// ---- 時間 ----
constexpr double FPS = 60.0;                   // 固定每秒 60 次邏輯更新
constexpr float DT = 1.0f / 60.0f;

// ---- 時間殘影 ----
constexpr int ECHO_SECONDS = 5;                // 殘影記錄最近幾秒（改成 7 就是 7 秒）
constexpr int ECHO_FRAMES = ECHO_SECONDS * 60; // 記錄的影格數（60 FPS）
constexpr int ECHO_MIN_FRAMES = 60;            // 至少記錄 1 秒才能召喚
constexpr float ECHO_ENERGY_COST = 25.0f;
constexpr float ECHO_COOLDOWN = 6.0f;
constexpr float ECHO_DAMAGE_RATIO = 0.5f;      // 殘影傷害 = 本體的 50%

// ---- 主角動作 ----
constexpr float DASH_SPEED = 260.0f;
constexpr float DASH_TIME = 0.16f;
constexpr float DASH_COOLDOWN = 0.55f;
constexpr float PARRY_WINDOW = 0.20f;          // 完美格擋判定時間
constexpr float PARRY_COOLDOWN = 0.50f;
constexpr float SHOCKWAVE_COST = 30.0f;
constexpr float SHOCKWAVE_COOLDOWN = 4.0f;
constexpr float SHOCKWAVE_RADIUS = 44.0f;
constexpr float RIFT_DURATION = 5.0f;          // 時間裂解持續秒數
constexpr float RIFT_SLOW = 0.3f;              // 裂解中敵人速度倍率
constexpr float INVULN_AFTER_HIT = 0.8f;

// ---- Boss 難度（想調難易度只要改這四個數字）----
constexpr float BOSS_HP_MUL = 0.75f;           // Boss 血量倍率（原本的 75%，戰鬥時間變短）
constexpr float BOSS_DAMAGE_TAKEN = 0.7f;      // Boss 戰中主角受到的傷害倍率
constexpr float BOSS_BREAK_DAMAGE = 2.0f;      // Boss 暈眩 / 破盾時，主角打出的傷害倍率
constexpr float BOSS_STAGGER_TIME = 2.5f;      // Boss 衝鋒撞牆後暈眩幾秒（反擊時間）

// ---- 存檔 ----
constexpr const char* SAVE_FILE = "save.txt";
constexpr const char* SETTINGS_FILE = "settings.txt";

}  // namespace cfg
