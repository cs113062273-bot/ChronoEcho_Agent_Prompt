# ASSET_CREDITS — 素材來源與授權

所有外部素材都是**免費、可修改、可在課程作業中提交**的授權（CC0 或 SIL OFL 1.1）。
授權逐一在官方頁面上核對過，核對日期是 **2026-11-28**。
授權原文放在 [assets_src/licenses/](assets_src/licenses/)。
遊戲執行時只讀 `assets/` 裡的檔案。Python 工具只在開發時用，遊戲不依賴它們。

> 沒有使用任何商業遊戲截圖或未授權圖片。`references/` 裡的參考圖只用來定美術方向，**沒有**放進遊戲。

## 1. 圖片

| 素材 | 作者 | 來源 URL | 授權 | 下載日期 | 修改方式 | 遊戲內路徑 |
|---|---|---|---|---|---|---|
| SciFi Dungeon Tileset（地板、牆、機關、寶箱、敵人、武器、道具圖示） | Thetra00 | https://thetra00.itch.io/scifi-dungeontileset-thretra00 | CC0 | 2026-11-28 | 沒有修改原圖。程式依座標裁切，部分以 tint 染色。原檔備份在 `assets_src/scifi_tileset_original.png` | `assets/sprites/tileset.png` |
| Particle Pack（光暈、環、斬擊、火花、星星、煙、符文等 12 張） | Kenney | https://kenney.nl/assets/particle-pack | CC0 | 2026-11-28 | `tools/prepare_assets.py` 以 LANCZOS 縮成 64 或 128 px，並改成有意義的檔名 | `assets/fx/*.png` |
| 主角、NPC、3 隻 Boss 的動畫、12 個遺物（圖示＋特效）、時間錨、古書、8 張立繪、7 張劇情 CG、主選單背景、Logo | 本專案使用者用 ChatGPT 生成（Prompt 見 ASSET_REQUESTS.md；模型版本：請填寫） | — | 本專案原創（AI 生成，是否允許需問助教） | 2026-11-28 ~ 2026-11-29 | 原圖不修改，存在 `assets_src/generated/`。`tools/process_generated.py` 去除半透明背景、裁出每一格、等比例縮小、對齊腳底後排成格子圖；插畫只做縮放 | `assets/sprites/`、`assets/ui/`、`assets/fx/relic_vfx.png`、`assets/portraits/`、`assets/cg/` |

> 舊的程序化主角與 NPC（`tools/make_characters.py` 產生）已不再使用，備份在 `assets_src/placeholder/`。

## 2. 音樂（全部經 ffmpeg `loudnorm` 標準化音量，轉成 44.1kHz OGG）

| 遊戲內檔名 | 原曲 | 作者 | 來源 URL | 授權 |
|---|---|---|---|---|
| `music/hub.ogg` | ObservingTheStar | yd | https://opengameart.org/content/another-space-background-track | CC0 |
| `music/city.ogg` | OutThere | yd | https://opengameart.org/content/space-music-out-there | CC0 |
| `music/lab.ogg` | MyVeryOwnDeadShip | yd | https://opengameart.org/content/background-space-track | CC0 |
| `music/factory.ogg` | Factory | yd | https://opengameart.org/content/factory-ambiance | CC0 |
| `music/core.ogg` | GalacticTemple | yd | https://opengameart.org/content/galactic-temple | CC0 |
| `music/final_boss.ogg` | Pressure | yd | https://opengameart.org/content/pressure | CC0 |
| `music/menu.ogg` | title | SRG774 | https://opengameart.org/content/dark-sci-fi-audio-pack | CC0 |
| `music/boss.ogg` | urgent | SRG774 | 同上 | CC0 |
| `music/ending.ogg` | sector | SRG774 | 同上 | CC0 |
| `music/victory.ogg` | victory | SRG774 | 同上 | CC0 |
| `music/gameover.ogg` | pulse | SRG774 | 同上 | CC0 |

下載日期都是 2026-11-28。

## 3. 音效（30 個，改名後放在 `assets/audio/sfx/`）

| 素材包 | 作者 | 來源 URL | 授權 | 用到的檔案（原檔名 → 遊戲內名稱） |
|---|---|---|---|---|
| Sci-fi Sounds | Kenney | https://kenney.nl/assets/sci-fi-sounds | CC0 | forceField_000 → swing、forceField_001 → teleport、forceField_002 → dash、forceField_003 → echo、forceField_004 → rift、laserRetro_000 → shoot、laserSmall_002 → enemy_shoot、laserLarge_001 → laser、laserLarge_003 → shockwave、explosionCrunch_000 → explode、lowFrequency_explosion_000 → boom、doorOpen_001 → door |
| Impact Sounds | Kenney | https://kenney.nl/assets/impact-sounds | CC0 | impactPunch_medium_000 → hit、impactPlate_heavy_001 → hit_heavy、impactMetal_heavy_002 → shield、impactBell_heavy_000 → parry、impactSoft_heavy_001 → hurt、footstep_concrete_001 → step |
| Interface Sounds | Kenney | https://kenney.nl/assets/interface-sounds | CC0 | drop_002 → shard、maximize_003 → heal、maximize_008 → levelup、select_002 → select、confirmation_002 → confirm、confirmation_004 → buy、back_002 → back、error_004 → error、switch_003 → plate、question_002 → quest、click_002 → blip、open_002 → chest |

音效除了改檔名以外沒有修改。下載日期都是 2026-11-28。

## 4. 字型

| 字型 | 作者 | 來源 | 授權 | 用途 |
|---|---|---|---|---|
| Cubic 11（俐方體11號） | ACh-K | https://github.com/ACh-K/Cubic-11 | SIL OFL 1.1 | 介面、對話等一般文字（像素字型） |
| Oxanium | The Oxanium Project Authors（sevmeyer） | https://github.com/sevmeyer/oxanium | SIL OFL 1.1 | 標題、Logo 與數字 |

## 5. 自製工具（不屬於遊戲執行檔）

| 檔案 | 用途 |
|---|---|
| `tools/prepare_assets.py` | 複製、改名、縮放粒子貼圖，並標準化配樂音量 |
| `tools/make_characters.py` | 產生舊的暫時主角與 NPC（已不使用，保留作紀錄） |
| `tools/process_generated.py` | 把 ChatGPT 原圖裁切、對齊、排成遊戲用的格子圖 |
| `tools/make_maps.py` | 產生 9 張文字地圖，並用 BFS 驗證每張都能走到出口 |

## 6. AI 生成素材的紀錄

- 生成工具：ChatGPT（由使用者操作；對話紀錄請自行保留，作為來源證明）。
- 生成日期：2026-11-28 ~ 2026-11-29（依原圖檔案日期）。
- Prompt：ASSET_REQUESTS.md（每張圖都有 ID），部分圖是使用者在生成過程中保留的額外版本（ART-60、ART-61）。
- 後製：`python tools/process_generated.py`（見檔案開頭說明），可重複執行。

> AI 生成美術是否符合課程規定，**還在等助教確認**，不能當成已核准。
