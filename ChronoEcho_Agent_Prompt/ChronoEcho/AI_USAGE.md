# AI Usage and Audit

> **誠實聲明**：這個專案的程式、地圖、文件和素材處理，大部分是由 AI coding agent（Claude Code）依照使用者的企劃書（PROMPT.md）產生的。
> 下面記錄的都是開發過程中**真的發生過**的事件。
> 標成「（請填寫）」的欄位，必須由學生本人填寫自己的預測和學習心得。**AI 不能代替你填**。

## Project and authors

- Project: CHRONO ECHO（C++17 / Allegro 5 原創 2D 動作 RPG）
- Student/team:（請填寫）
- Submitted revision or commit:（請填寫；目前資料夾還不是 git repository，建議先 `git init` 並 commit 一次）

## Interaction record

### Interaction 1：整體架構與時間殘影系統

- Tool/model：Claude Code（Claude Opus）
- Task or question：根據企劃書設計一個不用遊戲引擎、學生看得懂的 OOP 架構，並實作「記錄最近 5 秒、按 E 重播」的時間殘影。
- Relevant files/functions：`EchoRecorder.h`、`Echo::update`、`World::summonEcho`、`Player::update`
- Our prediction before asking：（請填寫：你原本以為殘影要怎麼做？例如錄影片、存座標陣列…）
- Important suggestion：
  - 用 `std::deque<EchoFrame>` 當固定容量的環狀緩衝區。
  - 用固定 60 FPS 邏輯步長，讓重播一格對一格。
  - 召喚時複製快照，不要借用正在變動的資料。
  - 攻擊只記錄「開始那一格」，避免重播時每格都攻擊。
- What we accepted, rejected, or changed：全部接受。容量改成由 `cfg::ECHO_SECONDS` 計算，Demo 時只要改一個常數。
- Verification performed and result：`tests/tests.cpp` 的 `testEchoRecorder`（容量上限、最舊與最新的順序、`framesAgo` 超出範圍、快照不受後續錄製影響、至少 1 秒才能召喚）全部通過；遊戲截圖 `12_city_combat.png` 中可以看到殘影。
- What we learned or still do not know：（請填寫）

### Interaction 2：更新迴圈中新增物件造成的潛在錯誤

- Tool/model：Claude Code
- Task or question：Boss 和敵人在 `update` 裡會發射子彈（`projectiles.push_back`），而 World 同時正在用範圍 for 走訪 `projectiles`。
- Relevant files/functions：`World::update`、`World.h` 的 `newProjectiles`
- Our prediction before asking：（請填寫）
- Important suggestion：在範圍 for 迴圈中對同一個 `vector` 做 `push_back`，可能觸發重新配置記憶體，讓迭代器失效（未定義行為）。改成先放進 `newProjectiles` 緩衝區，迴圈結束後再合併；死亡物件只標記 `alive = false`，統一在 `cleanup()` 刪除。
- What we accepted, rejected, or changed：接受。
- Verification performed and result：`--shots` 自動巡覽跑完 Chronos 戰（大量子彈）沒有當機；結束碼 0。
- What we learned or still do not know：（請填寫）

### Interaction 3：用實際截圖找出畫面錯誤

- Tool/model：Claude Code
- Task or question：建立 `ChronoEcho.exe --shots` 自動截圖巡覽，逐張檢查畫面。
- Relevant files/functions：`ShotTour.cpp`、`HUD.cpp`、`Boss::draw`、`World::updateCamera`、`EndingScene::draw`
- Our prediction before asking：（請填寫）
- Important suggestion：截圖發現了 6 個問題並修正：
  1. Chronos 的暫時圖裁切範圍錯誤，把旁邊的劍也裁進來（48 × 32 改成 32 × 32）。
  2. 教學提示框擋住畫面中央的主角。
  3. Boss 血條和任務文字重疊。
  4. Boss 戰鏡頭看不到 Boss（改成取兩者中點並限制偏移量，同時把 Boss 出生點移近）。
  5. 道具圖示座標指到 tileset 的空白格。
  6. 結算畫面用空白對齊數值，但字型不是等寬，所以沒對齊。
- What we accepted, rejected, or changed：全部修正後重新截圖確認。
- Verification performed and result：重新執行 `--shots`，26 張截圖人工檢查。
- What we learned or still do not know：（請填寫）

### Interaction 4：Windows 建置問題

