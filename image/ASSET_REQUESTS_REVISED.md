# ASSET_REQUESTS — CHRONO ECHO 正式素材與動畫整合規格（修訂版）

ChatGPT 負責原創美術；Claude Code 負責素材辨識、裁切、去背、逐格校正、動畫 atlas 打包、C++ 播放與實機驗收。素材品質與遊戲內動態表現優先於原始輸出的固定尺寸。以下保留原有 A–F 批次及角色設定，修訂 Boss 動畫與後製規格。

## 給 Claude Code 的強制執行指令（先讀）

先讀 `PROMPT.md`、本文件、`ART_DIRECTION.md`、`ASSET_MANIFEST.md` 和目前程式碼。維持原有遊戲機制、C++17 / Allegro 5 與易理解的 OOP 架構，優先提升戰鬥動畫及遊戲質感，不得為了方便載入而把可用多格動畫降成單張靜態圖。原有設計中與本次動畫修訂衝突的部分，以本節為準；其他課程限制、功能及美術目標不變。

- 已採用的 ART-00 主角造型、ART-01 主角動作、ART-02 背景、ART-03 時鐘圖案 Logo 必須保留；不用為了硬性排版或像素尺寸重生高品質圖片。Logo 副標題可用 Allegro 額外繪製。
- 先檢查 `assets_src/generated/` 的實際檔案。原始檔使用 `ART-XX.png`（保留原 ID，不按張數重新編號）；兼容舊的 `ART-XX_描述.png`。ART-40 多個圖示使用 `ART-40_relic_00.png` 至 `ART-40_relic_11.png`。同一 ID 的設定圖與動畫表分別用 `ART-XX.png` 和 `ART-XX_sheet.png`，有多批時加 `_idle`、`_attack` 等明確後綴。不覆蓋原圖，若有多版本，先依品質和造型一致性選用並記錄。
- 保留生成的大圖，不要求 ChatGPT 精確輸出像素格。先逐張檢視角色和特效，依實際圖像建立每格裁切矩形及錨點；不規則表用人工指定 ROI 或可靠的 alpha/連通區輔助辨識，碎片、圍巾等分離部件不可被誤當獨立角色。不可將整張 Sprite Sheet 直接縮成一格，也不可讓鄰格或特效污染角色 frame。檢查 alpha 是否真透明、半透明邊緣、背景殘留、比例、腳底/浮空中心對齊，輸出 contact sheet 和循環預覽供驗收。
- 遊戲內角色與 VFX 分層：長雷射、地面圈、衝擊波、彈幕維持程式繪製，若採用 AI 特效則獨立裁切並與現有攻擊判定同步；不要把固定方向的長雷射烘焙進會翻轉的 Boss 身體格。特效可作為參考而不強迫全部採用。不得改變命中盒、物理速度、原有招式或傷害只為配合圖片。
- `Boss.cpp` / `Boss.h`：用現有 `pattern`、`step`、`actionTimer`、`laserWarn`、`laserOn`、`stun`、`vulnerable`、`phase` 及移動量選擇動畫，必要時增加小型視覺狀態與事件計時器，避免每次 update 重啟動畫。待機/移動循環；蓄力、出招、受擊、破盾、死亡以一次播放及適當保持/恢復處理。狀態切換與 hitstop、時間減速、暫停規則一致，傷害判定仍以現有遊戲邏輯為準。鎖定衝鋒方向避免外觀來回跳動。
- Warden 的 `pattern 0` 重擊應對應蓄力與落拳時刻（注意 `strikeCircle` 是延遲傷害且連發可能重疊，不假定每個 `step` 都是實際命中）；`pattern 1` 對應預警、衝鋒、撞牆暈眩；`pattern 2` 對應衝擊波。Forge 額外對應熔岩與召喚。Paradox 的雷射蓄力與發射使用 `laserWarn` / `laserOn`，其他 pattern 對應彈幕、召喚與扇形彈；破盾時使用受創/暈眩外觀。Chronos 對應螺旋彈幕、地面預警、旋轉雷射、衝擊波、三階段轉換及時間回放。既有旋轉/浮動光效保留。
- `World.cpp` / `PlayScene.cpp`：目前死亡立即不繪製 Boss。若實作死亡動畫，保留純視覺的短期死亡物件/狀態，立即停止戰鬥與碰撞；確保獎勵、旗標、存檔、Boss Rush 切換、Chronos 對話及結局只觸發一次，死亡動畫能在面板或轉場前完成，不可造成重複發獎或卡關。`Effects.cpp` 目前的 afterimage 固定讀 hero，須讓 Warden 衝鋒殘影引用正確的 Boss 素材/影格，保留主角殘影原本效果。
- `Assets.cpp`、`tools/process_generated.py`：新增 Boss atlas 及每格尺寸/clip 資料載入，原單張圖片與 tileset 僅做回退，支援缺少部分動作的情形但要明確記錄。簡單固定大小的 atlas 加小型 clip 表即可，不引入 ECS、骨架引擎、複雜資源系統。主角 `Player.cpp`、`Echo.cpp`、HUD、選單及殘像若調整圖片解析度，須統一來源 frame 尺寸、錨點與顯示尺寸，不硬編碼混用 16px 與高解析格。
- 主角/敵人/NPC 不應為了原先低解析度規格而犧牲辨識度；維持原有世界尺寸與碰撞，先比較 16/32/48px 主角、64/96/128px Boss 的實際畫面，選擇像素一致、清楚、動畫連續的來源格。只改顯示/素材解析度，不因此重寫地圖。一般敵人及 NPC 優先利用已合法取得的動畫；若需要補素材，新增獨立需求，不捏造已取得素材。
- 驗收：以真實 gameplay 逐個驗證每個 animation clip、攻擊同步、左右朝向、受擊、破盾、死亡、四場 Boss 及正常流程；截圖之外擷取短影片或逐格預覽。補上 atlas 格數/越界、狀態切換、死亡一次性事件的可重現檢查。更新 `ART_DIRECTION.md`、`ASSET_MANIFEST.md`、`ASSET_CREDITS.md`、`DEMO_GUIDE.md`、`ARCHITECTURE_OWNERSHIP_MAP.md`、`PROJECT_CHECKLIST.md`。未實測不得標為 VERIFIED。AI 使用紀錄與學生本人預測不得代填。確認課程允許 AI 美術。

