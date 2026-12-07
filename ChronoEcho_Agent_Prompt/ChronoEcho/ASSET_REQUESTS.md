# ASSET_REQUESTS — 交給 ChatGPT 的圖片生成清單

Claude Code **沒有**高品質的圖片生成能力，所以下面這些原創圖片要由你用 ChatGPT 生成。
每一項都附上完整的英文 Prompt，直接複製貼上即可。

## 使用流程（照順序做）

1. 開一個新的 ChatGPT 對話，先貼上「0. 共同風格說明（Style Guide）」。
2. 依批次順序生成：A → B → C → D → E。**主角設定圖（ART-00）一定要最先做**，後面的角色都拿它當參考。
3. 每張圖下載後，存到下表的「暫存路徑」（`assets_src/generated/`），檔名照表格寫的。
4. 回到 Claude Code 說「圖片放好了」，或自己執行：
   ```
   python tools/process_generated.py
   ```
   這個工具會自動完成：去背檢查、nearest-neighbor 縮放、切格、打包，並放到 `assets/` 的最終路徑。
5. 執行遊戲檢查。程式會**自動優先使用正式圖**，不需要改程式。檢查完把狀態改成 `VERIFIED`。

狀態說明：
- `NEEDS_GENERATION`：還沒生成
- `RECEIVED`：已收到圖
- `PROCESSING`：後製中
- `INTEGRATED`：已放進遊戲
- `VERIFIED`：已在遊戲畫面中檢查通過

> AI 生成美術是否符合課程規定，**還沒有經過助教確認**。生成前建議先問助教，並保留每次生成的對話紀錄。

## 目前進度（2026-11-29）

所有批次（A–F）都已生成並整合，原圖照 ID 放在 `assets_src/generated/`（對照表見 ASSET_MANIFEST.md 1.1）。
實際收到的圖比下面的 Prompt 更豐富：Boss 和遺物是多格動畫表，另外還多了時間錨（ART-60，用在存檔點）和古書（ART-61，用在告示牌）。
後製工具已改成「從大圖裁出每一格、對齊後排成格子圖」，不再假設 ChatGPT 輸出精確的像素格。

| 批次 | 狀態 | 說明 |
|---|---|---|
| A 主角、背景、Logo | `INTEGRATED` | ART-00 只當參考 |
| B Boss | `INTEGRATED` | 3 張動作表＋批次 G 的熔爐守衛（ART-13）與悖論召喚補圖 |
| C 立繪 8 張 | `INTEGRATED` | |
| D 劇情 CG 7 張 | `INTEGRATED` | |
| E 遺物 12 個 | `INTEGRATED` | 00 的動畫表和 06 的特效在批次 G 補齊 |
| F NPC | `INTEGRATED` | |

`INTEGRATED` = 已放進遊戲並用截圖、逐格預覽檢查過。還沒有人實際遊玩驗收，所以都還不是 `VERIFIED`。

> 下面保留當初的生成 Prompt 作為紀錄（之後要補圖或重生成時可以直接使用）。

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
| 狀態 | `INTEGRATED` |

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
| 後製 | 縮成 1/8（nearest-neighbor）變成 192 × 16，限制在 16 色以內，檢查每格不超出 16 × 16 |
| 最終路徑 | `assets/sprites/hero.png`（直接覆蓋暫時圖，程式不用改） |
| 驗收 | 遊戲中走路沒有抖動、腳底對齊影子、翻轉後看起來正常、殘影的青色染色清楚 |
| 狀態 | `INTEGRATED` |

