# ASSET_MANIFEST — 素材清單與完成狀態

最後更新：2026-11-28。驗收方式是用 `ChronoEcho.exe --shots` 自動截圖（存到 `screenshots/`），再逐張人工看過。

## 狀態代號

| 代號 | 意思 |
|---|---|
| `FINAL` | 合法授權的正式素材，已整合，並在實際遊戲畫面中確認過 |
| `PLACEHOLDER` | 暫時素材，可以玩，但**不是最終美術**，算未完成 |
| `MISSING` | 還沒有檔案，程式會用替代畫法；生成需求寫在 ASSET_REQUESTS.md |

## 1. 圖片

| 檔案 | 來源 | 尺寸／規格 | 用在哪裡 | 狀態 | 驗收結果 |
|---|---|---|---|---|---|
| `assets/sprites/tileset.png` | Thetra00（CC0） | 256 × 240，16 px 格子 | 地板、牆、機關、寶箱、裝飾、8 種敵人、武器與道具圖示 | `FINAL` | 5 個章節截圖都正常；敵人和主角放大倍率一致 |
| `assets/sprites/hero.png` | 原創，`make_characters.py` 程序化繪製 | 192 × 16：12 格 16 × 16（0–3 待機、4–7 跑、8–9 攻擊、10 衝刺、11 受傷） | 主角、殘影、選單、HUD 頭像 | `PLACEHOLDER` | 動畫、翻轉、腳底對齊都正常；細節不足，等 ART-01 |
| `assets/sprites/npcs.png` | 原創，程序化繪製 | 32 × 96：6 列 × 2 格 | 地圖上的 NPC、暫時立繪 | `PLACEHOLDER` | 正常顯示；等 ART-50 |
| Boss 外觀（從 tileset 裁切後放大） | Thetra00（CC0） | 守衛：16 px 放大 3 倍；悖論：32 px 放大 2 倍；Chronos：32 px 放大 2.5 倍，加金色光 | `Boss::draw` | `PLACEHOLDER` | 看得出是 Boss，但放大後很粗糙；等 ART-10/11/12 |
| `assets/sprites/boss_warden.png` 等 3 張 | — | 64 × 64 / 64 × 64 / 96 × 96 | 放進去就會自動取代上一列 | `MISSING` | — |
| `assets/fx/*.png`（12 張） | Kenney Particle Pack（CC0） | 64 或 128 px，白色加透明 | 粒子、光暈、斬擊、殘影光、時鐘紋章 | `FINAL` | 戰鬥截圖中光效正常，加法混合沒有黑邊 |
| `assets/ui/menu_bg.png` | — | 1920 × 1080 | 主選單、劇情的背景 | `MISSING` | 目前用程式畫的城市剪影加時間核心（已確認可用） |
| `assets/ui/logo.png` | — | 1600 × 600，透明 | 主選單 Logo | `MISSING` | 目前用 Oxanium 字型的文字 Logo |
| `assets/ui/relics.png` | — | 384 × 32（12 × 32 px） | 遺物圖示 | `MISSING` | 目前是程序化圖示（圓形底加粒子貼圖，依稀有度上色） |
| `assets/portraits/*.png`（8 張） | — | 半身像，透明，約 540 × 720 | 對話立繪、HUD 頭像 | `MISSING` | 目前把像素小人放大當立繪（已確認可用） |
| `assets/cg/*.png`（7 張） | — | 1920 × 1080 | 開場、世界地圖、結局 | `MISSING` | 目前用程式背景 |

## 2. 字型

| 檔案 | 來源 | 用途 | 狀態 | 驗收結果 |
|---|---|---|---|---|
| `assets/fonts/Cubic_11.ttf` | ACh-K（OFL 1.1） | 一般文字，22/33/44 px，單色點陣 | `FINAL` | 英文字清楚，沒有缺字 |
| `assets/fonts/Oxanium.ttf` | Oxanium Project（OFL 1.1） | 標題、數字 | `FINAL` | 正常 |

## 3. 音樂（11 首，OGG 44.1kHz，loudnorm −18 LUFS）

| 檔案 | 原曲（作者） | 用在 | 狀態 |
|---|---|---|---|
| `menu.ogg` | title（SRG774） | 主選單 | `FINAL` |
| `hub.ogg` | ObservingTheStar（yd） | 庇護所 | `FINAL` |
| `city.ogg` | OutThere（yd） | 第 1 章 | `FINAL` |
| `lab.ogg` | MyVeryOwnDeadShip（yd） | 第 2 章 | `FINAL` |
| `factory.ogg` | Factory（yd） | 第 3 章 | `FINAL` |
| `core.ogg` | GalacticTemple（yd） | 第 4 章 | `FINAL` |
| `boss.ogg` | urgent（SRG774） | 第 1–3 章 Boss | `FINAL` |
| `final_boss.ogg` | Pressure（yd） | Chronos | `FINAL` |
| `ending.ogg` | sector（SRG774） | 劇情、結局 | `FINAL` |
| `victory.ogg` | victory（SRG774） | Boss Rush 結算 | `FINAL` |
| `gameover.ogg` | pulse（SRG774） | 死亡畫面 | `FINAL` |

> 音樂已確認可以載入並播放（遊戲有呼叫 `playMusic`、沒有錯誤訊息）。
> 但自動截圖巡覽時是靜音的，**音量平衡、循環接縫還沒有人耳實際試聽**，列為待驗證。

## 4. 音效（30 個，Kenney CC0）

`assets/audio/sfx/`：
- 戰鬥：hit、hit_heavy、shield、swing、shoot、enemy_shoot、laser、dash、echo、explode、boom、parry、hurt、step、rift、shockwave、teleport
- 介面：shard、heal、select、confirm、back、error、door、plate、levelup、quest、blip、chest、buy

狀態是 `FINAL`（授權與整合完成），但**還沒有人耳實際試聽**，列為待驗證。

## 5. 地圖（9 張，`tools/make_maps.py` 產生）

`hub`、`ch1`、`ch1_boss`、`ch2`、`ch2_boss`、`ch3`、`ch3_boss`、`core`、`core_boss`

- 產生時用 BFS 檢查：每張圖從出生點都能走到所有出口、NPC、寶箱和敵人。
- `tests/tests.cpp` 會再檢查一次（332 項測試全部通過）。
- 9 張都在自動巡覽中成功載入並截圖。

## 6. 未完成（需要你處理）

1. 共 35 張生成圖片（ASSET_REQUESTS.md 批次 A–F），全部是 `NEEDS_GENERATION`。
2. 音樂和音效需要人耳試聽（音量、循環）。
3. AI 生成美術是否符合課程規定，需要問助教。