## 使用流程（照順序做）

1. 使用已選定的 ART-00 設定圖與現有正式風格圖片作為參考，先完成批次 A，再 B → C → D → E → F。
2. 已生成圖片優先重用，不必重生。Boss 的現有單張可作造型參考；完整多格原始圖應一起交給 Claude。保留來源圖以及所有可用影格。
3. 將 PNG 放在 `assets_src/generated/`，依 ART ID 命名。原始素材格子可有合理誤差，Claude 必須實際裁切及校正，而非要求使用者手動處理。
4. Claude 更新並執行 `python tools/process_generated.py`，先依每張圖的格式裁切、確認透明、等比例縮放及打包，再更新 C++ atlas 播放介面並建置。
5. 實際遊玩與逐格/短影片驗收後再將狀態標為 `VERIFIED`。既有素材可先使用；缺少動畫列為待補，而非退回全程靜態圖。

狀態說明：
- `NEEDS_GENERATION`：還沒生成
- `RECEIVED`：已收到圖
- `PROCESSING`：後製中
- `INTEGRATED`：已放進遊戲
- `VERIFIED`：已在遊戲畫面中檢查通過

> AI 生成美術是否符合課程規定，**還沒有經過助教確認**。生成前建議先問助教，並保留每次生成的對話紀錄。

---

## 0. 共同風格說明（每個批次的對話開頭都先貼這段）

