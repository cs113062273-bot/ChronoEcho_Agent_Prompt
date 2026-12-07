# ART_DIRECTION — 美術方向

所有素材（下載的、自製的、之後用 ChatGPT 生成的）都要遵守這份規格，畫面才不會混雜不同畫風。
參考方向：像素風的俯視角動作 RPG（原企劃附的商業遊戲參考圖）。**只參考品質，不複製**任何角色、UI 或美術。

## 1. 視角與像素比例

| 項目 | 規格 |
|---|---|
| 視角 | 俯視 3/4 視角（top-down, slight 3/4）。牆壁會畫出「正面」與「頂蓋」 |
| 地圖格子 | 16 × 16 世界像素 |
| 角色大小 | 敵人 16 × 16（tileset）；主角與 NPC 約 21 世界像素高；Boss 約 56（守衛）、67（悖論）、80（Chronos）世界像素高。碰撞範圍不因圖片改變 |
| 生成圖的像素比例 | 生成圖縮成 32 px（主角/NPC）或 256 px 格子（Boss），**1 素材像素 = 2/3 世界像素 = 2 螢幕像素**（`cfg::SPRITE_SCALE`），像素大小整齊 |
| 放大倍率 | 世界畫面放大 **3 倍**（`cfg::PIXEL_SCALE`），nearest-neighbor 縮放，不做模糊 |
| 畫布 | 1280 × 720 固定畫布，等比例縮放到視窗，多的地方留黑邊 |
| 錨點 | 角色的 (x, y) 是**腳底中心**，圖片底邊對齊腳底；影子是腳底的半透明橢圓 |
| 排序 | 牆、高裝飾和所有角色依腳底 y 排序（Y-sort），角色可以走到柱子後面 |

## 2. 色盤（`src/Draw.h`）

| 名稱 | 色碼 | 用途 |
|---|---|---|
| `TIME` | `#78F4DF` | 時間能力：殘影、裂解、時間之門、UI 主色 |
| `HERO` | `#E9B76F` | 主角琥珀色外套、主角相關 UI |
| `ENEMY` | `#EF849C` | 敵人子彈、敵人攻擊預警 |
| `ANOMALY` | `#B49AEB` | 時間異常、Boss 護盾、減速效果 |
| `GOLD` | `#FFD27A` | 獎勵、選取中的選項、稀有度、成就 |
| `DANGER` | `#FF5A6A` | 危險、Boss 名稱、受傷 |

**辨識規則**：同一個畫面上，青色永遠代表「我方或時間」，粉紅與紅色永遠代表「敵人或危險」。
攻擊預警一律先出現半透明範圍，再逐漸填滿，然後才造成傷害。

## 3. 光源與陰影

- 主光源來自上方偏前方。角色腳下有影子，不畫投射長影。
- 燈柱、終端機、時間之門會畫加法混合（additive）的光暈。各章節的環境色不同（見下方）。
- 畫面四周加暗角（vignette），讓視線集中在中央。

## 4. 輪廓與材質

- 角色和敵人用 1 px 深色外框（接近黑的藍灰色，不用純黑）。
- 材質是平塗加 1 到 2 階明暗，不用抖色（dithering）雜訊。
- 金屬是冷灰藍，加上一條亮邊高光。

## 5. 動畫節奏（60 FPS 邏輯）

| 動作 | 影格數 | 每格時間 |
|---|---|---|
| 待機 | 4 | 約 0.15 s |
| 跑步 | 4 | 約 0.09 s |
| 攻擊 | 2 | 跟著武器的攻擊間隔 |
| 衝刺 | 1，加殘像 | — |
| 受傷 | 1，加白色閃爍 | — |

打擊感主要來自程式效果：hitstop、畫面震動、白閃、傷害數字、粒子、擊退。

### 5.1 格子圖（atlas）規則

所有生成的動畫都排成「一列 = 一個動作、一格 = 一張畫面」的正方形格子圖，程式用 `draw::cell(圖, 格子大小, 第幾格, 第幾列, x, 腳底y, 比例)` 畫出來。

| 檔案 | 格子 | 版面 |
|---|---|---|
| `sprites/hero.png` | 32 | 1 列 12 格（0–3 待機、4–7 跑、8–9 攻擊、10 衝刺、11 受傷） |
| `sprites/npcs.png` | 32 | 6 列（iris、kai、mina、researcher、worker、watcher）× 2 格 |
| `sprites/boss_*.png`（守衛、悖論、Chronos、熔爐守衛） | 256 | 8 列：IDLE、MOVE、WINDUP、ATTACK、DASH、CAST、HURT、DEATH（格數見 `src/BossFrames.h`） |
| `sprites/props.png` | 48 | 時間錨待機、時間錨啟動、古書待機，各 6 格 |
| `ui/relics.png` | 64 | 12 列（遺物 ID）× 6 格待機，第 0 格就是靜態圖示 |
| `fx/relic_vfx.png` | 96 | 12 列（遺物 ID）× 8 格特效（加法混合） |

