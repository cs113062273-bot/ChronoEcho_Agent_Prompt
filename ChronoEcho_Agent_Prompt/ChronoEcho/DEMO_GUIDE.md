# Demo 指南（不能使用 AI 的現場 Demo）

課程規定：開發時可以用 AI，但**個人 Demo 不能用 AI**。
助教會請你解釋程式、追蹤資料流，並且當場修改、編譯、驗證。
這份文件幫你準備：每個問題都附上「去哪個檔案看」和「可以怎麼回答」。

---

## 1. 開場：乾淨建置（約 1 分鐘）

```bat
build.bat test      :: 編譯並跑 468 項單元測試，最後一行應該是 "468 passed, 0 failed"
build.bat           :: 編譯遊戲、複製 DLL
ChronoEcho.exe
```

如果是在 MSYS2 終端機，也可以用 `make test` 和 `make`。
編譯參數有開 `-Wall -Wextra`，目前**沒有任何警告**。

## 2. 團隊展示路線（約 5–7 分鐘）

| 步驟 | 要展示什麼 | 怎麼做 |
|---|---|---|
| 1 | 主選單、設定 | Settings 可以調音量、全螢幕、畫面震動 |
| 2 | 新遊戲劇情、庇護所 | 開場劇情（Esc 可跳過）→ 和 Elder Iris 對話（F）→ 任務追蹤更新 |
| 3 | 商店、背包 | 和 BOLT-7 對話 → 買東西；按 I 開背包、換武器 |
| 4 | **時間殘影** | 進入第 1 章，先攻擊幾下，再按 E：殘影會重播你 5 秒前的動作，也會攻擊敵人 |
| 5 | 殘影解謎 | 第 1 章的雙壓力板：站在 A 板 → 走到 B 板 → 按 E，殘影會站回 A 板，閘門打開 |
| 6 | 戰鬥手感 | 格擋（右鍵）、衝刺（Space）、震盪（Q）、裂解（R）；畫面有 hitstop、震動、傷害數字 |
| 7 | Boss | 用 Boss Rush 直接打 The Warden（有登場演出、攻擊預警、階段變化） |
| 8 | 失敗情況 | 被打死 → Game Over 面板 → Retry 回到存檔點 |
| 9 | 結算 | 打完 Boss Rush 會顯示結算畫面 |
| 10 | 驗證證據 | 打開 `ARCHITECTURE_OWNERSHIP_MAP.md` 和測試輸出；說明一個被拒絕的 AI 建議（見 AI_USAGE.md） |

## 3. 必考觀念（每題都要能不看稿講出來）

### Q1. 時間殘影怎麼做的？為什麼用 `std::deque`？

**去哪看：**
- 錄製：`src/EchoRecorder.h`
- 每格記錄：`Player::update`（`src/Player.cpp:28`）
- 召喚：`World::summonEcho`（`src/World.cpp:708`）
- 重播：`Echo::update`（`src/Echo.cpp:17`）

**可以這樣回答：**
- 玩家每個邏輯影格（固定 60 FPS）記錄一筆 `EchoFrame`：位置、瞄準角度、動畫格、這一格是否「開始」攻擊。
- 只保留最近 300 筆（5 秒 × 60）。新資料從後面 `push_back`，太舊的從前面 `pop_front`。
  - `deque` 兩端操作都是 O(1)。
  - `vector` 從前面刪除要把所有元素往前搬，是 O(n)。
- 按 E 時用 `snapshot()` **複製**一份給 Echo。之後 Echo 每格前進一筆，遇到 `ACT_ATTACK` 就呼叫一樣的 `World::weaponAttack`（傷害 × 50%）。
- 因為邏輯是固定步長，重播速度和錄製時完全一樣。
- 攻擊只記在「開始」那一格，避免重播時重複觸發。

### Q2. 敵人的 AI（有限狀態機）

**去哪看：** `Enemy::update`（`src/Enemy.cpp:55`）、`enum AIState`（`src/Enemy.h`）

