# 架構與所有權地圖（Architecture and Ownership Map）

這份文件說明四件事：程式怎麼跑、每個類別負責什麼、誰擁有誰、要加新功能時該改哪裡。
裡面寫的呼叫關係都對照過實際程式碼（檔名和函式名稱都可以直接搜尋到）。

## 1. 系統流程

```text
main.cpp
 └─ Game::init()             初始化 Allegro、視窗、1280x720 畫布、Assets、Audio、計時器
 └─ Game::run()              主迴圈（固定 60 FPS）
     ├─ al_wait_for_event
     ├─ Input::onEvent        記錄按鍵和滑鼠（滑鼠座標換算成畫布座標）
     ├─ [TIMER 事件]  邏輯更新
     │    ├─ 換場景淡出淡入（changeScene 不會立刻刪除場景，等到這裡才換）
     │    ├─ Scene::update(dt)   多型：MenuScene / StoryScene / PlayScene / EndingScene
     │    └─ Input::endFrame     清除「剛按下」狀態
     └─ [佇列空了]  繪圖
          ├─ Scene::draw()       全部先畫到 canvas
          ├─ 淡入淡出黑幕、F12 截圖
          └─ canvas 等比例縮放到視窗 → al_flip_display
```

`PlayScene::update` 的順序（`src/PlayScene.cpp`）：

```text
換地圖淡出？ → loadMap → autosave
有 Panel 開著？ → 只更新 Panel（世界暫停）
否則 → 處理 Esc/I/L/M 等快捷鍵 → World::update → handleRequests（處理 World 發出的請求）
```

`World::update` 的順序（`src/World.cpp`）：

```text
hitstop 中就直接 return（打擊停頓）
→ TileMap::update（機關計時）
→ buildDistanceField（以玩家所在格做 BFS，讓敵人導航）
→ player → echoes → enemies → boss → npcs → chests → projectiles
→ 把 newProjectiles 併入 projectiles（避免一邊走訪 vector 一邊新增元素）
→ updateCombatObjects（延遲攻擊、衝擊波、傷害區）
→ updatePickups → updateMechanisms（壓力板、出口）→ findInteraction（F 鍵互動）
→ Effects::update → cleanup（刪掉 alive == false 的物件）→ updateCamera
```

**重要設計：World 不直接開介面。**
World 只會把 `Request`（例如 `REQ_TALK`、`REQ_BOSS_DEFEATED`）放進 `requests`，由 PlayScene 決定要開哪個 Panel。
這樣 World 不需要知道 UI 的存在，比較容易測試和理解。

## 2. 元件表