```text
Pixel-art sprite sheet of the Time Mender (use the attached character sheet; identical design and colors).
Exact layout: ONE horizontal row of 12 frames, each frame a 16x16-pixel sprite scaled up 8x
(so each cell is 128x128 px, whole image 1536x128), transparent background, no grid lines, no labels.
All frames face RIGHT, top-down 3/4 view, feet at the same baseline near the bottom of every cell,
character centered horizontally in each cell. Do NOT draw any weapon in the hands.
Frames, left to right:
1-4: idle breathing loop (tiny up/down bob, scarf moving slightly)
5-8: run cycle (legs alternate, scarf flowing back)
9-10: sword swing pose (arm forward, then follow-through), hand empty
11: dash (leaning forward, body stretched, scarf streaming)
12: hurt (recoiling backward, eyes/visor flicker)
Crisp pixel art, 1-pixel outline #141a24, max 16 colors, no anti-aliasing.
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
| 狀態 | `INTEGRATED` |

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
| 狀態 | `INTEGRATED` |

```text
Game logo text "CHRONO ECHO" on a fully transparent background, 1600x600.
Two lines: "CHRONO" on top in teal (#78F4DF), "ECHO" below in white, clean geometric
sci-fi letterforms, with a subtle motion-echo effect (2 faint offset copies of the letters
trailing to the left, like afterimages). A thin golden line (#FFD27A) under the text with the
small subtitle "ECHOES OF A SHATTERED HOUR". Flat colors with a soft outer glow, no background,
no extra decorations, crisp edges suitable for downscaling.
```

---

## 批次 B：Boss（優先級 P0）

三隻 Boss 共用的格式：
- 單張待機圖，**面向右**，透明背景。
- 程式把圖片縮放到固定高度：守衛 56 世界像素、Chronos 80 世界像素（螢幕上大約 168 和 240 px），並依面向翻轉。
- 熔爐守衛（第 3 章 Boss）後來在批次 G 補了獨立造型 ART-13。

### ART-10　The Warden（第 1 章 Boss）

| 欄位 | 內容 |
|---|---|
| 輸出 | 512 × 512（= 64 × 64 像素放大 8 倍），透明背景 |
| 暫存路徑 | `assets_src/generated/ART-10_boss_warden.png` |
| 最終路徑 | `assets/sprites/boss_warden.png`（後製會縮成 64 × 64） |
| 程式 | `Boss::draw`，會自動載入 |
| 驗收 | 和 16 px 的主角站在一起時，比例像巨大的機械獄卒；砸地與衝撞時看得出輪廓 |
| 狀態 | `INTEGRATED` |

```text
Pixel-art boss sprite, "THE WARDEN — Iron Jailer of the Silent City".
A massive bipedal security robot jailer, heavy blue-grey steel armor, broad shoulders with
riveted pauldrons, a single red visor eye, huge fists for ground slams, chains and a broken
padlock hanging from its waist. Facing RIGHT, top-down 3/4 view, standing idle, feet at the bottom.
64x64-pixel sprite scaled up 8x (512x512 image), transparent background, crisp pixel art,
1-pixel outline #141a24, max 24 colors, accents in danger red (#FF5A6A). No text.
```

### ART-11　The Paradox（第 2 章 Boss）

| 欄位 | 內容 |
|---|---|
| 輸出 | 512 × 512（64 × 64 放大 8 倍），透明背景 |
| 暫存路徑 | `assets_src/generated/ART-11_boss_paradox.png` |
| 最終路徑 | `assets/sprites/boss_paradox.png` |
| 驗收 | 浮空感明確；有護盾時紫色泡泡疊上去仍然清楚 |
| 狀態 | `INTEGRATED` |

```text
Pixel-art boss sprite, "THE PARADOX — Eye of the Forbidden Lab".
A floating lab experiment that went wrong: a large lavender (#B49AEB) crystalline eye
inside a broken containment ring, tendrils of purple time-energy, small orbiting fragments
of glass and lab equipment, one half looks slightly "rewound" (ghostly duplicate offset).
Floating (no feet), facing RIGHT, top-down 3/4 view, centered.
64x64-pixel sprite scaled up 8x (512x512), transparent background, crisp pixel art,
1-pixel outline #141a24, max 24 colors. No text.
```

### ART-12　Chronos（最終 Boss）

| 欄位 | 內容 |
|---|---|
| 輸出 | 768 × 768（96 × 96 放大 8 倍），透明背景 |
| 暫存路徑 | `assets_src/generated/ART-12_boss_chronos.png` |
| 最終路徑 | `assets/sprites/boss_chronos.png` |
| 驗收 | 金色、青色和背後旋轉的時鐘紋章搭配起來不會糊在一起；三個階段都看得清楚 |
| 狀態 | `INTEGRATED` |

```text
Pixel-art final boss sprite, "CHRONOS — Sovereign of the Shattered Hour".
A tall regal time entity: a hooded robe made of night sky with tiny stars, a cracked golden
clock face (#FFD27A) where the face should be, two clock-hand blades floating at its sides,
teal light (#78F4DF) leaking from the cracks, fragments of a broken hourglass orbiting it.
Floating slightly, facing RIGHT, top-down 3/4 view, centered, majestic and sad.
96x96-pixel sprite scaled up 8x (768x768), transparent background, crisp pixel art,
1-pixel outline #141a24, max 32 colors. No text.
```

---

## 批次 C：角色立繪（優先級 P1，共 8 張）

共同格式：
- 半身像，768 × 1024，**透明背景**，角色朝向畫面右前方。
- 程式會縮放到 360 px 高，NPC 放在對話框左側、主角放在右側。
- 主角立繪也會縮小成 88 px，當作 HUD 頭像。
- 暫存路徑：`assets_src/generated/ART-2x_portrait_<id>.png`
- 最終路徑：`assets/portraits/<id>.png`
- 狀態：全部 `INTEGRATED`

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
- 狀態：全部 `INTEGRATED`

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
| 狀態 | `INTEGRATED` |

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
| 狀態 | `INTEGRATED` |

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

## 批次 G：補圖（第二批，2026-11-29）

| ID | 檔名 | 用途 | 參考圖（一起上傳） | 狀態 |
|---|---|---|---|---|
| ART-13 | `ART-13.png` | 熔爐守衛獨立造型（版面和 ART-10 完全相同，可以沿用裁切設定） | `ART-10.png` | `INTEGRATED` |
| ART-11 | `ART-11_cast.png` | 悖論之眼召喚動作（身體大小必須和待機格一致） | `ART-11.png` | `INTEGRATED` |
| ART-40_relic_00 | `ART-40_relic_00.png` | Echo Battery 完整動畫表（取代單張圖示） | `ART-40_relic_00.png`（現有圖示） | `INTEGRATED` |
| ART-40_relic_06 | `ART-40_relic_06_vfx.png` | Quantum Lens 獨立特效列 | `ART-40_relic_06.png` | `INTEGRATED` |

每段 Prompt 獨立貼給 ChatGPT，並附上「參考圖」欄的圖片。

### ART-13 — The Forge Warden

```text
Pixel-art boss sprite sheet for CHRONO ECHO: THE FORGE WARDEN, "Rebuilt in Fire".
Use the attached Warden sheet as the EXACT layout, scale and pose reference: the same hulking
armored golem skeleton, same proportions, same camera (top-down 3/4, facing RIGHT), same frame size,
same pixel density and the same grid of 7 columns x 4 rows in the same order:
Row 1: 4 idle breathing frames, then 3 walking frames.
Row 2: 2 walking frames, chest-furnace glowing (charge), arm pulled back (wind-up), fist raised high,
crouch, ground slam with short spikes of molten light at the fists.
Row 3: leaning forward (dash warning), 2 dash frames with short orange speed streaks behind,
3 stomp frames with a glowing ring of magma cracks at the feet.
Row 4: hurt recoil, 2 stunned frames (small dizzy sparks above the head), 4 collapse frames ending
as a pile of cooling armor plates.
NEW DESIGN (do not simply recolor): heat-blackened iron plates riveted over the old Warden armor,
glowing orange-yellow molten seams, a furnace grille in the chest with visible fire inside,
two short smokestack vents on the shoulders leaking embers, magma-glowing knuckles, a cracked
crucible hanging where the Warden's padlock was. Palette: charcoal, dark rust, ember orange #FF7A3A,
molten yellow highlights, dark blue-grey outlines #141a24.
Each frame fully inside its own cell with clear transparent gutters; effects never cross into
neighboring cells. True transparent PNG background. No text, labels, grid lines, scenery or shadows
outside the character. Crisp hard-edged pixel art, stepped shading, top-front light.
```

### ART-11_cast — The Paradox summoning row

```text
Pixel-art animation row for CHRONO ECHO: THE PARADOX boss (the floating mechanical eye from the attached sheet).
ONE horizontal row of 4 summoning frames, evenly spaced, each in an equal-width cell.
CRITICAL: the boss body (eye, clock-ring crown, floating stone shards, purple spike tail) must be
EXACTLY the same size, scale, pixel density and design as the idle frames in the attached sheet,
and at the same height in every frame. Only the effect below it changes. Do not shrink the body
to make room for the effect.
Frames: 1) the eye glows brighter and a thin purple beam drops from the tail to a small glowing dot
on the ground; 2) a small purple clock-face circle appears on the ground; 3) the circle widens with
short light pillars rising; 4) widest circle with gold Roman-numeral marks and bright pillars.
Leave enough transparent space under the body for the circle; the circle must stay inside its own cell.
Facing the viewer/right, top-down 3/4 view. True transparent PNG background, no text, labels,
grid lines or scenery. Crisp pixel art, dark blue-grey outlines #141a24, purple #B49AEB and pink glow.
```

### ART-40_relic_00 — Echo Battery

```text
Pixel-art relic animation sheet for CHRONO ECHO: ECHO BATTERY.
SUBJECT: match the attached Echo Battery icon exactly (same cylinder shape, dark blue-grey metal caps,
gold trim, teal glowing glass with a double-arrow loop symbol). Keep its scale and center identical
in every frame.
Row 1: 6 idle frames; the first frame is a clean, complete inventory icon. The teal core pulses slowly
and the double-arrow symbol rotates a little each frame. Only the glow and symbol move.
Row 2: 6 activation frames: energy fills the glass in stepped levels from bottom to top, flashes
at the peak, then settles.
Row 3: 8 standalone VFX frames WITHOUT the battery: a teal recharge pulse ring that appears,
expands, peaks and fades, with a double-arrow light trace and small teal energy motes dissipating.
Each frame fully inside its own region with generous transparent gutters, including its glow.
True transparent PNG background. No text, labels, grid lines, card borders, checkerboard or background
fill. No sword, clock face or hourglass. Crisp pixel art, stepped shading, dark blue-grey outlines
#141a24, teal #78F4DF accents, readable at 32x32.
```

### ART-40_relic_06_vfx — Quantum Lens effect

```text
Pixel-art VFX row for CHRONO ECHO: QUANTUM LENS (a sci-fi brass monocle lens, see the attached sheet
for color and style only).
ONE horizontal row of 8 standalone effect frames, evenly spaced, WITHOUT the lens body:
a focusing scan effect that appears, peaks and fades.
Frames: 1) a tiny cyan point; 2) a small crosshair ring; 3-4) two or three concentric scan rings
expanding, with thin rotating tick marks; 5) peak: bright cyan focus flash with a narrow
four-point optical glint; 6-7) rings break into short arc fragments drifting outward;
8) a few fading cyan pixels.
Keep every frame centered on the same point. Each frame fully inside its own cell with generous
transparent gutters. True transparent PNG background. No Roman numerals, clock hands, sword slash,
text, labels, grid lines or scenery. Crisp pixel art, cyan #6FE8FF and soft violet highlights,
dark blue-grey outlines #141a24 where needed.
```


## 一次交接用的完整指令（直接貼給 ChatGPT）

```text
I am making an original pixel-art action RPG called CHRONO ECHO. I will paste a style guide,
then ask for images one at a time. For every image: follow the exact size, layout, transparent
background and color rules; do not add text unless asked; keep characters identical across
images (use the character sheet I give you as the reference). If you cannot produce an exact
pixel grid, produce the closest clean version and keep cells evenly spaced — I will post-process.
[then paste section 0, then each ART-xx prompt in order: ART-00, ART-01, ART-02, ART-03,
ART-10, ART-11, ART-12, ART-20..27, ART-30..36, ART-40 x12, ART-50]
```

總共要輸出的圖片數：

| 批次 | 張數 |
|---|---|
| A | 4（ART-00 只當參考） |
| B | 3 |
| C | 8 |
| D | 7 |
| E | 12 |
| F | 1 |
| **合計** | **35** |