**可以這樣回答：**
- 狀態流程：`PATROL` → 看到玩家 → `CHASE` → 進入攻擊距離 → `WINDUP`（地上出現預警） → `ATTACK` → `RECOVER`（硬直，玩家反擊的機會） → 回到 `CHASE`。
- 數值（血量、速度、視野、攻擊距離、蓄力時間）都在 `ENEMY_TABLE`。行為在 `switch (type)` 的分支裡。
- 追擊時：如果有直線視線就直接走過去；沒有的話，看 BFS 距離場，往距離較小的鄰格走（`chaseStep`，`src/Enemy.cpp:256`）。
- 距離場每次只在玩家換格時重算一次，全部敵人共用。

### Q3. 碰撞怎麼做？

**去哪看：** `Entity::moveBy`（`src/Entity.cpp:5`）、`TileMap::boxBlocked`（`src/TileMap.cpp:89`）

**可以這樣回答：**
- 角色碰撞是一個小方形，用來檢查方形四個角落所在的格子是不是實心。
- 先移動 X，撞到就不動 X；再移動 Y。所以可以沿著牆滑動。
- 移動量大時（例如衝刺）會切成小步，避免穿牆。
- 角色和角色、攻擊和角色之間用「圓形距離」判斷。

### Q4. 誰擁有誰？物件什麼時候刪除？

**去哪看：** `ARCHITECTURE_OWNERSHIP_MAP.md` 第 3 節

**可以這樣回答：**
- `Game` 用 `unique_ptr<Scene>` 擁有目前場景。
- `PlayScene` 擁有 `World`。
- `World` 用 `vector<unique_ptr<Enemy>>` 擁有敵人。
- 死亡只標記 `alive = false`，在 `World::cleanup()` 統一刪除，**不會在走訪 vector 時刪元素**。
- 新子彈先放進 `newProjectiles`，update 完才合併。這是為了避免 vector 重新配置記憶體，讓正在使用的參照失效。
- `Player` 只借用 `PlayerData*`（真正擁有者是 `Game::progress`，生命期比較長）。

### Q5. 多型用在哪？

**可以這樣回答：**
- `Entity` 有 virtual `update`/`draw`。`World::draw` 把玩家、殘影、敵人、NPC、寶箱、Boss 的 `Entity*`，連同牆壁格子一起放進一個清單，依照腳底 y 排序後畫出（Y-sort）。呼叫 `it.e->draw()` 時，每種物件會執行自己的 draw。
- `Scene` 有 4 個子類別，`Panel` 有 12 個子類別，Game 和 PlayScene 只透過基底類別呼叫。

### Q6. 存檔格式？壞檔怎麼辦？

**去哪看：** `Progress::save` / `load`（`src/Progress.cpp:181`、`:214`）

**可以這樣回答：**
- 存檔是人眼可讀的文字檔，每行一個 `key 值...`（可以直接打開 `save.txt` 給助教看）。
- 讀檔時先讀進一個暫存的 `Progress`，有格式錯誤就回傳 false。全部成功才覆蓋。
- 單元測試有測：正常讀寫來回一致、數字格式錯誤、沒有版本行、檔案不存在。

### Q7. Boss 的特殊機制

**去哪看：** `src/Boss.cpp`
- 階段切換：第 128、142 行（搜尋 `phase = 2`）
- 護盾節點：`hitNode`
- 時間回放彈幕：`updateChronos`

**可以這樣回答：**
- The Paradox 有護盾，必須在 1 秒內同時打兩個節點才會破盾。
  - 一個人來不及，所以要讓殘影打一個、自己打另一個。這就是時間殘影的核心玩法。
- Chronos 第 3 階段會記錄自己 2.5 秒前發射的子彈，再以反向的時間回放子彈重新發射一次。
- 打倒 Boss 後（`PlayScene::onBossDefeated`）：獎勵**當下**就加進存檔並自動存檔，畫面只負責依序顯示。先是勝利音樂和 VICTORY 大字，3 秒後用 `nextStepDelay` 開 Boss 遺言對話，再開獎勵清單。兩個介面都用 `openPanel` 排隊，前一個關掉才會出現下一個。

