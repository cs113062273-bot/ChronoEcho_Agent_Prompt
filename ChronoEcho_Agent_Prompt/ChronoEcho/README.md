# CHRONO ECHO

*Echoes of a Shattered Hour* — 一款用 **C++17 + Allegro 5** 從零寫成的原創俯視角 2D 動作 RPG。
沒有使用遊戲引擎，也沒有自己寫 template。遊戲預設英文，主選單的 **Language** 可以切換成繁體中文（會記住）；程式註解和文件是繁體中文。

城市的時間在「斷裂的一小時」中凍結。你是 Time Mender，可以記錄自己最近 5 秒的行動，召喚出「時間殘影」重播那 5 秒，和過去的自己並肩作戰、一起解謎。

![主選單](screenshots/01_menu.png)

> 截圖由 `ChronoEcho.exe --shots` 從實際執行的遊戲擷取，不是概念圖。
> 角色、Boss、遺物、立繪、CG 是用 ChatGPT 生成後裁切整合的原創美術，詳見 [ASSET_MANIFEST.md](ASSET_MANIFEST.md)。

## 建置與執行（Windows）

需求：[MSYS2](https://www.msys2.org/) UCRT64，並安裝 GCC 與 Allegro：

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-allegro
```

建置：

```bat
build.bat          :: 編譯 ChronoEcho.exe，並把需要的 DLL 複製到資料夾
build.bat test     :: 編譯並執行單元測試（應顯示 468 passed, 0 failed）
run.bat            :: 執行遊戲（或直接雙擊 ChronoEcho.exe）
```

也可以在 MSYS2 終端機用 Makefile：

| 指令 | 作用 |
|---|---|
| `make` | 編譯遊戲 |
| `make test` | 編譯並跑單元測試 |
| `make dist` | 複製 DLL |
| `make check` | 用邊界檢查模式編譯，並跑自動巡覽 |
| `make clean` | 刪除編譯產物 |

除錯工具：
- `ChronoEcho.exe --shots`：自動巡覽所有地圖和介面，截圖存到 `screenshots/`。原本的存檔會先備份，結束時還原。
- `ChronoEcho.exe --shots-zh`：同上，但用繁體中文跑，截圖檔名加 `zh_`（不會改到 settings.txt 的語言設定）。
- 遊戲中按 **F12**：手動截圖。

## 操作

| 按鍵 | 動作 |
|---|---|
| WASD | 移動 |
| WASD（方向） | 決定面向和攻擊方向：A / D 轉身，攻擊朝最後一次移動的方向（滑鼠不再控制方向） |
| 左鍵 / J（按住） | 攻擊 |
| 右鍵 / K | 完美格擋（0.2 秒判定，可以反彈子彈） |
| Space / Left Shift | 衝刺（無敵） |
| Q | 時空震盪（範圍攻擊，可以打破隱藏牆） |
| **E** | **召喚時間殘影**（重播最近 5 秒） |
| R | 時間裂解（裂解值滿了才能用；敵人變慢 5 秒） |
| H | 使用修復包 |
| 1 / 2 / 3、Tab | 切換武器 |
| F | 互動、對話、確認 |
| I / L / M | 背包／任務與圖鑑／小地圖開關 |
| Esc | 暫停（設定、圖鑑、回主選單） |
| F3 | 顯示 FPS |

## 功能

- **5 個區域**：
  - The Last Sanctuary（據點）
  - The Silent City
  - The Forbidden Lab
  - The Molten Foundry
  - The Time Core
  - 另外還有 4 個 Boss 競技場，總共 9 張地圖。
- **時間殘影**：
  - 殘影會重播你的移動和攻擊，敵人也會把它當成誘餌。
  - 用法：雙壓力板解謎、同時打 Boss 的兩個護盾節點、自己和殘影同時命中時觸發「共鳴」。
- **8 種敵人**，各有自己的有限狀態機：巡邏、衝刺、遠程三連發、正面護盾、自爆、瞬移背刺、替隊友回血、減速彈幕。
- **4 場 Boss 戰**：
  - The Warden
  - The Paradox（要用殘影破盾）
  - The Forge Warden
  - Chronos（三個階段；第三階段會把自己過去發射的子彈倒轉回放）
- **RPG 系統**：
  - 3 把武器、12 個遺物、4 種道具
  - 升級三選一、商店、背包
  - 5 個主線任務和 5 個支線任務
  - 怪物圖鑑、9 個成就
  - 自動存檔、存檔點
  - 2 種結局，加上 Boss Rush 挑戰模式
- **動畫**：主角 12 格動作；4 套 Boss 動作表（待機、移動、蓄力、出招、衝鋒、範圍招式、受創、死亡），動畫跟著招式切換；12 個遺物的循環圖示和觸發特效；存檔點的時間錨、會發光的古書告示牌。
- **打擊感**：hitstop、畫面震動、白閃、傷害數字、殘像、粒子、攻擊預警、動態光源、Boss 登場演出、時間裂解濾鏡、淡入淡出。

## 專案結構

```text
ChronoEcho/
├─ src/            遊戲程式（約 8,000 行 C++）
├─ tests/          單元測試（不需要視窗）
├─ assets/         遊戲執行時讀取的素材（圖片、音樂、音效、字型、地圖）
├─ assets_src/     generated/（ChatGPT 原圖，照 ART ID 命名）、授權檔、逐格預覽、舊暫時素材備份
├─ tools/          開發用 Python 工具（遊戲本身不依賴）；make_zh.py 產生中文翻譯檔 assets/lang/zh_TW.txt
├─ docs/           MAP_FORMAT.md（地圖格式）
├─ screenshots/    實際遊戲截圖
└─ *.md            文件（見下表）
```

## 文件索引

| 文件 | 內容 |
|---|---|
| [ARCHITECTURE_OWNERSHIP_MAP.md](ARCHITECTURE_OWNERSHIP_MAP.md) | 系統流程、元件表、所有權與生命週期 |
| [DEMO_GUIDE.md](DEMO_GUIDE.md) | Demo 展示路線、必考觀念、現場修改練習 |
| [AI_USAGE.md](AI_USAGE.md) | AI 使用紀錄與稽核（部分欄位需學生本人填寫） |
| [PROJECT_CHECKLIST.md](PROJECT_CHECKLIST.md) | 課程檢查表（已完成和待完成都有標示）、人工遊玩檢查表 |
| [ART_DIRECTION.md](ART_DIRECTION.md) | 美術規格：視角、比例、色盤、動畫、UI |
| [ASSET_CREDITS.md](ASSET_CREDITS.md) | 所有素材的作者、來源、授權 |
| [ASSET_MANIFEST.md](ASSET_MANIFEST.md) | 素材完成狀態（正式、暫時、缺少） |
| [ASSET_REQUESTS.md](ASSET_REQUESTS.md) | 交給 ChatGPT 的 35 張圖片生成 Prompt |
| [docs/MAP_FORMAT.md](docs/MAP_FORMAT.md) | 地圖文字檔格式 |

## 驗證狀態

| 項目 | 狀態 | 證據 |
|---|---|---|
| 編譯（`-Wall -Wextra`） | ✅ 0 警告 | `build.bat` / `make` |
| 單元測試 | ✅ 468 / 468 | `build.bat test` |
| 9 張地圖可載入、出口可達 | ✅ | 單元測試加上 `make_maps.py` 的 BFS 檢查 |
| 全流程不當機（選單 → 4 章 → 4 Boss → 結局） | ✅ | `--shots` 自動巡覽，結束碼 0 |
| 邊界檢查模式（`_GLIBCXX_ASSERTIONS`） | ✅ 沒有觸發 | `make check` |
| 沒有 MSYS2 PATH 也能執行（DLL 齊全） | ✅ | 用只含 System32 的 PATH 啟動 |
| 實際手動通關、數值平衡 | ⏳ 待驗證 | 見 PROJECT_CHECKLIST.md 的人工遊玩檢查表 |
| 音樂、音效試聽 | ⏳ 待驗證 | 自動巡覽是靜音的 |
| 實際 FPS | ⏳ 待驗證 | 遊戲中按 F3（沒有量測過，不填數字） |
| 生成美術整合（角色、Boss、遺物、立繪、CG、Logo） | ✅ 截圖確認 | `screenshots/`、`assets_src/preview/`；實際遊玩驗收待做 |
| 格子圖尺寸與動畫格數一致 | ✅ | 單元測試 `testAtlases` |

## 已知限制

- 美術是 AI 生成（ChatGPT），是否符合課程規定還沒問過助教。
- 一般敵人仍是 tileset 的 16 px 小怪，比主角（約 21 px）小一點。
- 還沒有人完整手動通關，數值平衡可能需要調整。
- 遊戲只支援鍵盤加滑鼠，沒有手把。
- 只在 Windows 11 + MSYS2 UCRT64（GCC 15.2、Allegro 5.2.10）建置和測試過。