```text
You are helping me create original art for "CHRONO ECHO", a top-down 2D pixel-art action RPG
made in C++/Allegro 5 for a university course. Keep EVERYTHING consistent with this style guide:

WORLD: A city frozen inside a shattered hour. Time Cores have broken; the world is full of
time anomalies, abandoned sci-fi streets, labs, a molten foundry and a starry "Time Core".
Mood: melancholic, quiet, hopeful. Original IP — do NOT imitate any existing game's
characters, logos or UI.

CAMERA: top-down with a slight 3/4 tilt (we see the top of heads and the front of bodies).

PIXEL ART RULES (for sprites): crisp hard-edged pixel art, no anti-aliasing, no blur,
no gradients inside pixels, 1-pixel dark blue-grey outline (#141a24, not pure black),
flat shading with 1-2 tone steps, light source from the top-front. Transparent background.

PALETTE ANCHORS:
- Time / ally magic: teal #78F4DF
- Hero coat: amber #E9B76F
- Enemies / danger: pink-red #EF849C and #FF5A6A
- Anomaly / shields: lavender #B49AEB
- Rewards / highlights: gold #FFD27A
- Environment: deep navy and blue-grey #0B1821, #1C2A33

SPRITE SHEETS: prioritize consistent character identity, real changes in pose, clean
separation between frames, stable proportions and a common anchor. Use a transparent
canvas and ample clear gutters. Exact raw output resolution is flexible; a coding agent
will crop individual frames and repack them into a regular atlas. Keep long-range VFX
separate from the body.

ILLUSTRATIONS (portraits, menu background, CG) may be high-resolution painterly
digital art, but must use the same palette, characters and mood.
```

---

## 批次 A：全局素材（優先級 P0）

### ART-00　主角設定圖（只當參考，不放進遊戲）

| 欄位 | 內容 |
|---|---|
| 優先級 | P0（**第一個做**） |
| 用途 | 之後所有主角圖的參考，確保造型一致 |
| 參考圖 | `assets_src/hero_preview_x8.png`（目前的暫時主角，請上傳給 ChatGPT） |
| 輸出 | 1 張，1536 × 1024，背景可以是純色 |
| 暫存路徑 | `assets_src/generated/ART-00_hero_concept.png` |
| 最終路徑 | 不放進遊戲 |
| 狀態 | `NEEDS_GENERATION` |

```text
Character design sheet for the hero of CHRONO ECHO, called "the Time Mender".
Use the attached tiny pixel sprite as the base design and keep its identity:
a small hooded figure, amber/orange long coat (#E9B76F), dark blue-grey hood,
a glowing teal visor over the eyes (#78F4DF), a teal scarf trailing behind,
dark boots, carries a short energy saber that glows magenta-pink.
Gender-neutral, young, determined, slightly mysterious.
Show: front view, side view (facing right), back view, and a 3/4 top-down view,
plus a close-up of the face/visor and the saber. Clean flat colors, consistent proportions
(about 2.5 heads tall, chibi-like). Plain light grey background, labels in English.
1536x1024 image.
```

### ART-01　主角 Sprite Sheet（12 格）

| 欄位 | 內容 |
|---|---|
| 優先級 | P0 |
| 用途 | 遊戲中的主角，對應 `Player::draw`、殘影 `Echo::draw`、選單、HUD |
| 參考圖 | ART-00 設定圖、`assets_src/hero_preview_x8.png` |
| 輸出 | 1 張橫條：12 格，每格 128 × 128（= 16 × 16 像素放大 8 倍），總共 1536 × 128，透明背景 |
| 格子順序 | 0–3 待機（呼吸）、4–7 跑步、8–9 揮劍、10 衝刺、11 受傷 |
| 方向 | 全部**面向右**（朝左時程式會水平翻轉） |
| 錨點 | 每格腳底中心在格子底邊往上 1 像素（16 px 版本），所有格子的腳底高度要一樣 |
| 武器 | **不要畫武器**（程式會另外畫旋轉的武器） |
| 播放速度 | 待機每格 0.15 秒；跑步每格 0.09 秒 |
| 暫存路徑 | `assets_src/generated/ART-01_hero_sheet.png` |
| 後製 | 先依實際圖裁切 12 個角色、保留統一腳底錨點與比例，再逐格 nearest-neighbor 輸出；原介面為 192 × 16，若選較高來源解析度則同步調整所有讀取者，維持世界尺寸。色數依畫面品質決定 |
| 最終路徑 | `assets/sprites/hero.png`（原 16px 介面可沿用；更高來源格尺寸需同步更新程式） |
| 驗收 | 遊戲中走路沒有抖動、腳底對齊影子、翻轉後看起來正常、殘影的青色染色清楚 |
| 狀態 | `NEEDS_GENERATION` |