### Q8. 角色動畫怎麼畫？圖片是怎麼來的？

**去哪看：** `src/Draw.cpp` 的 `draw::cell`、`src/BossFrames.h`、`Boss::pickAnim`、`tools/process_generated.py`

**可以這樣回答：**
- 圖片是用 ChatGPT 生成的大張動作表（原圖在 `assets_src/generated/`）。生成圖不是精確的像素格，所以我用 Python 工具把每一格裁出來、縮小、對齊腳底，排成「一列一個動作、一格一張畫面」的格子圖。
- 遊戲裡只需要一個函式 `draw::cell(圖, 格子大小, 第幾格, 第幾列, x, 腳底y, 比例)`。
- Boss 每一列有幾格寫在 `BossFrames.h`。`bossFrame()` 用「已播放秒數 × 每秒格數」算出第幾格；循環的動作取餘數，不循環的停在最後一格。
- `pickAnim()` 只**讀**戰鬥狀態（招式編號、暈眩、雷射計時）來決定動畫，**不改**任何戰鬥數值，所以換圖不會影響判定。
- Boss 死亡動畫交給 Effects 播放：Boss 物件立刻結束（獎勵、存檔照常），畫面上的倒下只是特效，不會重複發獎。
- 單元測試 `testAtlases` 會讀 PNG 檔頭的寬高，確認每一列的格數不會超出圖片。

### Q9. 中文版怎麼做的？

**去哪看：** `src/Lang.cpp`（`tr`）、`src/Draw.cpp`（`text`、`splitLines`）、`tools/make_zh.py`、`assets/lang/zh_TW.txt`

**可以這樣回答：**
- 程式裡的字串都還是英文。畫字的函式 `draw::text`、`draw::wrapped` 在畫之前先呼叫 `tr()`，中文模式時查表換成中文；英文模式直接回傳原字串。
- 對照表是純文字檔，一行一筆：`英文<Tab>中文`。查表用 `std::unordered_map`。找不到的字串就顯示英文，所以漏翻不會當機，只會出現英文。
- 有數字的句子（例如 `Repair Kit x3`）先把數字換成 `{}` 再查表（`Repair Kit x{}` → `修復包 x{}`），查到後再把數字放回去，所以不用每個數字都翻一次。
- 中文字型：主要字型 Oxanium 沒有中文字，用 Allegro 的 `al_set_fallback_font` 讓缺字時改用 Cubic 11。
- 自動換行：英文以單字為單位；中文沒有空白，每個字都可以換行，但「。，！？」這類標點不能放在行首。
- 語言存在 `settings.txt` 的第 5 個欄位，舊的設定檔沒有這欄就當英文。

## 4. 現場修改練習（每一題都先練過一次）

每題的流程都一樣：**改程式 → `build.bat`（或 `make`）→ 進遊戲或跑測試確認**。

