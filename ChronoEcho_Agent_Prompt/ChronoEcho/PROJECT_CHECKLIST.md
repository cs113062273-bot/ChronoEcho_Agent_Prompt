# Project Milestone Checklist（最終版）

打勾代表「已經做到，而且有證據」。沒打勾的都附上原因和下一步。最後檢查日期：2026-11-29。

## Scope and design

- [x] The requested behavior and non-goals are stated.
  - 行為：見 README.md 的「功能」和 PROMPT.md 企劃。
  - 不做的事：不用遊戲引擎、不用網路功能、不寫自己的 template、正式遊戲不依賴 Python。
- [x] Affected files and interfaces are identified before implementation.
  - 見 ARCHITECTURE_OWNERSHIP_MAP.md 的元件表和「修改影響範例」。
- [x] Ownership, borrowing, lifetime, and failure behavior are documented.
  - 見 ARCHITECTURE_OWNERSHIP_MAP.md 第 3 節（含初始化失敗、素材缺少、壞存檔、更新中刪除或新增物件）。
- [x] The change is small enough to test and review independently.
  - 邏輯模組（TileMap、Progress、Items、EchoRecorder）不依賴 Allegro，可以單獨測試。

## Build and verification

- [x] The project builds from a clean checkout using documented commands.
  - `build.bat`（直接呼叫 g++）或 `make`。已用只含 System32 的 PATH 驗證過 `build.bat` 和 `build.bat test`。
- [x] Warnings are enabled and relevant warnings are resolved.
  - `-Wall -Wextra`，目前 0 個警告。
- [x] Normal, boundary, invalid, and regression cases are tested.
  - `tests/tests.cpp`：468 項全部通過。
  - 正常：存讀檔來回一致、升級、購買。
  - 邊界：容量上限、等級剛好升級、最多 9 個道具、生命強化最多 5 次。
  - 錯誤：壞存檔、沒有版本行、檔案不存在、錢不夠、非賣品。
  - 回歸：9 張真實地圖的出口可達性（AI_USAGE.md 的稽核案例）。
  - 回歸：每個出口在目的地地圖的抵達點都可以站立，而且不在出口上（避免卡牆或無限傳送）。
  - 邊界：每張格子圖（主角、NPC、Boss、遺物、道具）的 PNG 寬高符合程式假設的格數；Boss 每個動畫在 0–5 秒內算出的格子都不會超出範圍，死亡動畫停在最後一格。
- [ ] Memory-sensitive paths are checked with sanitizers or an approved tool.
  - **部分完成**：這台電腦的 MinGW GCC 沒有 AddressSanitizer（連結時找不到 `-lasan`/`-lubsan`，已實際嘗試）。
  - 替代做法：`make check` 用 `_GLIBCXX_ASSERTIONS`（遊戲）和 `_GLIBCXX_DEBUG`（測試）編譯。這會檢查 vector、deque 越界和迭代器誤用。單元測試 468 項通過；遊戲跑完整個自動巡覽（含 4 場 Boss 戰、打倒 Boss 後的獎勵與結局流程），沒有觸發任何檢查，結束碼 0。巡覽紀錄最後兩步顯示 `scene=EndingScene`，代表打倒 Chronos 後確實自動進入結局。
  - 是否接受這個替代工具，需要向助教確認。若要用真正的 ASan，可在 Linux 或 WSL 用 `-fsanitize=address,undefined` 編譯 `tests/`。
- [x] Non-graphical logic has automated tests where practical.
  - EchoRecorder、PlayerData、升級卡、商店、存讀檔、設定、TileMap 碰撞、視線、壓力板、雷射週期、BFS、真實地圖。
- [x] Graphical or tool-integrated behavior has a repeatable manual test plan.
  - `ChronoEcho.exe --shots` 自動巡覽：選單 → 劇情 → 庇護所 → 7 種介面 → 4 章地圖 → 4 隻 Boss → 遺物特效 → 打倒 Warden 看倒下動畫 → VICTORY 大字 → Boss 遺言對話 → 獎勵清單 → 打倒 Chronos 後自動進入結局 → 結算，產生 32 張截圖。
  - 人工遊玩檢查表在本文件最後面。

## AI accountability

- [ ] Predictions were recorded before significant AI assistance.
  - **需要學生本人填寫**：AI_USAGE.md 每個互動的「Our prediction before asking」欄位。
- [x] AI-produced claims and code were verified rather than trusted directly.
  - 用單元測試、實際截圖、最小 PATH 啟動測試和邊界檢查編譯來驗證（詳見 AI_USAGE.md）。
- [x] `AI_USAGE.md` records accepted and rejected suggestions.
- [x] The required AI audit contains a concrete counterexample or diagnostic.
  - 例子：S/T/? 格子的實心規則不一致，並附上回歸測試。
- [ ] Every author can explain the code and make a small AI-free modification.
  - **需要學生本人練習**：DEMO_GUIDE.md 第 4 節有 9 題現場修改練習。

## Submission

- [x] Required filenames and directory layout are correct.
  - 課程要求的 AI_USAGE.md、DEMO_GUIDE.md、ARCHITECTURE_OWNERSHIP_MAP.md、PROJECT_CHECKLIST.md 都在專案根目錄。