```text
Pixel-art sprite sheet of the Time Mender (use the attached character sheet; identical design and colors).
Preferred layout: ONE horizontal row of 12 evenly spaced frames with transparent background,
no grid lines, no labels. Use an adequately detailed pixel-art sprite, keep each frame
fully separate with clear gutters; raw aspect ratio can differ if needed for clean cropping.
All frames face RIGHT, top-down 3/4 view, feet at the same baseline near the bottom of every cell,
character centered horizontally in each cell. Do NOT draw any weapon in the hands.
Frames, left to right:
1-4: idle breathing loop (tiny up/down bob, scarf moving slightly)
5-8: run cycle (legs alternate, scarf flowing back)
9-10: sword swing pose (arm forward, then follow-through), hand empty
11: dash (leaning forward, body stretched, scarf streaming)
12: hurt (recoiling backward, eyes/visor flicker)
Crisp pixel art, dark outline #141a24, consistent limited palette, no anti-aliasing.
```

### ART-02　主選單背景

| 欄位 | 內容 |
|---|---|
| 優先級 | P0 |
| 用途 | 主選單、劇情、結局沒有 CG 時的背景（`drawBackdrop`） |
| 輸出 | 1 張，1920 × 1080，不透明 |
| 構圖 | 左上 40% 保持暗、乾淨（之後會放 Logo）；右半邊中間偏下保持乾淨（選單文字）；左下角有一小塊屋頂平台（主角的像素圖會站在那裡） |
| 暫存路徑 | `assets_src/generated/ART-02_menu_bg.png` |
| 最終路徑 | `assets/ui/menu_bg.png` |
| 驗收 | 文字清楚好讀，畫面不會太亮，緩慢平移時邊緣不露黑 |
| 狀態 | `NEEDS_GENERATION` |

```text
Wide key art background for the title screen of CHRONO ECHO, 1920x1080, painterly digital art
with subtle pixel-art texture. A silent futuristic city at night frozen in time: skyscraper
silhouettes, broken neon signs, floating debris suspended in mid-air, and in the sky a huge
fractured glowing clock-like "Time Core" made of teal light (#78F4DF) with golden cracks (#FFD27A).
Deep navy palette (#05080F to #123038), teal and gold highlights only.
Composition: keep the upper-left 40% dark and uncluttered (a logo will be placed there),
keep the right-center area calm (menu text goes there), a small flat rooftop ledge in the
lower-left corner (a tiny character will stand there). No characters, no text, no logo.
Melancholic but hopeful mood.
```

### ART-03　遊戲 Logo

| 欄位 | 內容 |
|---|---|
| 優先級 | P1 |
| 用途 | 主選單左上角（程式會縮放到 560 px 寬） |
| 輸出 | 1 張，1600 × 600，**透明背景** |
| 暫存路徑 | `assets_src/generated/ART-03_logo.png` |
| 最終路徑 | `assets/ui/logo.png` |
| 驗收 | 縮小到 560 px 寬仍然清楚；邊緣沒有白邊 |
| 狀態 | `NEEDS_GENERATION` |

```text
Game logo text "CHRONO ECHO" on a fully transparent background, 1600x600.
Use the approved ART-03 emblem as the primary reference: a distinctive fractured clock,
angular readable CHRONO ECHO lettering, teal time energy and dark futuristic skyline
details integrated into the transparent emblem. Preserve the accepted single-line design.
Subtitle ECHOES OF A SHATTERED HOUR is optional in the artwork and can be drawn separately
in-game. Prioritize visual identity and readability at 560px width over rigid line layout.
```

---

## 批次 B：Boss 完整動態素材（優先級 P0）

**取消原本「單張待機圖」的限制。** 三張完整動畫表各自以原有 ART-10 / 11 / 12 為 ID；若已有單張正式造型，保留為參考。同一套動畫可由一張大圖或多張動作表提供。圖像生成時優先確保角色完整、姿勢明確與一致性，不限制原始圖必須為 512 × 512。