| # | 題目 | 要改的地方 | 怎麼驗證 |
|---|---|---|---|
| 1 | 殘影改成記錄 7 秒 | `src/Config.h:28`：`ECHO_SECONDS = 5` → `7` | HUD 會顯示 `TIMELINE 7s`；`build.bat test` 仍然全過（測試用 `cfg::ECHO_SECONDS` 計算容量） |
| 2 | 主角初始血量改 150 | `src/Progress.h:13`：`maxHp = 100` 改 150，同一個 struct 的 `hp = 100` 也改 150 | 開新遊戲，左上角顯示 150/150。**注意**：`testLevelUp` 的 `q.maxHp == 115` 會失敗，要改成 165（這正好可以示範「讀懂測試失敗」） |
| 3 | 主角攻擊力／移動速度 | `src/Progress.h:13` 的 `attack`、`speed` | 背包右下角的數值會變 |
| 4 | 某種敵人的血量、攻擊距離、蓄力時間 | `src/Enemy.cpp` 的 `ENEMY_TABLE`（欄位順序寫在註解） | 進第 1 章觀察 Patrol Unit |
| 5 | 武器傷害或攻擊間隔 | `src/Items.cpp` 的 `WEAPONS`：`damageMul`、`cooldown` | 背包的 DPS 數字會變 |
| 6 | 商店價格 | `src/Items.cpp` 的道具或遺物價格 | 商店畫面；`testShop` 用 `itemInfo().price` 計算，不會壞 |
| 7 | 衝刺冷卻、格擋判定時間 | `src/Config.h` 的 `DASH_COOLDOWN`、`PARRY_WINDOW` | 技能列的冷卻遮罩會變快或變慢 |
| 8 | 新增一個測試 | `tests/tests.cpp` 的 `testShop` 裡加 `CHECK(...)` | `build.bat test` 的通過數 +1 |
| 9 | 修好一個故意放的錯誤 | 例如助教把 `EchoRecorder::record` 的 `while (frames.size() > capacity)` 改成 `>=` | 跑測試：`CHECK(rec.size() == 10)` 會顯示 `FAIL tests/tests.cpp:行號`，再根據行號找回原因 |
| 10 | Boss 待機動畫變快／變慢 | `src/BossFrames.h` 的 `BOSS_ANIM_FPS`：第一個數字（IDLE）從 6 改成 12 | 進 Boss 房，待機的晃動速度變兩倍 |
| 11 | 主角畫大一點 | `src/Draw.h` 的 `hero()` 預設 `scale = 2.0f / 3.0f` 改成 `0.8f` | 主角變大（碰撞範圍不變，因為碰撞用 `radius`，和圖片無關） |
| 12 | Boss 變難／變簡單 | `src/Config.h` 的「Boss 難度」四個數字：`BOSS_HP_MUL`（血量）、`BOSS_DAMAGE_TAKEN`（主角受傷倍率）、`BOSS_BREAK_DAMAGE`（破防傷害）、`BOSS_STAGGER_TIME`（撞牆暈眩秒數） | 進 Boss 房，血條長度、受到的傷害數字會變 |
| 13 | 改一句中文翻譯 | `tools/make_zh.py` 裡的對照表，改完執行 `python tools/make_zh.py` 重新產生 `zh_TW.txt`（不用重新編譯） | 主選單切到繁體中文，看那一句有沒有變 |

## 5. 怎麼看測試失敗的訊息

```text
[Shop]
  FAIL tests/tests.cpp:100  p.shards == 1000 - itemInfo(ITEM_REPAIR_KIT).price
...
453 passed, 1 failed
```

- `[Shop]` 是哪一組測試。
- `tests.cpp:100` 是哪一行的 `CHECK`。
- 後面是不成立的條件原文。

回到那一行，看是程式邏輯錯了，還是你改了數值、測試也要一起更新。

## 6. 容易被問的「為什麼」

| 問題 | 回答重點 |
|---|---|
| 為什麼固定 60 FPS？ | 殘影重播要「一格對一格」；固定步長讓結果可以重現，不受電腦快慢影響 |
| 為什麼先畫到 1280×720 畫布再縮放？ | 全螢幕或任意視窗大小都不會變形；滑鼠座標統一換算成畫布座標 |
| 為什麼地圖用文字檔？ | 可以直接打開看懂；`tools/make_maps.py` 產生地圖並用 BFS 驗證可以通關 |
| 為什麼 TileMap 和 Progress 不依賴 Allegro？ | 這樣才能寫單元測試（測試程式不用開視窗） |
| 為什麼 World 用 Request 通知 PlayScene，不直接開介面？ | World 只管遊戲規則，UI 由 PlayScene 決定；兩邊不互相糾纏 |
| `--shots` 是什麼？ | 除錯工具：自動走過所有地圖和介面並截圖，用來確認沒有當機（`src/ShotTour.cpp`，平常遊戲不會用到）。`--shots-zh` 用中文跑一次，檢查中文排版 |
