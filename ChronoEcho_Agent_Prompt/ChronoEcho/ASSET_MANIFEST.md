# ASSET_MANIFEST — 素材清單與完成狀態

最後更新：2026-11-29。驗收方式是用 `ChronoEcho.exe --shots` 自動截圖（存到 `screenshots/`），再逐張人工看過；
動畫另外用 `python tools/process_generated.py --preview` 輸出的逐格 contact sheet（`assets_src/preview/`）檢查。

## 狀態代號

| 代號 | 意思 |
|---|---|
| `FINAL` | 合法授權的正式素材，已整合，並在實際遊戲畫面中確認過 |
| `INTEGRATED` | ChatGPT 生成的原創美術，已裁切整合進遊戲，截圖與逐格預覽確認過；**還沒有人實際遊玩驗收**，AI 美術也還沒經助教確認 |
| `PLACEHOLDER` | 暫時素材，可以玩，但**不是最終美術**，算未完成 |
| `MISSING` | 還沒有檔案，程式會用替代畫法 |

## 1. 圖片

### 1.1 原圖庫（`assets_src/generated/`，乾淨的素材來源）

所有遊戲用到的生成圖都照 ART ID 改名放在這裡，**原圖不修改**。遊戲讀的是 `assets/` 裡處理好的檔案，
由 `python tools/process_generated.py` 一次產生（可以重複執行，結果相同）。

| 原圖 | 內容 | 處理後 |
|---|---|---|
| `ART-00.png` | 主角設定圖（只當參考） | 不放進遊戲 |
| `ART-01.png` | 主角 12 格動作 | `sprites/hero.png` |
| `ART-02.png` | 主選單背景 | `ui/menu_bg.png` |
| `ART-03.png` | Logo | `ui/logo.png`（副標題由程式另外畫） |
| `ART-10.png` | The Warden 7 × 4 格動作表 | `sprites/boss_warden.png` |
| `ART-13.png` | The Forge Warden 7 × 4 格動作表（和 ART-10 同版面） | `sprites/boss_forge.png` |
| `ART-11.png` | The Paradox 動作表＋特效 | `sprites/boss_paradox.png` |
| `ART-11_cast.png` | The Paradox 召喚 4 格（補圖，依身體寬度縮放成和主圖一樣大） | `sprites/boss_paradox.png` 的 CAST 列 |
| `ART-12.png` | Chronos 動作表＋特效 | `sprites/boss_chronos.png` |
| `ART-20` ~ `ART-27.png` | 8 張立繪 | `portraits/*.png` |
| `ART-30` ~ `ART-36.png` | 7 張劇情 CG | `cg/*.png` |
| `ART-40_relic_00` ~ `_11.png` | 12 個遺物的完整動畫表 | `ui/relics.png`、`fx/relic_vfx.png` |
| `ART-40_relic_06_vfx.png` | Quantum Lens 的獨立特效（補圖） | `fx/relic_vfx.png` 第 6 列 |
| `ART-50.png` | 6 位 NPC，各 2 格待機 | `sprites/npcs.png` |
| `ART-60_save_anchor.png` | 額外素材：時間錨（待機＋啟動） | `sprites/props.png` 第 0、1 列（存檔點） |
| `ART-61_lore_book.png` | 額外素材：古書 | `sprites/props.png` 第 2 列（告示牌） |

沒有採用：`Bloodless Core Pixel Sprite Atlas.png`（Bloodless Core 改用更符合「暗紅結晶心臟」描述的
`Crystalline Heart Animation Atlas.png`）。舊的程序化主角與 NPC 備份在 `assets_src/placeholder/`。

### 1.2 遊戲讀取的檔案（`assets/`）