共同規格：
- 主體面向右，top-down 3/4；待機、移動、攻擊等使用同樣的角色大小、視角與光源。浮空 Boss 可使用朝右前方的對稱構圖。保持真正透明背景、影格間透明留白，不畫文字或格線。
- 目標 runtime 以 64/96px 或更適合實際畫面的單格解析度，依原定 56 / 80 世界像素高度繪製；碰撞、腳底/浮空中心固定。圖像尺寸不是遊戲物理尺寸。
- 下列影格數是動畫目標，現有優質圖片可先用可靠的子集；如缺動作，以同一造型補圖。禁止透過整張縮放、重複完全相同 frame 或僅平移整張圖片冒充動作動畫。每格先手動/程式裁切再打包；若 AI 難以一次生成所有格，分批生成。
- 長雷射、地面預警、環形彈幕、護盾應獨立由程式渲染。可選用另列特效圖，但不得與主體 atlas 混在同格。既有光暈、浮空、hitstop、受擊閃白等效果繼續保留。
- 熔爐守衛先沿用一致的 Warden 動畫結構，優先製作火焰、熔岩色和裝甲局部差異，而非只把整隻角色變橘色；若可取得獨立美術，新增 `ART-13.png` 作為可選素材，禁止因此阻塞其他交付。

### ART-10 — The Warden（第一章 Boss）

| 欄位 | 內容 |
|---|---|
| 造型 | 已採用的紅色獨眼、藍灰裝甲、雙拳、腰間鎖鏈與破損掛鎖 |
| 原始圖 | `ART-10.png`（設定/單張）與 `ART-10_sheet.png`（動畫表；若直接使用動畫表可用 ART-10.png） |
| 動畫 | 待機 4、行走 4、重擊蓄力 2–3、落拳/恢復 3、衝鋒 2、衝擊波 2–3、受傷/暈眩 2、死亡 3–4 |
| 最終素材 | `assets/sprites/boss_warden.png` 或 `boss_warden_atlas.png`（明確記錄格尺寸及 clip 映射） |
| 狀態 | 造型已生成；動畫表待配對及整合驗證 |

```text
Create an original pixel-art animation sprite sheet for THE WARDEN — Iron Jailer of the Silent City,
matching the approved red-eyed Warden reference EXACTLY: massive blue-grey steel armor, riveted
shoulders, single red visor, oversized fists, chain belt, broken padlock, dark boots and a dark red sash.
Do not redesign it as a golden/teal guardian. Top-down 3/4 view facing RIGHT, same proportions,
crisp stepped pixel edges, dark blue-grey outlines, restrained red/magenta danger accents.
Make clearly separated rows (or split into smaller matching sheets): idle 4 frames, walk 4 frames,
wind-up with fists raised 2-3, ground slam and recovery 3, forward charge 2, shockwave casting 2-3,
hurt/stagger 2, defeat 3-4. Show visible joint/limb movement, not just shifting the same pose.
Use a common foot baseline and stable body scale; keep each complete body in its own clean cell.
Transparent background, no text, no grid, no scenery. Put any optional shockwave/debris effects
in a separate clearly isolated group, never overlapping character frames. Exact raw size is flexible.
```

### ART-11 — The Paradox（第二章 Boss）

| 欄位 | 內容 |
|---|---|
| 造型 | 已選定的紫紅巨眼、深藍紫破裂環、金色刻度及懸浮碎片 |
| 原始圖 | `ART-11_sheet.png`（優先採用已生成完整動畫表）；`ART-11.png` 可為單張參考或完整表 |
| 動畫 | 待機/外環漂移 4、雷射蓄力 3、發射姿態 1–2、彈幕/扇形彈 2–3、召喚 3–4、受創/破盾 2–3、死亡 3–4 |
| 最終素材 | `assets/sprites/boss_paradox_atlas.png`；必要時保留 `boss_paradox.png` 回退 |
| 狀態 | 已生成可用候選動畫表；未裁切/整合/實機驗證 |

```text
Pixel-art animation sprite sheet, THE PARADOX — Eye of the Forbidden Lab. Match the approved
Paradox reference: a large purple-magenta crystalline eye inside a broken dark indigo containment
ring with muted gold clock markings, floating shards of glass and machine fragments, lavender
anomaly energy. Preserve its silhouette across all frames. Float in a top-down 3/4 view,
slightly facing right. Use clear eye opening/closing, ring displacement and shard movement.
Rows: 4 floating idle frames; 3 energy-charge frames and 1-2 firing poses with glowing eye only;
2-3 projectile casting frames; 3-4 summoning frames; 2-3 shield-break/stagger frames;
3-4 defeat frames with the core breaking apart. Each complete character is isolated in its own
cell with stable visual center, scale and generous transparent gutters. Long beams, floor circles,
projectile icons and slashes, if included, must be separate effects outside the body grid.
Transparent background, no text, no grid lines. Crisp dark outlines and stepped pixel shading.
Exact raw canvas size is flexible. Use the provided existing full sheet where possible instead
of regenerating already valid poses.
```