- [ ] Generated files, binaries, and private credentials are excluded.
  - 提交前請執行 `make clean`，並刪除以下檔案（課程如果要求附執行檔就保留）：
    - `*.dll`
    - `save.txt`、`settings.txt`
    - `screenshots/`
  - 專案中沒有任何密碼或金鑰。
- [x] Tests, ownership/architecture map, and known limitations are included.
  - 已知限制見 README.md 最後一節。
- [ ] The submitted revision or commit is recorded.
  - 目前資料夾不是 git repository。建議 `git init` 並 commit，再把 commit hash 寫進 AI_USAGE.md。

---

## 人工遊玩檢查表（需要人親自玩一次）

自動巡覽只能證明「不會當機、畫面正確」，不能證明「好玩、能通關」。
以下項目要有人實際玩過才能打勾。目前**還沒有人完整通關過**。

| # | 項目 | 狀態 |
|---|---|---|
| 1 | 新遊戲 → 和 Iris 對話 → 時間之門進第 1 章 | 待驗證 |
| 2 | 第 1 章：雙壓力板用殘影解開、打破隱藏牆、救出 Mina | 待驗證 |
| 3 | The Warden：可以擊敗，獲得獎勵並自動存檔 | 待驗證 |
| 4 | 第 2 章與 The Paradox：用殘影同時打兩個節點破盾 | 待驗證 |
| 5 | 第 3 章與 The Forge Warden：岩漿、輸送帶、炸藥桶 | 待驗證 |
| 6 | 第 4 章與 Chronos 三階段 → 結局（救齊 3 人是真結局） | 待驗證 |
| 7 | 商店購買、背包換武器、升級三選一、任務與圖鑑頁面 | 截圖已確認畫面，操作待驗證 |
| 8 | 死亡 → Retry 回到存檔點；Continue 讀檔 | 待驗證 |
| 9 | Boss Rush 從頭打到尾，結算顯示時間和評級 | 待驗證 |
| 10 | 音量設定、全螢幕切換、視窗縮放 | 待驗證 |
| 11 | 數值平衡（敵人傷害、Boss 血量、商店價格是否合理） | 待實際遊玩驗證。紙上估算見下方 |
| 12 | 實際 FPS（按 F3 顯示） | 待驗證（自動巡覽沒有記錄 FPS，**不填假數字**） |
| 13 | Boss 動畫時機：守衛落拳/衝鋒/衝擊波、悖論雷射、Chronos 地面法陣、換階段、死亡倒下 | 截圖確認部分畫面（待機、蓄力、地面法陣、暈眩、倒下），連續播放的觀感待實際遊玩 |
| 14 | 12 個遺物的觸發特效（見 ART_DIRECTION.md 5.3） | 截圖確認 Fractured Clock、Overclock Coil、Quantum Lens、Phantom Blade；其他待實際遊玩觸發 |
| 15 | 繁體中文版：主選單 Language 切換、重開遊戲後仍是中文、對話／商店／背包／圖鑑／結局沒有超框 | `--shots-zh` 32 張截圖確認選單、對話、背包、商店、圖鑑、地圖、勝利獎勵、結算；完整中文流程待實際遊玩 |
| 17 | 打倒 Boss 的流程：勝利音樂 + VICTORY（中文「挑戰成功」）→ 3 秒後 Boss 遺言對話 → 獎勵清單（碎片、經驗、遺物、升級自動選卡、補滿血），不用撿也不用選 | 截圖確認 Warden 的三個畫面（英文、中文）；升級那一行（巡覽時主角等級已經很高，沒升級）和 Paradox / Forge 的對話待實際遊玩 |
| 16 | Boss 難度下修後的手感（血量 ×0.75、Boss 戰受傷 ×0.7、破防傷害 ×2、撞牆暈眩 2.5 秒、二階段加速 1.35→1.2） | 待實際遊玩。第一版試玩回饋「Boss 太難」，數值集中在 `src/Config.h` 方便再調 |

### 數值平衡的紙上估算（從地圖檔和數值表算出來的，不是實測）

| 章節 | 敵人數 | 敵人經驗 | 敵人碎片 + 寶箱碎片 |
|---|---|---|---|
| ch1 | 17 | 162 | 116 + 40 |
| ch2 | 12 | 150 | 109 + 60 |
| ch3 | 12 | 134 | 95 + 70 |
| core | 13 | 156 | 113 + 80 |

- Boss 另外給經驗 120 / 160 / 200 / 240，碎片相同。支線獎勵另有 200 碎片。
- 全程大約 1,320 經驗。升級需求是 `30 + 20 × 等級`，所以通關時大約 **10 級**，總共 9 次三選一。
- 全程大約 1,600 碎片。商店全部買齊大約要 2,300，所以玩家需要取捨，不會全部買到。
- 起始劍的 DPS 約 42。打完第 1 章大約 3 級，攻擊力約 12–14，The Warden（650 × 0.75 ≈ 488 HP）純輸出大約 9–12 秒。實際戰鬥時間要人玩過才知道。