| 檔案 | 來源 | 規格 | 用在哪裡 | 狀態 | 驗收結果 |
|---|---|---|---|---|---|
| `sprites/tileset.png` | Thetra00（CC0） | 256 × 240，16 px 格子 | 地板、牆、機關、寶箱、8 種敵人、武器與道具圖示 | `FINAL` | 5 個章節截圖都正常 |
| `sprites/hero.png` | ART-01 | 384 × 32：12 格 32 px（0–3 待機、4–7 跑、8–9 攻擊、10 衝刺、11 受傷） | 主角、殘影、衝刺殘像、選單 | `INTEGRATED` | 走路、攻擊、翻轉、殘影染色截圖正常；畫成 2 螢幕像素 = 1 素材像素 |
| `sprites/npcs.png` | ART-50 | 64 × 192：6 列 × 2 格 32 px | 地圖上的 NPC | `INTEGRATED` | 庇護所截圖正常 |
| `sprites/boss_warden.png` | ART-10 | 1024 × 2048：8 列（動作）× 最多 4 格，每格 256 px | 守衛 | `INTEGRATED` | 移動、蓄力、落拳、衝鋒（含殘像）、衝擊波、暈眩、死亡 |
| `sprites/boss_forge.png` | ART-13 | 同上 | 熔爐守衛 | `INTEGRATED` | 第 3 章 Boss 戰截圖正常（獨立的熔岩造型） |
| `sprites/boss_paradox.png` | ART-11 | 同上 | 悖論之眼 | `INTEGRATED` | 待機、雷射蓄力/發射、召喚（地面法陣，ART-11_cast）、破盾受創；死亡沿用受創格再淡出 |
| `sprites/boss_chronos.png` | ART-12 | 同上 | Chronos | `INTEGRATED` | 待機、蓄力、時針突刺、地面法陣、受創、四格消散死亡 |
| `ui/relics.png` | ART-40 | 384 × 768：12 列 × 6 格 64 px（第 0 格 = 圖示） | 背包、商店、獎勵的遺物圖示（無限循環） | `INTEGRATED` | 商店截圖正常；12 個都有循環動畫 |
| `fx/relic_vfx.png` | ART-40 | 768 × 1152：12 列 × 8 格 96 px | 遺物觸發時的特效（見 ART_DIRECTION.md 對照表） | `INTEGRATED` | Fractured Clock、Overclock Coil、Quantum Lens、Phantom Blade 截圖確認；其他觸發點待實際遊玩確認 |
| `sprites/props.png` | ART-60、ART-61 | 288 × 144：3 列 × 6 格 48 px | 存檔點（時間錨）、告示牌（古書） | `INTEGRATED` | 庇護所與第 1 章截圖正常 |
| `fx/*.png`（12 張） | Kenney Particle Pack（CC0） | 64 或 128 px，白色加透明 | 粒子、光暈、斬擊、時鐘紋章 | `FINAL` | 加法混合沒有黑邊 |
| `ui/menu_bg.png` | ART-02 | 1920 × 1080 | 主選單、劇情背景 | `INTEGRATED` | 主選單截圖正常 |
| `ui/logo.png` | ART-03 | 1200 × 450，透明 | 主選單 Logo | `INTEGRATED` | 主選單截圖正常 |
| `portraits/*.png`（8 張） | ART-20 ~ 27 | 540 × 720，透明 | 對話立繪、HUD 頭像（只取臉部） | `INTEGRATED` | Iris 對話與 HUD 截圖正常 |
| `cg/*.png`（7 張） | ART-30 ~ 36 | 1920 × 1080 | 開場、章節、結局 | `INTEGRATED` | 開場與結局截圖正常 |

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
- `tests/tests.cpp` 會再檢查一次（468 項測試全部通過，其中也檢查所有格子圖的尺寸和格數）。
- 9 張都在自動巡覽中成功載入並截圖。

## 6. 未完成（需要你處理）

1. 實際遊玩一次，確認每個 Boss 動作、遺物特效的時機看起來自然（自動巡覽只拍到部分畫面）。之後才能把 `INTEGRATED` 改成 `FINAL`。
2. 音樂和音效需要人耳試聽（音量、循環）。
3. AI 生成美術是否符合課程規定，需要問助教。