### ART-12 — Chronos（最終 Boss）

| 欄位 | 內容 |
|---|---|
| 造型 | 星夜斗篷、裂開的金色時鐘面孔、青色時間能量、漂浮時針刀刃 |
| 原始圖 | `ART-12.png`（完整動畫表）或 `ART-12_sheet.png` |
| 動畫 | 待機 4、蓄力 3、彈幕/施法 3–4、時針掃射姿態 2、破盾/受傷 2–3、階段轉換 2–3、死亡 3–4 |
| 最終素材 | `assets/sprites/boss_chronos_atlas.png`（與原有旋轉時鐘紋章、彈幕及三階段邏輯同步） |
| 狀態 | `NEEDS_GENERATION` |

```text
Create a premium pixel-art animation sprite sheet for CHRONOS — Sovereign of the Shattered Hour,
the final boss of CHRONO ECHO. A tall regal floating time entity in a deep navy hooded robe made
of night sky and tiny stars, a cracked golden clock face instead of a human face, two floating
clock-hand blades, teal light escaping the cracks, broken hourglass shards. Majestic, melancholic,
original character design consistent with the approved hero, Warden, Paradox and game palette.
Top-down 3/4 view facing RIGHT or right-front, stable scale and visual anchor. Rows: 4 idle floating
frames with real robe/shard movement; 3 charge frames; 3-4 spellcasting frames with different
clock-hand positions; 2 laser-casting poses without a long beam; 2-3 hurt/shield-break frames;
2-3 phase-transition frames with stronger fractured clock energy; 3-4 defeat frames dissolving
into stars and time shards. Keep full bodies and blades within isolated cells and clear gutters.
Long beams, floor effects and projectiles are separate optional sprites, never baked into bodies.
Transparent background, no scenery, no labels, no grid lines. Crisp pixel art with dark outlines,
controlled gold #FFD27A, teal #78F4DF and purple #B49AEB accents. Exact raw output size is flexible;
split into smaller matching sheets if needed to preserve animation quality.
```

---

## 批次 C：角色立繪（優先級 P1，共 8 張）

共同格式：
- 半身像，768 × 1024，**透明背景**，角色朝向畫面右前方。
- 程式會縮放到 360 px 高，NPC 放在對話框左側、主角放在右側。
- 主角立繪也會縮小成 88 px，當作 HUD 頭像。
- 暫存路徑：`assets_src/generated/ART-2x_portrait_<id>.png`
- 最終路徑：`assets/portraits/<id>.png`
- 狀態：全部 `NEEDS_GENERATION`

每張都用這個開頭：
```text
Character portrait for CHRONO ECHO dialogue boxes. Half-body bust, 768x1024, fully transparent
background, painterly digital illustration with clean edges, soft rim light in teal (#78F4DF),
facing slightly toward the viewer's right, neutral friendly expression unless noted.
Character: <DESCRIPTION>
No text, no frame, no background.
```