| 元件 | 檔案 | 責任 | 對外介面 | 依賴 | 測試 |
|---|---|---|---|---|---|
| Game | Game.h/.cpp | 主迴圈、場景切換、全域服務 | `changeScene`、`input`、`assets`、`audio`、`progress`、`settings` | Allegro | 手動、`--shots` |
| Scene（抽象） | Scene.h | 一個畫面的 update/draw | `update(dt)`、`draw()` | Game | — |
| MenuScene / StoryScene / EndingScene | 各自的 .cpp | 主選單、劇情逐頁顯示、結局與結算 | 建構子參數 | Game、Dialogue | `--shots` |
| PlayScene | PlayScene.cpp、HUD.cpp | 遊戲進行：擁有 World 和 Panel、HUD、處理請求、存檔 | `openPanel`、`travel`、`autosave` | World、Panels | `--shots` |
| World | World.h/.cpp | 一張地圖裡的所有物件與戰鬥規則 | `loadMap`、`update`、`draw`、`weaponAttack`、`hurtPlayer`、`spawnEnemy`… | TileMap、Entity 子類別、Effects | `--shots` |
| TileMap | TileMap.h/.cpp | 地圖資料、碰撞、視線、機關、BFS（**不依賴 Allegro**） | `load`、`boxBlocked`、`lineOfSight`、`updatePlates`、`buildDistanceField` | 標準函式庫 | **單元測試** |
| MapRenderer | MapRenderer.cpp | 畫地板、2.5D 牆、機關、燈光 | `drawGround`、`drawTallTile`、`drawLights` | TileMap、Draw | 截圖 |
| Entity（抽象） | Entity.h/.cpp | 位置、半徑、血量、移動與碰撞 | `update`、`draw`（virtual）、`moveBy` | TileMap | — |
| Player | Player.cpp | 操作、技能、受傷與格擋、錄製殘影 | `takeDamage`、`recorder` | PlayerData、EchoRecorder | 手動 |
| EchoRecorder | EchoRecorder.h | 用 `std::deque` 保存最近 5 秒的影格 | `record`、`snapshot`、`framesAgo`、`canSummon` | — | **單元測試** |
| Echo | Echo.cpp | 逐格重播快照，觸發攻擊 | 建構子（frames, loops） | World | 手動 |
| Enemy | Enemy.cpp | 8 種敵人的有限狀態機 | `takeHit`、`update` | World、ENEMY_TABLE | 手動 |
| Boss | Boss.cpp | 4 個 Boss、多階段、護盾節點、時間回放彈幕；`pickAnim` 依招式選動畫（純視覺） | `takeHit`、`hitNode`、`spawnDeathAnim` | World、BossFrames.h | `--shots` |
| BossFrames | BossFrames.h | Boss 動畫表：每列幾格、播放速度、是否循環（純資料，不依賴 Allegro） | `bossFrame(atlas, anim, t)` | — | 單元測試 |
| Projectile | Projectile.cpp | 子彈（值型別，存在 vector） | `update`、`draw` | World | 手動 |
| Npc / Chest | Props.cpp | NPC 與寶箱 | — | World | 手動 |
| Effects | Effects.cpp | 粒子、傷害數字、殘像、逐格動畫特效（遺物、Boss 死亡）、震動、hitstop、白閃 | `burst`、`text`、`sprite`、`afterImage`、`shake` | Assets | 截圖 |
| Panel（抽象）與 12 個子類別 | Panels.cpp | 對話、商店、背包、升級、暫停、任務、圖鑑、地圖、設定、死亡 | `update(PlayScene&)` 回傳 false 表示關閉 | PlayScene | 截圖 |
| Progress / PlayerData / Settings | Progress.cpp | 永久資料、任務、成就、商店、存讀檔（**不依賴 Allegro**） | `save`、`load`、`buy*`、`addExp`、`rollUpgrades` | Items | **單元測試** |
| Items | Items.cpp | 武器、遺物、道具資料表 | `weaponInfo`、`relicInfo`、`itemInfo` | — | **單元測試** |
| Dialogue | Dialogue.cpp | NPC 對話與任務推進、劇情文字 | `talkTo(id, Progress&)` | Progress | 手動 |
| Assets / Audio / Input / Draw | 各自的 .cpp | 圖片字型（RAII）、音樂音效、輸入、繪圖工具 | `bmp(name)`、`play(name)`… | Allegro | — |
| Lang | Lang.h/.cpp | 語言切換：英文原文 → 繁體中文對照表（`assets/lang/zh_TW.txt`）；找不到就顯示英文。`draw::text`、`draw::wrapped` 畫字前會自動呼叫 `tr()` | `setLanguage`、`loadTranslations`、`tr` | —（**不依賴 Allegro**） | **單元測試** |
| ShotTour | ShotTour.cpp | 除錯用的自動截圖巡覽（`--shots`） | 建構子、`update` | Game、PlayScene | 本身就是測試工具 |

## 3. 所有權表