腳底（浮空 Boss 是身體底部）固定在格子底邊往上 1–8 px，所以換動作時角色不會跳動。

### 5.2 Boss 動作對應（`Boss::pickAnim`，只影響畫面）

| 狀態 | 守衛 / 熔爐守衛（同樣的動作版面） | 悖論之眼 | Chronos |
|---|---|---|---|
| 沒有出招 | MOVE（走向玩家） | IDLE | IDLE |
| 蓄力 | 重擊之間、衝鋒預警 → WINDUP | 雷射預警 → WINDUP | 雷射預警、螺旋彈幕 → WINDUP |
| 出招 | 每次落拳 → ATTACK（0.3 秒） | 雷射、彈幕 → ATTACK | 雷射掃射 → ATTACK（時針突刺） |
| 衝鋒 | DASH（方向鎖定，留下同一格的殘像） | — | — |
| 範圍招式 | 衝擊波、熔岩雨、召喚 → CAST | 召喚分身 → CAST（0.9 秒） | 地面預警、衝擊波 → CAST（地面法陣） |
| 暈眩 / 破盾 / 換階段 | HURT | HURT | HURT |
| 死亡 | DEATH（交給特效系統播放 1.8 秒） | 受創格淡出 | 四格消散 |

### 5.3 遺物特效對應（只在遊戲原本就有的事件播放，不新增玩法）

| 遺物 | 觸發時機（程式位置） |
|---|---|
| Phantom Blade | 殘影揮劍時（`World::weaponAttack`） |
| Fractured Clock | 放時空震盪 Q，腳下時鐘法陣（`Player::handleInput`） |
| Golden Circuit | 完美格擋成功，六角護盾（`Player::takeDamage`） |
| Phase Engine | 衝刺開始，身後雙尾焰 |
| Bloodless Core | 低血量加傷生效時攻擊（最多 0.8 秒一次） |
| Resonance Crystal | 共鳴爆炸（`Enemy::takeHit`） |
| Chrono Magnet | 吸到碎片（最多 0.7 秒一次） |
| Thorn Matrix | 衝刺撞到敵人（`World::dashContact`） |
| Rewind Heart | 倒帶救命 |
| Overclock Coil | 放時空震盪 Q，電弧 |
| Echo Battery | 殘影會重播兩次時，在殘影身上播放充能脈衝（`World::summonEcho`） |
| Quantum Lens | 用脈衝槍射擊時，槍口出現瞄準掃描光（最多 0.3 秒一次） |

其他生成的動畫：存檔點播放時間錨待機循環，按 F 存檔時疊加一次啟動動畫；告示牌是會發光的古書。

## 6. UI 與字型

- 一般文字用 **Cubic 11** 像素字型（22、33、44 px，都關閉反鋸齒）。
- 標題和數字用 **Oxanium**。
- 面板是深藍半透明底、1 px 亮色邊框，四個角有短線裝飾（`draw::panel`）。
- 遊戲裡**所有玩家看得到的文字都是英文**。

## 7. 各章節色彩

| 章節 | 地圖 | 主色調 | 環境元素 |
|---|---|---|---|
| 0 The Last Sanctuary | hub | 溫暖金色燈光、灰藍地板 | 燈柱、存檔終端、時間之門、NPC |
| 1 The Silent City | ch1 | 青綠色，夜間 | 植物、雷射柵欄、壓力板、閘門 |
| 2 The Forbidden Lab | ch2 | 紫色 | 培養槽、雷射走廊、酸液池 |
| 3 The Molten Foundry | ch3 | 橘紅色 | 岩漿、火焰噴口、輸送帶、炸藥桶 |
| 4 The Time Core | core | 深藍星空 | 虛空、懸浮平台、金色時鐘紋章 |

## 8. 素材來源規則

- 暫時素材要在 [ASSET_MANIFEST.md](ASSET_MANIFEST.md) 標成 `PLACEHOLDER`，**不能**寫成已完成的最終美術。
- 生成圖的原圖放在 `assets_src/generated/`（照 ART ID 命名），執行 `python tools/process_generated.py` 產生 `assets/` 裡的檔案。
  `--preview` 會另外輸出逐格 contact sheet 到 `assets_src/preview/`，方便檢查有沒有裁到鄰格或對不齊。
- 熔爐守衛有獨立的熔岩造型（ART-13），版面和守衛完全相同，所以共用同一份動畫表（`BossFrames.h`）。
- 浮空 Boss 的身體底部放在格子底邊往上 72 px，下面留空間給地面法陣（`FLOAT_GAP`，要和 `Boss::footY` 一致）。