| ID | 檔名 `<id>` | 角色 | `<DESCRIPTION>`（替換上面的佔位字） |
|---|---|---|---|
| ART-20 | `hero` | Time Mender（主角） | `the Time Mender from the attached character sheet: hood, glowing teal visor, amber coat, teal scarf; determined expression.` |
| ART-21 | `iris` | Elder Iris | `Elder Iris, an elderly keeper of the last sanctuary, long silver-white hair, violet robes with gold embroidery, a small pocket-watch pendant, wise and gentle, tired eyes.` |
| ART-22 | `kai` | Kai | `Kai, a cheerful young mechanic and tinkerer, short messy dark hair, goggles on forehead, rolled-up sleeves, grease on cheeks, holding a wrench, grinning.` |
| ART-23 | `mina` | Mina | `Mina, a teenage survivor lost in the Silent City, short brown hair, oversized red hooded jacket, scraped knees, brave but scared.` |
| ART-24 | `bolt` | BOLT-7 | `BOLT-7, a small boxy friendly merchant robot, blue-grey metal body, one round blue screen-eye, a little antenna, a shop apron, cute and polite.` |
| ART-25 | `researcher` | Dr. Voss | `Dr. Voss, a weary scientist from the Forbidden Lab, white lab coat with lavender stains, round glasses, grey streak in dark hair, guilty and thoughtful.` |
| ART-26 | `worker` | Dorran | `Dorran, a burly foundry worker, soot-covered face, orange safety vest, thick gloves, short beard, stubborn but kind.` |
| ART-27 | `watcher` | The Watcher | `The Watcher, a mysterious hooded figure whose face is hidden in shadow except two faint golden clock-like eyes, cloak dissolving into stars at the edges, calm and cryptic.` |

---

## 批次 D：劇情 CG（優先級 P2，共 7 張）

共同格式：
- 1920 × 1080，不透明。
- **下方 1/3 畫面保持較暗、簡單**，因為那裡會蓋上劇情文字框。
- 暫存路徑：`assets_src/generated/ART-3x_<name>.png`
- 最終路徑：`assets/cg/<name>.png`
- 狀態：全部 `NEEDS_GENERATION`

每張都用這個開頭：
```text
Story illustration (CG) for CHRONO ECHO, 1920x1080, painterly digital art with subtle pixel texture,
cinematic composition, keep the bottom third darker and simple (a text box covers it).
Scene: <SCENE>
Use the established palette (deep navy, teal #78F4DF time light, amber hero coat, gold accents).
No text.
```

| ID | `<name>` | 何時出現 | `<SCENE>` |
|---|---|---|---|
| ART-30 | `chapter0` | 開場劇情、世界地圖的庇護所 | `The last sanctuary: a small warm-lit refuge built inside an old station, lanterns, people resting, the hooded Time Mender waking up on a cot while Elder Iris watches; through a window the frozen city and the cracked Time Core in the sky.` |
| ART-31 | `chapter1` | 世界地圖：The Silent City | `The Silent City: overgrown sci-fi streets frozen mid-step, pedestrians' ghostly silhouettes paused in time, patrol robots walking routes, teal laser fences, the tiny hero walking in from the left.` |
| ART-32 | `chapter2` | 世界地圖：The Forbidden Lab | `The Forbidden Lab: dim purple laboratory corridors, shattered specimen tanks, glowing lavender anomalies leaking from containment, warning signs, laser grids.` |
| ART-33 | `chapter3` | 世界地圖：The Molten Foundry | `The Molten Foundry: a vast industrial foundry with rivers of orange lava, conveyor belts, fire vents, explosive barrels, silhouettes of huge machines, sparks in the air.` |
| ART-34 | `chapter4` | 世界地圖：The Time Core | `The Time Core: floating platforms over an endless starry void, a gigantic broken golden clock mechanism, light bridges, CHRONOS as a distant silhouette at the center.` |
| ART-35 | `ending_true` | 真結局（救回 3 位倖存者） | `Dawn returns: time flows again over the city, the Time Mender stands on a rooftop with Elder Iris, Kai, Mina, Dr. Voss and Dorran, birds flying, the repaired Time Core glowing gently, warm hopeful light.` |
| ART-36 | `ending_normal` | 一般結局 | `Lone ember: the Time Mender alone on a rooftop at dusk, the Time Core repaired but the city still half-empty, a single warm light in the sanctuary far away, bittersweet.` |

---

## 批次 E：遺物圖示（優先級 P2）

| 欄位 | 內容 |
|---|---|
| ID | ART-40 |
| 用途 | 背包、商店、取得遺物的提示（`drawRelicIcon`）。沒有這張圖時，程式會畫暫時的程序化圖示 |
| 輸出 | **12 張分開的圖**，每張 256 × 256，透明背景；檔名 `ART-40_relic_00.png` 到 `ART-40_relic_11.png` |
| 後製 | `process_generated.py` 會把每張縮成 32 × 32，橫向拼成 384 × 32 |
| 最終路徑 | `assets/ui/relics.png` |
| 驗收 | 在 34 px 的圓形底框中看得出是什麼東西；12 個圖示色調要統一 |
| 狀態 | `NEEDS_GENERATION` |