| 資源／物件 | 誰建立 | 擁有者 | 借用者 | 轉移／移除 | 誰銷毀 |
|---|---|---|---|---|---|
| ALLEGRO_DISPLAY、TIMER、EVENT_QUEUE、canvas | `Game::init` | Game（原始指標） | 各 Scene 透過 Game 間接使用 | — | `Game::~Game` |
| 圖片、字型 | `Assets::loadAll` | Assets（`std::map<string, ALLEGRO_BITMAP*>`，禁止複製） | 所有 draw 函式（`bmp()` 回傳借用指標，可能是 nullptr） | — | `Assets::~Assets` |
| 音樂串流、音效 | `Audio::init`、`playMusic` | Audio | — | 換曲時舊串流先銷毀 | `Audio::~Audio` |
| 目前場景 | `std::make_unique<…Scene>` | `Game::scene`（unique_ptr） | — | `changeScene` 先放進 `pending`，淡出結束時 move 到 `scene`，舊場景自動釋放 | unique_ptr |
| World | PlayScene 建構時 | PlayScene（成員物件） | Panel 透過 `PlayScene&` | 換地圖時 `World::loadMap` 清空所有容器再重建 | PlayScene 解構 |
| Player | World 成員 | World | 敵人與 Boss（每次用 `targetFor()` 臨時取得 `Entity*`，不保存） | 換地圖時保留，只重設位置 | World |
| PlayerData（血量、等級、裝備） | Progress 成員 | `Game::progress` | `Player::data`（借用指標，生命期比 Player 長） | 存讀檔時整份覆蓋 | Game |
| Enemy | `World::loadMap`、`spawnEnemy` | `World::enemies`（`vector<unique_ptr<Enemy>>`） | — | 死亡時 `alive = false`，在 `cleanup()` 才 erase（**不會在 update 迴圈中刪除**） | unique_ptr |
| Boss | `World::loadMap` | `World::boss`（unique_ptr） | PlayScene 讀取血量畫血條 | 死亡後保留到離開地圖（不再繪製，死亡動畫交給 Effects） | unique_ptr |
| 特效（SpriteFx、AfterImage） | `Effects::sprite`、`afterImage` | `World::fx` 的 vector（值型別） | — | 只記住圖片**名稱**（字串常數），畫的時候才向 Assets 借指標，所以特效不會持有懸空指標；`life <= 0` 就移除 | vector |
| Echo | `World::summonEcho` | `World::echoes`（vector<unique_ptr>，最多 2 個） | — | 播完或淡出後 `alive = false` → cleanup | unique_ptr |
| 殘影的影格資料 | `EchoRecorder::snapshot()` 複製 | 每個 Echo 有自己的 vector | — | 複製而不是借用，所以玩家繼續錄製不會影響正在重播的殘影 | Echo 解構 |
| Projectile | `World::fire…` | `World::projectiles`（值型別 vector） | — | 新子彈先放 `newProjectiles`，update 完才併入；`alive = false` → cleanup | vector |
| Npc、Chest、Strike、Wave、Zone、Pickup | World 方法 | World 的 vector（值型別） | — | 換地圖時 clear | vector |
| Panel | PlayScene 或其他 Panel 透過 `openPanel` | `PlayScene::panel`（unique_ptr）與 `queued`（deque） | — | `update()` 回傳 false → reset，再從 queued 取下一個；換地圖時全部清空 | unique_ptr |
| 存檔 | `Progress::save` | 檔案 `save.txt` | — | `load` 先讀到暫存物件，全部成功才覆蓋（失敗不會毀掉目前進度） | — |

**各種情況的檢查：**

| 情況 | 會發生什麼 |
|---|---|
| 正常結束 | Game 解構順序：tour → scene → canvas、timer、queue → display。Assets 和 Audio 是成員，最後自動解構 |
| 初始化到一半失敗 | `init()` 回傳 false，main 直接 return，Game 解構只釋放已經建立的資源（都有 null 檢查） |
| 素材缺少 | 必要素材（tileset、主角、NPC、Boss、遺物、道具格子圖）缺少就印錯誤並結束；選用素材（立繪、CG、背景、Logo）缺少就用 nullptr，程式改用替代畫法 |
| Boss 死亡動畫 | Boss 被打倒時獎勵、旗標、存檔照原本流程**立刻**完成；死亡動畫只是 Effects 裡的一個特效，介面開啟時也會繼續播，不影響流程，也不會重複發獎 |
| 存檔壞掉 | `load` 回傳 false，進度不變，Continue 會改成新遊戲（有單元測試） |
| 更新途中移除物件 | 只標記 `alive = false`，統一在 `cleanup()` 刪除 |
| 更新途中新增物件 | 子彈用緩衝區；敵人用 index 迴圈加上 unique_ptr（物件本身不搬家） |

## 4. 修改影響範例：新增第 9 種敵人

| 項目 | 內容 |
|---|---|
| 要改的檔案 | `Enemy.h`（在 `EN_MINION` 前加 enum）、`Enemy.cpp`（ENEMY_TABLE 加一列，`update` 加一個 case）、`Progress.h`（`ENEMY_KINDS` 改 9，圖鑑和存檔就會多一格） |
| 建立路徑 | 地圖字元 `1`~`8` 對應敵人種類，在 `World::loadMap` 解析；要放到地圖上需要新增字元，或改用 `spawnEnemy` |
| 更新路徑 | `Enemy::update` → 依 `type` 進入自己的 FSM 分支 |
| 繪圖路徑 | `Enemy::draw` 用 ENEMY_TABLE 的 `sx, sy` 從 tileset 裁切 |
| 移除路徑 | `takeHit` → hp ≤ 0 → `World::onEnemyKilled`（經驗、掉落、圖鑑）→ cleanup |
| 自動測試 | 存檔的 seen/killed 陣列長度會跟著改變，`testSaveLoad` 會檢查讀寫是否一致 |
| 手動檢查 | 圖鑑頁、擊殺計數、存檔後讀檔 |
| 主要風險 | 舊存檔的 `seen` 只有 8 個數字，讀取時第 9 格會是 0（可以接受） |