- Tool/model：Claude Code
- Task or question：在這台電腦上用 MSYS2 的 `make` 編譯失敗（`Cannot create temporary file in C:\WINDOWS\`）。AI 產生的 `build.bat` 第一次執行時，每一行都被 cmd 拆壞。
- Relevant files/functions：`Makefile`、`build.bat`
- Our prediction before asking：（請填寫）
- Important suggestion：
  - `make` 的問題來自暫存資料夾的環境變數，所以改用 `mingw32-make`，並把 TMP/TEMP 設成 Windows 路徑。
  - `build.bat` 的問題是檔案用 LF 換行。cmd 需要 CRLF，所以把換行改成 CRLF。
  - 另外讓 `build.bat` 不依賴 make，直接呼叫 g++。
- What we accepted, rejected, or changed：接受。
- Verification performed and result：用只含 `C:\Windows\System32` 的 PATH 執行 `build.bat test`，結果是 310 passed, 0 failed（當時的測試數；之後又加了出口抵達點測試和格子圖檢查，現在是 468 項）；`build.bat` 成功產生 exe；用最小 PATH 啟動遊戲，確認 DLL 齊全。
- What we learned or still do not know：（請填寫）

### Interaction 5：把 ChatGPT 生成的動作表整合進遊戲

- Tool/model：Claude Code（Claude Opus）；圖片由使用者用 ChatGPT 生成
- Task or question：生成圖不是精確的像素格（有半透明背景霧氣、每格大小不一、特效黏在角色旁邊），要裁成遊戲能用的動畫，並讓 Boss 動畫跟著招式切換，但不能改變戰鬥判定。
- Relevant files/functions：`tools/process_generated.py`、`draw::cell`、`src/BossFrames.h`、`Boss::pickAnim`、`Effects::sprite`
- Our prediction before asking：（請填寫）
- Important suggestion：
  - 所有動畫都排成「一列一個動作、一格一張畫面」的格子圖，遊戲只用一個 `draw::cell` 畫，不引入骨架或資源系統。
  - 同一隻角色的所有格子用同一個縮放比例；浮空 Boss 用遮罩互相關（template matching）讓每格身體對齊待機第 0 格。
  - Boss 動畫只讀戰鬥狀態，不改戰鬥數值；死亡動畫交給 Effects 播放，獎勵與存檔流程不變。
- What we accepted, rejected, or changed：
  - 被推翻的做法：第一版對齊時，悖論之眼的「召喚」格在預覽圖裡往上跳了約 30 px。改成只用身體部分比對後仍然不對，放大檢查才發現原圖的召喚格**身體本來就畫得比較小**，對齊演算法無法修正大小不同。最後不用那 4 格，召喚改用同尺寸的蓄力格。
  - 熔爐守衛原本沒有獨立美術，先共用守衛動畫加偏橘色；之後使用者補生成 ART-13（同版面），改用獨立造型。召喚格也補了一張身體大小一致的 ART-11_cast，工具依身體寬度自動換算比例。
- Verification performed and result：`--preview` 逐格 contact sheet 人工檢查；新增 `testAtlases`（PNG 寬高 vs. 格數、動畫格數不越界），454 項全過；`--shots` 巡覽 30 張截圖逐張檢查，`make check`（邊界檢查模式）跑完全程，結束碼 0。
- What we learned or still do not know：（請填寫）

## Required AI audit

- AI suggestion challenged：AI 一開始寫的 `TileMap::isTallDecor` 只把 `p k t *` 當成實心裝飾，存檔終端 `S`、時間之門 `T`、告示牌 `?` 不是實心的。
- Why it appeared plausible：這三種物件要「站在旁邊按 F 互動」，看起來好像應該讓玩家走得到。而且遊戲可以正常編譯和遊玩，沒有任何錯誤訊息。
- Counterexample, diagnostic, test, or source used to evaluate it：比對地圖產生器 `tools/make_maps.py`。它把 `SOLID = "#pkt*ST?"` 當實心來驗證可達性，和遊戲本身的規則不一致。反例：玩家可以直接走進存檔終端的格子，站在機器的圖片上面；Y-sort 也會讓主角被機器的圖片蓋住。
- Defect or unsuitable assumption found：同一個規則（哪些格子是實心）在兩個地方各寫一份，而且兩份不一樣。地圖驗證通過，不代表遊戲中的碰撞一致。
- Repair or decision to reject it：
  - `isTallDecor` 加入 `S T ?`。
  - 互動判定本來就是檢查玩家周圍 3 × 3 格，所以站在旁邊仍然可以按 F。
  - 同時檢查了互動距離（最遠 22 px），從四個方向靠近都在範圍內。
- Regression test added：`tests/tests.cpp` 的 `testRealMaps` 直接用遊戲的 `TileMap::isTallDecor` 判斷實心，再對 9 張真實地圖做 BFS，檢查每個出口都走得到。以後如果有人把終端機放在唯一的通道上，測試會失敗。

## 其他被拒絕或修正的 AI 輸出（簡記）

- 主角的第一版構想是直接使用 tileset 裡的小人。它的造型容易讓人聯想到某款知名遊戲角色，有抄襲疑慮，所以改成原創的「Time Mender」。
- 第一次挑的殘影音效長度只有 0.01–0.02 秒，實際上幾乎聽不到，所以換成 `forceField_003`。
- Boss 的 `pattern` 預設是 0，會讓 Boss 一出生就立刻放第一招，所以改成 -1 代表待機。

## Accountability statement

We can explain the submitted design, ownership, tests, and failure behavior. We
understand that the demo may require an AI-free explanation or small change.

（Demo 前請確認：DEMO_GUIDE.md 第 4 節的每一題都親手做過一次。）