每張都用這個開頭：
```text
Game item icon for CHRONO ECHO, 256x256, transparent background, pixel art (32x32 pixels scaled up 8x),
centered object, 1-pixel outline #141a24, readable at small size, soft glow in the item's accent color.
Object: <OBJECT>
No text, no frame.
```

| 編號 | 遺物 | `<OBJECT>` |
|---|---|---|
| 00 | Echo Battery | `a teal glowing battery cell with a double-arrow loop symbol` |
| 01 | Phantom Blade | `a translucent ghostly teal sword blade` |
| 02 | Fractured Clock | `a small cracked golden pocket watch with hands spinning fast` |
| 03 | Golden Circuit | `a golden microchip with glowing circuit lines and a tiny shield mark` |
| 04 | Phase Engine | `a compact thruster engine with two teal exhaust trails` |
| 05 | Bloodless Core | `a dark red crystal heart, cracked, pulsing with dim light` |
| 06 | Quantum Lens | `a sci-fi monocle lens with concentric teal rings` |
| 07 | Resonance Crystal | `a lavender tuning-fork shaped crystal emitting sound rings` |
| 08 | Chrono Magnet | `a horseshoe magnet attracting tiny green shards` |
| 09 | Thorn Matrix | `a spiked metallic cube with pink energy edges` |
| 10 | Rewind Heart | `a golden heart with a counter-clockwise arrow around it` |
| 11 | Overclock Coil | `a copper coil crackling with orange-teal electricity` |

---

## 批次 F：NPC 小人（優先級 P2，可選）

| 欄位 | 內容 |
|---|---|
| ID | ART-50 |
| 用途 | 地圖上的 NPC（`Npc::draw`），每列一位，每列 2 格待機動畫 |
| 輸出 | 1 張，256 × 768：2 欄 × 6 列，每格 128 × 128（16 × 16 放大 8 倍），透明背景 |
| 列的順序 | iris、kai、mina、researcher、worker、watcher |
| 暫存路徑 | `assets_src/generated/ART-50_npcs.png` |
| 最終路徑 | `assets/sprites/npcs.png`（後製縮成 32 × 96） |
| 狀態 | `NEEDS_GENERATION` |

```text
Pixel-art NPC sprite sheet for CHRONO ECHO, matching the hero sprite style exactly.
Grid: 2 columns x 6 rows, each cell a 16x16-pixel sprite scaled up 8x (128x128 cells,
image 256x768), transparent background, no grid lines. Each row = one character, 2-frame idle
(second frame: tiny breathing bob). Facing the viewer/right, top-down 3/4 view, feet at the bottom.
Row 1: Elder Iris (silver hair, violet robe). Row 2: Kai (goggles, mechanic). Row 3: Mina
(red hooded jacket). Row 4: Dr. Voss (white lab coat, glasses). Row 5: Dorran (orange safety vest).
Row 6: The Watcher (dark hooded figure, golden eyes).
Crisp pixel art, 1-pixel outline #141a24, max 16 colors each.
```

---

## 一次交接用的完整指令（直接貼給 ChatGPT）

```text
I am making an original pixel-art action RPG called CHRONO ECHO. I will paste a style guide,
then ask for images one at a time. For every image: prioritize visual quality, transparent background where required, consistent
character identity and clean frame separation. Do not add text unless asked. Exact raw
image dimensions are flexible; Claude will crop and repack. Bosses must be multi-pose
animated sprites, not single idle images. Separate long-range effects from body frames.
[then paste section 0, then each ART-xx prompt in order: ART-00, ART-01, ART-02, ART-03,
ART-10, ART-11, ART-12, ART-20..27, ART-30..36, ART-40 x12, ART-50]
```

總共要輸出的圖片數：

| 批次 | 張數 |
|---|---|
| A | 4（ART-00 只當參考） |
| B | 3 套動畫素材（可拆多張；ART-13 可選） |
| C | 8 |
| D | 7 |
| E | 12 |
| F | 1 |
| **合計** | **35 個原始素材輸出目標；動畫表拆批或補格時實際 PNG 數可增加** |
