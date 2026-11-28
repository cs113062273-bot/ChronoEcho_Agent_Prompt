# CHRONO ECHO — 時燼迴響｜完整開發 Prompt

## 給 Coding Agent 的執行指令（新增，原企劃在下方完整保留）

你是本專案的開發協作者。請先完整閱讀本文件、`course/Final_Project_Rules2026(3).pdf` 與課程 GitHub 的四份規範：https://github.com/htchen/I2P2_2026/tree/main/project_templates 。以課程規則為最高優先，從零以 C++ 與 Allegro 5 開發 CHRONO ECHO。以下所有章節均是開發目標，不能只交企劃、空殼、靜態畫面或未串接的功能。先完成 P0，再完成 P1、P2、P3，逐步整合成一款連續且獨立的可玩遊戲，兼顧遊戲性、原創性、視覺、音樂、效能與 Demo 可理解性。不使用遊戲模板、不複製現成遊戲，不用額外遊戲引擎。以可實際操作、可通關、可重現建置、可測試的成品為目標；所有參考圖只用於研究，不代表可直接使用於成品。尚缺素材先建立明確的素材需求清單，後續使用授權允許的素材或 AI 輔助生成；確認課程對 AI 美術的要求。保留實際 AI 互動、本人預測、驗證、缺陷修正、回歸測試與 ownership map，不得捏造本人完成的工作或測試結果。開發者須能逐段理解並在 AI-free Demo 現場修改。完成程式後提供建置、操作、測試、架構與 Demo 指南。不要把規劃分數冒充實際評分，也不要把未完成的功能標記成已完成。

## 強制執行補充：美術素材取得、ChatGPT 交接與品質驗收（優先於原企劃中的素材取得方式）

原企劃的所有遊戲功能、美術目標、角色設計、素材數量、參考圖及評分要求仍然保留。以下調整的是**素材取得與製作流程**，不是降低品質或刪減功能。若目前資料夾已有實作，先審查現有程式與素材、修復缺陷並保留可用模組，不要因原企劃寫著「從零開發」而把現有成果全部重寫。任何現有素材均須重新驗收，不能因已有檔案就視為完成。

### A. 三種素材取得方式與分工

| 素材 | 優先方式 | 備用方式／整合要求 |
|---|---|---|
| 主角完整 Sprite Sheet | 搜尋高品質、可合法修改的成熟動畫素材 | 找不到合適素材時交由 ChatGPT 生成設定圖與分批動畫，再人工檢查及修整 |
| 8 種敵人 Sprite Sheet | 搜尋風格一致的完整動畫素材包 | ChatGPT 生成或重新設計缺少的類型；每種敵人有清晰輪廓與動作辨識度 |
| 主要 Boss | ChatGPT 生成原創設定圖與可分層的遊戲素材 | 成熟授權素材或人工修整；用 Allegro 製作各部件動畫及攻擊特效 |
| 地圖 Tileset、環境裝飾 | 搜尋完整、同風格、同視角素材包 | ChatGPT 補足獨特地標及裝飾；切片、調色、地圖組合由 coding agent 完成 |
| NPC 立繪、主選單背景、章節插畫、結局 CG | ChatGPT 生成原創插畫 | 合法且風格匹配的素材亦可採用 |
| 武器、遺物、消耗品圖示 | 搜尋統一素材包或 ChatGPT 批量生成 | 確保尺寸、邊框、輪廓及色彩一致 |
| HUD、血條、能量條、選單、背包、商店 | Allegro 自行設計及繪製 | 適量結合授權 UI 圖片、SVG 離線輸出及自訂圖示 |
| 攻擊預警、粒子、光影、殘影、轉場 | Allegro 程式動態繪製 | 結合成熟特效 Sprite Sheet；時間軸與遊戲邏輯同步 |
| Logo | 原創 SVG 或 ChatGPT 生成 | 最終以清晰可辨識的圖形及文字呈現 |
| BGM、環境聲、技能與 UI 音效 | 搜尋合法免費音樂及音效庫 | 編輯音量、循環點及格式；不得用短促簡陋合成音冒充完整配樂 |

不要預設任何單一方法一定最好。Claude Code、Codex 或其他 coding agent 若沒有專門的高品質圖片生成能力，應負責搜尋、篩選、下載、素材後製、整合和驗收，再把缺少的原創圖片交由使用者透過 ChatGPT 生成；不可假裝已直接完成圖像生成。只有在確實具備適當的生成工具且課程允許時，才可直接生成。SVG、Pillow 及程序化繪圖適合介面、圖示、遮罩、特效與原型，不應用簡單圓形、矩形、多邊形拼出最終角色、敵人、Boss、立繪、主選單背景或主要場景。離線素材工具不得成為遊戲執行時依賴；正式遊戲只使用課程允許的 C++、Allegro 及其允許的功能。

### B. 網路素材搜尋與選擇

1. 先建立 `ART_DIRECTION.md`：統一俯視角、像素比例、色盤、光源、輪廓、陰影、材質、動畫節奏、UI 字型和各章節色彩差異。以原企劃的商業遊戲參考圖為品質方向，不複製其角色或美術。
2. 主動搜尋 itch.io、OpenGameArt、Kenney、GameDev Market、Freesound 等平台及原企劃所附來源。針對主要角色、敵人、Tileset、特效及配樂比較多個候選，不要找到第一個可用素材就停止。
3. 比較視覺品質、視角、動畫完整性、角色比例、解析度、可裁切性、透明度、風格一致性、授權及費用。優先零成本、允許課程使用與必要修改及提交的素材；任何付費項目須先得到使用者同意。
4. 實際核對個別素材的官方來源及授權，下載可用檔案而非僅提供搜尋連結。將作者、來源 URL、授權、下載日期、修改方式、歸屬標示、使用路徑記錄於 `ASSET_CREDITS.md`。參考用商業遊戲截圖與未授權圖片不得直接放入遊戲成品。
5. 若因網路、登入、授權或工具限制無法下載，明確列出阻礙及可用替代方案；不得假稱已下載或已確認授權。可合法取得且美術一致的成熟素材優先於品質不穩定的 AI 動畫。

### C. ChatGPT 圖片生成交接：由 coding agent 主動建立 ASSET_REQUESTS.md

網路上找不到適當素材，或素材雖可用但無法達到原創性及視覺品質目標時，建立一份可直接交給 ChatGPT 的 `ASSET_REQUESTS.md`。不要只寫「之後由 AI 生成」，必須為每一個尚缺素材寫出可直接執行的完整英文生成 Prompt。先確立整體 Style Guide 與主角設定圖，再製作同一角色的其他影格；不得將彼此風格不相容的圖片混用。

每項生成需求至少包含：

- 唯一 ID、優先級、素材名稱、用途及對應角色／場景／程式模組。
- 完整英文圖片生成 Prompt、必要的參考圖片（本地路徑或來源連結）、統一美術風格、角色造型與世界觀、配色、視角及構圖。
- 期望輸出尺寸、長寬比、透明背景要求、留白、物件完整性；不得假設生成工具一定能精準輸出指定像素，必要時由 coding agent 後製。
- 若為 Sprite Sheet，列出每格尺寸、行列數、方向、動作順序、影格數、錨點、腳底基線、攻擊方向、動畫播放時間及透明邊界要求。分成小批次一致的影格或動作，不要求生成工具一次可靠地產出 80 格連續動畫；如無法保持一致，改用成熟授權動畫、分層動作或人工修整。
- 輸出檔名、素材暫存路徑、最終遊戲相對路徑、裁切／去背／縮放／切片／調色方法、使用該素材的程式介面，以及實際畫面驗收標準。
- 目前狀態：`NEEDS_GENERATION`、`RECEIVED`、`PROCESSING`、`INTEGRATED` 或 `VERIFIED`；每次更新均依實際情況標示。

將同類素材整理為生成批次，提供一份可直接複製給 ChatGPT 的完整交接指令，附上必要的參考圖和角色設定圖清單。優先處理影響全局的主角、地圖風格、Boss 及主選單，其次 NPC、CG 和圖示。不要讓使用者逐張自行研究如何下 Prompt。若一批有多張圖，清楚列出應分別輸出的圖像數量及檔名。圖片生成後，由使用者把圖片檔案放入約定路徑或提供給 coding agent；不得假設 Claude 和 ChatGPT 自動共用聊天或本地檔案。

原企劃中列出的 AI 輔助生成素材數量仍是設計目標，但取得方式可以依品質比較改為合法網路素材或混合製作。課程對 AI 美術的具體限制尚須確認；保留生成紀錄、來源及修改紀錄，若尚未確認，標註為待確認，不把 AI 美術的允許性當成已獲助教核准的事實。

### D. 後製、整合與驗收

- Coding agent 不必等待全部圖片生成才能開發核心遊戲。先建立穩定的素材介面、尺寸與檔名規格，可使用清楚標記的暫時素材，但禁止將 Placeholder 標記為已完成的最終美術。
- 收到圖片後，自主完成裁切、去背、等比例縮放、像素風格使用 nearest-neighbor、動畫切片、角色錨點統一、必要的調色與打包；保留原始圖及合法來源紀錄。
- 遊戲中確認人物與地圖的像素密度、Y-sort、腳底對齊、碰撞盒、攻擊範圍、動畫連續性及敵我辨識。避免圖像拉伸、背景殘留、相鄰影格串色、比例跳動和混雜畫風。高解析插畫可用於 UI、立繪與劇情，不強制與地圖採同一像素解析度。
- 所有章節須有不同但統一的場景裝飾、環境光、可辨識路徑、危險提示、完整配樂及音效；避免只有方格地板和整面單調牆壁。
- 真正建置並啟動遊戲，在可用環境中擷取主選單、五個場景、戰鬥、Boss、時間殘影、商店、背包及結局的實際畫面，逐項檢查視覺品質與遊戲性。用實際畫面而非概念圖作為驗收證據。若無 GUI 或建置環境，明確標示無法驗證的項目及重現步驟，不捏造截圖、FPS、通關或測試結果。
- 維護 `ASSET_MANIFEST.md` 或等價清單，記錄每個素材的來源、檔案、尺寸、動畫規格、完成狀態與驗收結果。所有暫時素材、缺少的素材與待確認授權均列為未完成。
- 美術不是唯一目標：同步修復關卡可達性、殘影回放、Boss 機制、存檔、操作與數值平衡，確保完整遊戲可通關。對現有程式先重現問題再修正並補回歸測試；避免為了視覺而破壞清晰的 OOP 架構及 Demo 可理解性。

執行順序：現況審查 → 統一美術方向 → 搜尋與比較素材 → 下載合法可用素材 → 產出 ChatGPT 交接清單 → 並行修復及開發遊戲 → 收圖與後製 → 實際整合及遊玩驗收 → 依缺陷持續優化。交付時清楚區分已驗證、待驗證與待生成，不得用美術原型或功能數量冒充滿分成品。


> 圖片說明：本 Markdown 保留原企劃的全部文字內容與圖片位置。課程範例使用原 PDF 頁面，時間殘影 SVG 為使用者提供的原圖；其餘商業遊戲截圖為重新搜尋的參考圖（外部 Markdown 圖片網址），其他情境圖保留原搜尋描述與連結，供 agent 找圖或生成，並非原聊天圖片位元組。外部圖片未離線下載。互動 UI、圖表改為靜態 Markdown 或圖示，原有資訊保留。另見 `references/IMAGE_SOURCES.md`。

---

我會先逐頁核對評分規則與老師展示的遊戲範例，再檢查 GitHub 模板有哪些題材，最後從商業遊戲的玩法、美術和實作難度反推一份原創企劃，不以模板為開發起點。

# 一、先確認老師到底想要什麼作品

我看完了 21 頁的 Final Project Rules，包含前面展示遊戲的圖片。**我建議完全不使用遊戲模板，從空白的 C++／Allegro 5 專案開始開發，也不做塔防。**

## 老師展示的遊戲範例

PDF 第 2～10 頁展示了以下類型的遊戲：

### Stardew Valley
![Stardew Valley](references/course-page-02.png)

經營、探索、NPC 互動

### 回合制 RPG
![回合制 RPG](references/course-page-03.png)

角色、技能、戰鬥系統

### 太鼓達人
![太鼓達人](references/course-page-04.png)

節奏、音樂、動畫回饋

### Hollow Knight: Silksong
![Hollow Knight: Silksong](references/course-page-05.png)

動作、探索、精緻美術

### 俯視角射擊
![俯視角射擊](references/course-page-06.png)

戰鬥、移動、道具

### Balatro／UNO
![Balatro／UNO](references/course-page-07.png)

卡牌、策略、組合機制

### 彈幕射擊
![彈幕射擊](references/course-page-08.png)

敵人設計、彈幕、特效

### Super Mario Bros.
![Super Mario Bros.](references/course-page-09.png)

平台跳躍、關卡設計

### 開放世界動作遊戲
![開放世界動作遊戲](references/course-page-10.png)

自由移動、場景與互動

以上是依 PDF 圖片辨識出的遊戲或遊戲類型，參考圖不一定與原投影片完全相同。

老師列舉的範圍非常廣，甚至連卡牌、音樂遊戲、農場經營都有。這代表我們完全沒有必要受限於模板提供的遊戲架構。

## 正式評分標準

**25% 學期總成績 +5% Bonus**

| 評分 | 比重 |
|---|---:|
| 遊戲性 | 15% |
| 音樂美術 | 7% |
| Proposal | 3% |
| Creativity（加分） | 3% |
| 半成品展示（加分） | 2% |

尤其要注意以下規則：

| 行為 | 官方規定 |
|---|---|
| 成品與模板非常相似 | 直接 0 分 |
| 使用模板的美術、音樂、字型 | 評分較低 |
| 使用其他班級或網路遊戲模板 | 禁止 |
| 使用網路上的現成遊戲 | 禁止 |
| 抄襲 | 0 分 |
| 未使用 OOP | 違反規則 |
| 使用 Allegro、C++ 以外的開發框架 | 違反規則 |
| Demo 無法證明是自己寫的 | 影響評分 |
| Proposal 未交 | 整組 0 分 |
| Proposal 遲交或非 PDF | 整組分數打八折 |
| 實際成果與 Proposal 差異過大 | 扣分 |

[Final_Project_Rules2026(3).pdf](course/Final_Project_Rules2026%283%29.pdf)

另外，第 18 頁特別強調：**並非做出越多投影片列舉的事項，分數就越高，而是由助教主觀評價。** 因此我們要做的是一款真正好玩、有完整核心玩法、視覺統一、操作流暢的遊戲，而不是拼湊幾十個功能的課堂作業。

塔防並沒有被 PDF 明文禁止，但考慮到模板相似度的風險，以及你希望作品有明顯的差異化，我會直接排除這個方向。

# 二、GitHub 裡還有一個非常重要的規定

我實際讀取了你提供的 GitHub `project_templates` 目錄。它目前包含四份規範文件，而不是四款遊戲的原始碼。

| 官方文件 | 要求 |
|---|---|
| [AI_USAGE.md](https://github.com/htchen/I2P2_2026/blob/main/project_templates/AI_USAGE.md) | 記錄 3～5 次重要 AI 互動、驗證、修正與學習成果 |
| [DEMO_GUIDE.md](https://github.com/htchen/I2P2_2026/blob/main/project_templates/DEMO_GUIDE.md) | 個人 Demo 不得使用 AI，需現場修改、編譯及驗證程式 |
| [ARCHITECTURE_OWNERSHIP_MAP.md](https://github.com/htchen/I2P2_2026/blob/main/project_templates/ARCHITECTURE_OWNERSHIP_MAP.md) | 說明程式架構、物件所有權、生命週期、資料流 |
| [PROJECT_CHECKLIST.md](https://github.com/htchen/I2P2_2026/blob/main/project_templates/PROJECT_CHECKLIST.md) | 乾淨建置、編譯警告、邊界測試、回歸測試、AI 使用紀錄 |

**AI 輔助開發是被允許的。** 但 Demo 時你必須能在沒有 AI 和外部網路的情況下：

- 解釋指定的函式或子系統。
- 追蹤資料流、控制流程與物件所有權。
- 解釋測試失敗或編譯錯誤。
- 解釋為什麼選擇某個資料結構。
- 現場完成小型程式修改，重新編譯並驗證。

因此，這款遊戲可以設計得非常華麗，但底層程式架構必須保持直觀。沒有必要引入 ECS、複雜的 Template Metaprogramming、自製腳本引擎等會增加 Demo 難度的架構。

# 三、市場調研：什麼類型最適合拿高分？

如果以遊戲性、美術表現、創意、開發成本、Demo 難度綜合考量，我會這樣排序。以下是針對本課程的主觀適配度評估，不是助教公布的分數。

| 遊戲類型 | 遊戲性上限 | 美術上限 | 實作難度 | 推薦度 |
|---|---:|---:|---:|---:|
| 原創機制＋俯視角動作 RPG | 10 | 10 | 7 | 9.8/10 |
| 橫向動作冒險／類銀河戰士 | 10 | 10 | 8 | 9.3/10 |
| Roguelike 卡牌策略 | 10 | 9 | 6 | 8.9/10 |
| 時間操控解謎 | 9 | 9 | 6 | 8.8/10 |
| 農場經營 RPG | 9 | 9 | 8 | 8.3/10 |
| 音樂節奏遊戲 | 8 | 9 | 6 | 8.1/10 |
| 純彈幕射擊 | 8 | 9 | 5 | 7.9/10 |
| 傳統回合制 RPG | 8 | 9 | 7 | 7.8/10 |
| 傳統平台跳躍 | 7 | 9 | 6 | 7.5/10 |
| 3D 開放世界 | 10 | 10 | 10 | 4.0/10 |

我最推薦的是：**俯視角動作 RPG × 時間殘影 × 環境解謎 × Boss 戰。**

這種組合有足夠的技術深度，但不需要真的開發 3D 引擎，也不需要製作一個規模龐大的開放世界。

## 值得參考的商業遊戲

### **Hyper Light Drifter**
![Hyper Light Drifter 戰鬥截圖](https://images.cgames.de/images/gamestar/287/hyper-light-drifter-02_2748376.jpg)

參考高質感像素美術、廢墟世界觀、場景構圖、衝刺戰鬥。作為整款遊戲的主要視覺參考。[Steam](https://store.steampowered.com/app/257850/Hyper_Light_Drifter/)

### **CrossCode**
![CrossCode 解謎截圖](https://cdn.staticneo.com/ew/d/d6/Crosscode_Magnetic_Attraction_1.jpg)

參考戰鬥與環境解謎的結合、機關、元素技能、地圖設計。[Steam](https://store.steampowered.com/app/368340/CrossCode/)

### **Hades**
![Hades 戰鬥截圖](https://d28jzcg6y4v9j1.cloudfront.net/media/social/articles/2022/12/15/hades_09-dec-2019_01.jpg)

參考攻擊手感、技能升級三選一、房間獎勵，以及角色對話介面。

### **The Last Clockwinder**
![The Last Clockwinder 分身截圖](https://cdn.cloudflare.steamstatic.com/steam/apps/1755100/ss_2c8e3a0ab88599ca8d456bc9f7dd992eb81eaed0.1920x1080.jpg?t=1697640668)

參考記錄玩家行為，再由分身重複執行的核心機制。這是可以轉化為 C++ 資料結構的特色玩法。[Steam](https://store.steampowered.com/app/1755100/The_Last_Clockwinder/)

### **Timelie**
![Timelie 截圖](https://shared.fastly.steamstatic.com/store_item_assets/steam/apps/1150950/ss_661fb533f76387cd8fea03f79684dc37084493a5.1920x1080.jpg?t=1669958187)

參考時間操控、潛行機關與時間軸 UI。[Steam](https://store.steampowered.com/app/1150950/Timelie/)

### **Into the Breach**
![Into the Breach 截圖](https://cdn.mos.cms.futurecdn.net/FGpkYAjWKu23RPSSea6EnU-970-80.png)

參考敵人攻擊預警，讓玩家可以預判、閃避、反擊，而不是盲目承受傷害。

### **Katana ZERO**
![Katana ZERO 截圖](https://1.bp.blogspot.com/-dRk-smUyMz0/YUbz7aFqQWI/AAAAAAABgL0/VnVyUUwsm-Ecfz2uIRSUklePcH52IQmOACLcBGAsYHQ/s1280/Katana_Zero_%2528PC%2529_07.jpg)

參考高速斬擊、時間效果、霓虹光影與極具辨識度的戰鬥演出。

### **UNSIGHTED**
![UNSIGHTED 截圖](https://twinfinite.net/wp-content/uploads/2018/11/tina.jpg?fit=1000%2C523)

參考機械文明、科幻世界觀、探索，以及有限時間所帶來的策略抉擇。

### **Hollow Knight: Silksong**
![Hollow Knight: Silksong Boss 截圖](https://www.gamespark.jp/imgs/p/XDbCbghKzVCeRs9WXItNCQoLUAcGBQQDAgEA/1025354.jpg?zoom=spacing)

參考 Boss 多階段攻擊、環境敘事、角色動作及受擊回饋。

### **Balatro**
![Balatro 截圖](https://cdn.mos.cms.futurecdn.net/7XhFiLvHowWdxVmUNLTxKk-1200-80.jpg)

參考道具之間的連鎖效果、數值成長、卡片動畫及具有辨識度的升級介面。

不是把這十款遊戲的功能全部塞進去，而是分別取用它們最成功的設計原理，再設計一套自己的核心規則、角色、地圖、敵人及程式架構。

# 四、最終企劃：CHRONO ECHO — 時燼迴響

![替代參考圖：Hyper Light Drifter atmospheric neon teal ancient futuristic ruins pixel art landscape](https://miro.medium.com/v2/resize%3Afit%3A1400/0%2AwOThObi3TnVXSs4w.jpg)

[原參考圖搜尋：Hyper Light Drifter atmospheric neon teal ancient futuristic ruins pixel art landscape](https://www.google.com/search?tbm=isch&q=Hyper+Light+Drifter+atmospheric+neon+teal+ancient+futuristic+ruins+pixel+art+landscape)
![替代參考圖：UNSIGHTED pixel art cyberpunk overgrown futuristic city top down](https://twinfinite.net/wp-content/uploads/2018/11/tina.jpg?fit=1000%2C523)

[原參考圖搜尋：UNSIGHTED pixel art cyberpunk overgrown futuristic city top down](https://www.google.com/search?tbm=isch&q=UNSIGHTED+pixel+art+cyberpunk+overgrown+futuristic+city+top+down)
![替代參考圖：Hyper Light Drifter massive ancient machine boss fight pixel art](https://images.cgames.de/images/gamestar/287/hyper-light-drifter-02_2748376.jpg)

[原參考圖搜尋：Hyper Light Drifter massive ancient machine boss fight pixel art](https://www.google.com/search?tbm=isch&q=Hyper+Light+Drifter+massive+ancient+machine+boss+fight+pixel+art)

*美術方向參考，非實際成品截圖。*

| 項目 | 設定 |
|---|---|
| 英文名稱 | CHRONO ECHO |
| 中文名稱 | 時燼迴響 |
| 類型 | 2D Action RPG、時間解謎、動作冒險 |
| 視角 | 俯視角 2.5D 視覺表現，底層仍為 2D |
| 美術 | 高精細像素藝術、科幻廢墟、霓虹光影 |
| 遊戲模式 | 單人劇情冒險 |
| 遊戲長度 | 30～45 分鐘，設計目標 |
| 開發框架 | C++、Allegro 5 |
| 開發方式 | 從零實作，不使用遊戲模板 |
| 特色機制 | 記錄並重現過去的自己，與不同時間的自己並肩戰鬥 |

## 4.1 世界觀

人類曾建造一座利用時間能量運作的城市，卻因為核心失控，使整座城市的時間陷入破碎。部分區域永遠停留在繁榮時期，部分區域已成為廢墟，失控的機械守衛則徘徊於其中。

玩家操控最後一名時間修復者，利用能夠保存過去行為的裝置，探索城市、修復時間核心、拯救倖存者，最終決定城市的命運。

## 4.2 核心特色：時間殘影系統

這是我認為最值得投入時間開發的功能，也是整款遊戲區別於普通打怪 RPG 的地方。

![時間殘影系統原圖](references/echo-combat-original.svg)

### 一名玩家，兩個時間軸

**01. 記錄**

記錄最近 5 秒的移動、攻擊與技能。

**02. 召喚**

生成半透明的時間分身。

**03. 協同**

分身重演動作，玩家可以自由行動。

例如 Boss 有兩個能量護盾，必須同時攻擊才能破壞。玩家先攻擊左邊的護盾，召喚時間殘影重現攻擊，自己再跑到右邊攻擊。兩個時間軸合作後，Boss 進入破防狀態。

同樣的機制可以用於解謎：兩個開關相距很遠，必須同時踩住；利用殘影引開敵人；本體和殘影共同施放技能形成連鎖傷害。

**程式實作並沒有想像中複雜。** 每個遊戲更新週期保存主角的位置、朝向、動畫狀態及攻擊事件，再讓 `Echo` 物件依序讀取這些資料即可。不需要真的倒轉整個遊戲世界。

# 五、完整遊戲內容

## 5.1 五大場景

### **Chapter 0 — 最後庇護所**
![替代參考圖：pixel art futuristic safe haven cozy workshop terminal blue golden lighting top down game environment](https://steamcdn-a.akamaihd.net/steamcommunity/public/images/clans/11885669/2780780946c13a0c5f7fcb7a7355723d20d14ad2.jpg)

[原參考圖搜尋：pixel art futuristic safe haven cozy workshop terminal blue golden lighting top down game environment](https://www.google.com/search?tbm=isch&q=pixel+art+futuristic+safe+haven+cozy+workshop+terminal+blue+golden+lighting+top+down+game+environment)

主城、NPC、商店、武器升級、任務、訓練場、劇情開場。玩家每次完成區域後可以返回這裡。

### **Chapter 1 — 沉寂之城**
![替代參考圖：beautiful pixel art overgrown abandoned science fiction city ruins top down game environment turquoise](https://miro.medium.com/v2/resize%3Afit%3A1400/0%2AwOThObi3TnVXSs4w.jpg)

[原參考圖搜尋：beautiful pixel art overgrown abandoned science fiction city ruins top down game environment turquoise](https://www.google.com/search?tbm=isch&q=beautiful+pixel+art+overgrown+abandoned+science+fiction+city+ruins+top+down+game+environment+turquoise)

基礎戰鬥、巡邏機器人、時間開關、隱藏寶箱。第一個 Boss 為重裝機械守衛。

### **Chapter 2 — 禁忌實驗室**
![替代參考圖：pixel art underground futuristic abandoned laboratory purple glowing machinery top down game](https://img.itch.zone/aW1hZ2UvMjQyODgzMC8xNDM3OTQ3OC5qcGc%3D/original/BYvR14.jpg)

[原參考圖搜尋：pixel art underground futuristic abandoned laboratory purple glowing machinery top down game](https://www.google.com/search?tbm=isch&q=pixel+art+underground+futuristic+abandoned+laboratory+purple+glowing+machinery+top+down+game)

雷射障礙、移動機關、雙重開關、敵人追蹤系統。正式將時間殘影融入關卡。

### **Chapter 3 — 熔火工廠**
![替代參考圖：pixel art futuristic industrial factory lava orange glowing foundry top down video game environment](https://clan.fastly.steamstatic.com/images/44666338/9a107af2dda9a624cc78ea4e88415cdaa4983ffd.gif)

[原參考圖搜尋：pixel art futuristic industrial factory lava orange glowing foundry top down video game environment](https://www.google.com/search?tbm=isch&q=pixel+art+futuristic+industrial+factory+lava+orange+glowing+foundry+top+down+video+game+environment)

傳送帶、週期性火焰、爆炸裝置、重裝敵人、機械 Boss，要求玩家靈活組合技能。

### **Final Chapter — 時間核心**
![替代參考圖：pixel art cosmic futuristic ancient mechanical temple floating ruins giant glowing time core game environment](https://media.pxlart.com/88c51626-intricate-sci-fi-pixel-art-of-an-alien-megastructure-compressed.jpg)

[原參考圖搜尋：pixel art cosmic futuristic ancient mechanical temple floating ruins giant glowing time core game environment](https://www.google.com/search?tbm=isch&q=pixel+art+cosmic+futuristic+ancient+mechanical+temple+floating+ruins+giant+glowing+time+core+game+environment)

浮空廢墟、三階段最終 Boss、時間殘影聯合攻擊、劇情結局與通關統計。

這些是同一款遊戲的連續章節，而不是五個獨立小遊戲，符合課程規則。

## 5.2 主角戰鬥系統

### **普通攻擊**
![替代參考圖：pixel art cyan energy sword slash effect game sprite](https://img.itch.zone/aW1hZ2UvNjk0MzIxLzM5Mzc5ODAuZ2lm/original/zPcSmj.gif)

[原參考圖搜尋：pixel art cyan energy sword slash effect game sprite](https://www.google.com/search?tbm=isch&q=pixel+art+cyan+energy+sword+slash+effect+game+sprite)

三段連擊，最後一段具有擊退效果。

### **瞬間衝刺**
![替代參考圖：pixel art top down dash afterimage blue trail effect](https://1.bp.blogspot.com/-dRk-smUyMz0/YUbz7aFqQWI/AAAAAAABgL0/VnVyUUwsm-Ecfz2uIRSUklePcH52IQmOACLcBGAsYHQ/s1280/Katana_Zero_%2528PC%2529_07.jpg)

[原參考圖搜尋：pixel art top down dash afterimage blue trail effect](https://www.google.com/search?tbm=isch&q=pixel+art+top+down+dash+afterimage+blue+trail+effect)

短暫無敵、冷卻時間、殘影動畫。

### **時空震盪**
![替代參考圖：pixel art energy blast circular cyan shockwave spell effect](https://gaming-cdn.com/images/products/12927/screenshot/there-is-no-light-enhanced-edition-pc-game-steam-wallpaper-1.jpg?v=1696495827)

[原參考圖搜尋：pixel art energy blast circular cyan shockwave spell effect](https://www.google.com/search?tbm=isch&q=pixel+art+energy+blast+circular+cyan+shockwave+spell+effect)

範圍傷害、擊退敵人、消耗能量。

### **時間殘影**
![替代參考圖：pixel art magical blue time clone ghost translucent character effect](references/echo-combat-original.svg)

[原參考圖搜尋：pixel art magical blue time clone ghost translucent character effect](https://www.google.com/search?tbm=isch&q=pixel+art+magical+blue+time+clone+ghost+translucent+character+effect)

重現過去五秒的行為。

### **完美格擋**
[原參考圖搜尋：pixel art gold energy shield parry effect sprite game](https://www.google.com/search?tbm=isch&q=pixel+art+gold+energy+shield+parry+effect+sprite+game)

在敵人命中前的短暫時間內格擋，可反擊並回復能量。

### **時間裂解**
![替代參考圖：pixel art purple time stop magical clock field game visual effect](https://i.imgur.com/jmgVh4A.gif)

[原參考圖搜尋：pixel art purple time stop magical clock field game visual effect](https://www.google.com/search?tbm=isch&q=pixel+art+purple+time+stop+magical+clock+field+game+visual+effect)

終極技能，使周圍敵人短暫減速。

## 5.3 敵人與 Boss

敵人不能只是換圖片、改血量。每一種都應有不同的行為模式。

| 敵人 | 行為 |
|---|---|
| 巡邏者 | 沿固定路線移動，發現玩家後追擊 |
| 追獵者 | 追蹤玩家、蓄力衝刺 |
| 哨兵 | 維持距離、遠程射擊 |
| 重裝守衛 | 正面防禦，背後為弱點 |
| 自爆機械 | 靠近玩家後倒數爆炸 |
| 相位刺客 | 短暫消失、重新出現攻擊 |
| 修復無人機 | 為附近敵人恢復血量 |
| 時間異常體 | 發射減速彈幕 |

規劃三隻主要 Boss：

### **The Warden — 鐵獄守衛**
![替代參考圖：giant ancient armored mechanical guardian boss pixel art top down game](https://twinfinite.net/wp-content/uploads/2018/11/tina.jpg?fit=1000%2C523)

[原參考圖搜尋：giant ancient armored mechanical guardian boss pixel art top down game](https://www.google.com/search?tbm=isch&q=giant+ancient+armored+mechanical+guardian+boss+pixel+art+top+down+game)

重擊、衝鋒、環形衝擊波。玩家需要掌握閃避時機與破防反擊。

### **The Paradox — 悖論之眼**
[原參考圖搜尋：floating futuristic mechanical eye laser boss purple pixel art game](https://www.google.com/search?tbm=isch&q=floating+futuristic+mechanical+eye+laser+boss+purple+pixel+art+game)

旋轉雷射、召喚分身、雙重護盾。玩家必須運用時間殘影破壞護盾。

### **Chronos — 時間主宰**
[原參考圖搜尋：majestic cosmic clockwork celestial mechanical final boss cyan gold pixel art](https://www.google.com/search?tbm=isch&q=majestic+cosmic+clockwork+celestial+mechanical+final+boss+cyan+gold+pixel+art)

三階段 Boss，包含大範圍彈幕、地面預警、限時破防及場景變化，最後觸發劇情演出。

敵人 AI 使用簡單的 FSM（有限狀態機），而不是難以理解的行為樹或機器學習。

![敵人 FSM](references/enemy-fsm.svg)

*敵人狀態機簡圖；任何存活狀態在 HP 歸零時都可以進入 Dead。*

## 5.4 RPG 成長系統

| 系統 | 設計內容 |
|---|---|
| 武器 | 能量劍、脈衝槍、重型能量刃 |
| 遺物 | 12 種特殊被動能力 |
| 屬性 | HP、Energy、Attack、Defense、Speed |
| 貨幣 | Chrono Shards，用於購買與升級 |
| 商店 | 消耗品、武器、遺物、能力升級 |
| 道具欄 | 道具資訊、稀有度、裝備切換 |
| 升級 | 戰鬥經驗、等級提升、能力三選一 |
| 任務 | 主要劇情＋NPC 支線 |
| 圖鑑 | 敵人、Boss、道具、收集進度 |
| 存檔 | 本地存檔、Continue、章節 Checkpoint |
| 成就 | 無傷擊敗 Boss、收集遺物、完成隱藏任務 |
| 結局 | 依核心修復及倖存者救援狀況產生不同結局 |

遺物的設計可以參考 Balatro 的連鎖效果。例如：

| 遺物 | 效果 |
|---|---|
| Echo Battery | 增加殘影持續時間 |
| Phantom Blade | 提升殘影攻擊傷害 |
| Fractured Clock | 降低技能冷卻 |
| Golden Circuit | 完美格擋時恢復能量 |
| Phase Engine | 增加衝刺次數 |
| Bloodless Core | 低血量時提高攻擊力 |
| Quantum Lens | 提升遠程攻擊範圍 |
| Resonance Crystal | 本體與殘影同時命中時觸發爆炸 |

設計重點在於不同裝備可以改變玩家的戰鬥策略，而不只是增加 10% 攻擊力。

# 六、視覺與 UI/UX 設計

## 6.1 遊戲畫面概念

![遊戲 HUD 與場景配置示意](references/hud-concept.svg)

*自製 HUD 與遊戲場景配置示意，最終以精緻素材替換。*

## 6.2 統一美術規範

![配色](references/palette.svg)

| 背景 | 環境 | 時間 | 主角 | 敵人 | 異常 |
|---|---|---|---|---|---|
| `#0B1821` | `#263D46` | `#78F4DF` | `#E9B76F` | `#EF849C` | `#B49AEB` |

- 視窗：1280 × 720，內部像素場景可使用 640 × 360 再等比例放大。
- 地圖：32 × 32 pixel tiles。
- 主角：48 × 48 或 64 × 64 pixel sprites。
- Boss：128 × 128 至 256 × 256 pixel sprites。
- 人物立繪：高解析度原創插畫。
- UI：自行設計，不直接使用其他遊戲的 HUD。
- 動畫：移動、待機、攻擊、衝刺、受擊、死亡。
- 渲染：目標穩定 60 FPS。

## 6.3 需要製作的 UI

### **主選單**
[原參考圖搜尋：cinematic futuristic pixel art video game main menu ruined sci fi city elegant minimalist typography](https://www.google.com/search?tbm=isch&q=cinematic+futuristic+pixel+art+video+game+main+menu+ruined+sci+fi+city+elegant+minimalist+typography)

Start、Continue、About、Settings、Exit。

### **背包與裝備**
[原參考圖搜尋：pixel art action RPG futuristic inventory equipment UI dark teal game interface](https://www.google.com/search?tbm=isch&q=pixel+art+action+RPG+futuristic+inventory+equipment+UI+dark+teal+game+interface)

道具圖示、裝備欄、屬性比較。

### **能力升級**
[原參考圖搜尋：Hades game upgrade three boon selection cards UI](https://www.google.com/search?tbm=isch&q=Hades+game+upgrade+three+boon+selection+cards+UI)

三選一介面、稀有度光效、卡片動畫。

### **劇情對話**
[原參考圖搜尋：pixel art futuristic game NPC dialogue portrait visual novel dialog box interface](https://www.google.com/search?tbm=isch&q=pixel+art+futuristic+game+NPC+dialogue+portrait+visual+novel+dialog+box+interface)

NPC 立繪、逐字動畫、選項及任務提示。

### **世界地圖**
[原參考圖搜尋：futuristic dark cyberpunk RPG world map interface connected glowing nodes game UI](https://www.google.com/search?tbm=isch&q=futuristic+dark+cyberpunk+RPG+world+map+interface+connected+glowing+nodes+game+UI)

章節解鎖、探索進度、任務標記。

### **結算畫面**
[原參考圖搜尋：stylish futuristic game mission complete victory stats screen UI](https://www.google.com/search?tbm=isch&q=stylish+futuristic+game+mission+complete+victory+stats+screen+UI)

通關時間、擊殺數、傷害、死亡次數、收集率、Restart。

## 6.4 戰鬥特效

以下功能大多不需要大量美術素材，用 Allegro 的圖形繪製、透明度混合、粒子和時間控制就能實現，而且 Demo 時非常容易展現。

| 特效 | 實作原理 | 難度 |
|---|---|---|
| 攻擊停頓 Hitstop | 暫停部分戰鬥更新數個 frame | 低 |
| 螢幕震動 | 改變 Camera offset | 低 |
| 受擊閃白 | Sprite tint | 低 |
| 衝刺殘影 | 保存位置並逐漸降低透明度 | 低 |
| 傷害數字 | 浮動文字物件 | 低 |
| 火花粒子 | 粒子位置、速度、生命週期 | 低 |
| 攻擊預警 | 半透明圓形、扇形或矩形 | 低 |
| 場景光暈 | 透明光照貼圖與混合模式 | 中 |
| Boss 登場 | Camera 移動、文字、音效 | 中 |
| 時間扭曲 | 色彩疊加、殘影、粒子減速 | 中 |
| 動態地面光影 | 光照 Bitmap 疊加 | 中 |
| 場景轉場 | Fade in/out | 低 |

這些就是非常高投資報酬率的功能。程式容易理解，但能明顯提升作品的完成度和視覺衝擊力。

# 七、素材庫

我會採取**免費授權素材打底＋原創角色及關鍵畫面**的方式。盡量不花錢，也避免整款遊戲出現不同來源的美術風格混雜問題。

## 7.1 可以直接取得的免費素材

### **SciFi Dungeon Tileset**
[原參考圖搜尋：Thetra00 SciFi DungeonTileset 16x16 0x72Like itch io asset pack](https://www.google.com/search?tbm=isch&q=Thetra00+SciFi+DungeonTileset+16x16+0x72Like+itch+io+asset+pack)

科幻地板、牆壁、地圖基礎素材。CC0。

[素材下載](https://thetra00.itch.io/scifi-dungeontileset-thretra00)

### **Kenney Particle Pack**
[原參考圖搜尋：Kenney particle pack game sprites smoke sparks lights particles](https://www.google.com/search?tbm=isch&q=Kenney+particle+pack+game+sprites+smoke+sparks+lights+particles)

煙霧、光點、爆炸、攻擊粒子。

[素材下載](https://kenney.nl/assets/particle-pack)

### **Kenney UI Pack — Sci-Fi**
[原參考圖搜尋：Kenney UI pack sci-fi game interface asset](https://www.google.com/search?tbm=isch&q=Kenney+UI+pack+sci-fi+game+interface+asset)

按鈕、面板及科幻介面元素，可重新配色組合。

[素材下載](https://kenney.nl/assets/ui-pack-sci-fi)

其他已找到的素材資源：

| 素材 | 用途 | 來源 |
|---|---|---|
| Sci-fi Sounds | 雷射、機械、能量技能 | [Kenney](https://kenney.nl/assets/sci-fi-sounds) |
| Impact Sounds | 命中、碰撞、重擊 | [Kenney](https://kenney.nl/assets/impact-sounds) |
| Interface Sounds | 選單、購買、升級 | [Kenney](https://kenney.nl/assets/interface-sounds) |
| Dark Sci-Fi Audio Pack | 5 首環境音樂與 UI 音效 | [OpenGameArt](https://opengameart.org/content/dark-sci-fi-audio-pack) |
| 科幻俯視角地圖 | 城市、工廠、實驗室 | [itch.io](https://itch.io/game-assets/free/tag-pixel-art/tag-science-fiction/tag-tileset/tag-top-down) |
| 科幻角色 | NPC、機器人、敵人 | [itch.io](https://itch.io/game-assets/free/tag-characters/tag-science-fiction/tag-top-down) |
| CC0 俯視角素材 | 場景、道具、人物 | [itch.io](https://itch.io/game-assets/assets-cc0/free/tag-top-down) |
| CC0 Music | Boss、探索、結局音樂 | [OpenGameArt](https://opengameart.org/content/cc0-music-0) |
| Oxanium | 科幻標題字型 | [Google Fonts](https://fonts.google.com/specimen/Oxanium) |
| Space Grotesk | UI 內文字型 | [Google Fonts](https://fonts.google.com/specimen/Space+Grotesk) |

Kenney 的科幻及打擊音效，以及 Dark Sci-Fi Audio Pack 都有 CC0 授權。其他集合型網站則要逐項確認個別素材的授權。

## 7.2 之後自行繪製或由 AI 輔助生成的素材

這些素材會直接決定作品的辨識度，因此不建議直接使用市售遊戲的既有角色。

| 素材 | 目標數量 | 製作方式 |
|---|---:|---|
| 主角完整 Sprite Sheet | 1 套，約 80 frames | AI 輔助＋人工修整 |
| 敵人 Sprite Sheet | 8 種 | AI 輔助＋人工修整 |
| Boss Sprite Sheet | 3 套 | AI 輔助＋分層動畫 |
| NPC 角色立繪 | 5 張 | AI 輔助生成 |
| 武器圖示 | 6 張 | AI 輔助生成 |
| 遺物圖示 | 12 張 | AI 輔助生成 |
| 消耗品圖示 | 8 張 | AI 輔助生成 |
| 主選單背景 | 1 張 | AI 輔助生成 |
| 章節插畫 | 5 張 | AI 輔助生成 |
| 結局插畫 | 2 張 | AI 輔助生成 |
| Logo | 1 套 | 原創設計 |
| HUD | 1 套 | Allegro 自行繪製 |
| 地圖裝飾物 | 30～50 種 | 免費素材＋原創 |
| 技能特效 | 10～15 種 | 程式繪製＋素材 |

AI 生成 Sprite Sheet 時，最需要注意的是不同影格的角色比例、裝備、配色和姿勢一致性，不能直接生成完就使用。主角應先確立角色設定圖，再製作所有動作。

# 八、程式架構：控制 Demo 難度

不建議整個專案寫成上萬行無法理解的程式。可以將複雜度主要放在關卡、美術素材、敵人參數和遊戲機制組合上，讓底層邏輯保持精簡。

```text
ChronoEcho/
├── main.cpp
├── core/
│   ├── Game.cpp
│   ├── Game.h
│   ├── Input.h
│   ├── AssetManager.h
│   └── AudioManager.h
├── scenes/
│   ├── Scene.h
│   ├── MenuScene.cpp
│   ├── PlayScene.cpp
│   └── EndingScene.cpp
├── entities/
│   ├── Entity.h
│   ├── Player.cpp
│   ├── Enemy.cpp
│   ├── Boss.cpp
│   ├── Echo.cpp
│   └── Projectile.cpp
├── systems/
│   ├── EchoRecorder.cpp
│   ├── CombatSystem.cpp
│   ├── Collision.cpp
│   ├── TileMap.cpp
│   ├── Inventory.cpp
│   ├── QuestSystem.cpp
│   └── SaveSystem.cpp
├── graphics/
│   ├── Animation.cpp
│   ├── Camera.cpp
│   ├── ParticleSystem.cpp
│   └── HUD.cpp
├── assets/
└── tests/
```

這只是架構規劃，實際檔案應補齊對應的 headers，並隨開發需求調整。

## 8.1 OOP 架構

![OOP 架構圖](references/oop-architecture.svg)

*核心管理與繼承關係示意；正式 ownership map 另行記錄實際所有權。*

主要概念只需要掌握 Class、Inheritance、Polymorphism、Composition、vector、enum、struct、RAII 和基本指標管理。

## 8.2 最有創意的機制，反而可以寫得很簡單

時間殘影只需要保存一組類似這樣的資料：

```cpp
struct EchoFrame {
    float x;
    float y;
    int direction;
    int animationFrame;
    bool attack;
    bool skill;
};
```

```cpp
class EchoRecorder {
private:
    std::deque<EchoFrame> frames;

public:
    void record(const EchoFrame& frame) {
        frames.push_back(frame);

        if (frames.size() > 300) {
            frames.pop_front();
        }
    }

    std::deque<EchoFrame> snapshot() const {
        return frames;
    }
};
```

固定每秒更新 60 次，300 筆資料就是最近五秒。

召喚時將這些資料複製給 `Echo`，之後每個遊戲更新週期重播一筆。

這樣助教問你為什麼使用 `deque`、怎麼限制記憶體、怎麼修改殘影持續時間、怎麼處理資料不足五秒等問題，你都能清楚回答。

上述只是概念示例，正式版還要處理場景切換時清除歷史、攻擊事件去重、殘影傷害與死亡等行為。

Allegro 本身已經提供 Timer、Event、Bitmap、Audio、Primitives 等必要 API，不需要額外的遊戲引擎。[Allegro 5 reference manual](https://liballeg.org/a5docs/trunk/)

# 九、逐項對應評分要求

| 官方評分項目 | CHRONO ECHO 對應功能 |
|---|---|
| 主選單 | Start、About、Exit、Continue |
| 開始畫面 | 劇情開場、操作教學 |
| 結束畫面 | Game Over、Victory、Ending |
| Restart | 重試關卡及新遊戲 |
| 可操控角色 | 時間修復者 |
| 道具、裝備、技能 | 武器、遺物、主動技能 |
| 計量 | HP、Energy、EXP、貨幣 |
| 互動 | 戰鬥、NPC、任務、寶箱、機關 |
| 移動 | 自由移動、衝刺、敵人導航 |
| 場景移動 | 主城、不同區域與 Boss 房 |
| 主角技能動畫 | 攻擊、殘影、格擋、時間裂解 |
| 場景特效 | 光照、粒子、傳送、時間扭曲 |
| 道具 UI | 背包、稀有度、屬性比較 |
| 商店 UI | 買賣、升級 |
| 任務 UI | 主線、支線、任務提示 |
| NPC 立繪 | 原創角色與劇情對話 |
| 音樂 | 各章節、Boss、選單、結局音樂 |
| 音樂暫停、音量 | Settings、Pause |
| 2.5D 移動特色 | Y-sort、遮擋、陰影、景深感 |
| 角色精細度 | 原創 Sprite Sheet 與立繪 |
| 動畫炫炮度 | Hitstop、粒子、殘影、Boss 演出 |
| 遊戲豐富度 | 探索、戰鬥、解謎、成長 |
| 整體流暢度 | 60 FPS、輸入回饋、完整轉場 |
| OOP | Scene、Entity、各系統 Class |
| 半成品展示 | 主角移動、攻擊、死亡、殘影 |
| Demo | 可解釋架構、現場修改、測試 |

按照這個規格開發，課程列出的評分方向都有對應設計，但仍然需要實際完成、平衡與打磨，才能爭取滿分。

# 十、開發計畫

以 11 月 27 日開始、12 月 22 日最早 Demo 日期為基準。

**規劃時程（非官方繳交截止日）**

| 工作 | 日期 |
|---|---|
| 核心框架與操作 | 11/27–11/29 |
| 戰鬥與殘影系統 | 11/29–12/3 |
| 地圖、敵人與機關 | 12/2–12/7 |
| RPG 與 NPC 系統 | 12/5–12/10 |
| Boss 與完整劇情 | 12/8–12/13 |
| 美術、音樂、UI | 11/30–12/16 |
| 測試、平衡、優化 | 12/14–12/19 |
| Demo 演練 | 12/19–12/21 |

時間軸：11/27、12/5、12/13、12/21。

開發優先順序必須分級，避免還在製作商店動畫時，核心戰鬥根本還沒完成。

| 優先級 | 功能 |
|---|---|
| P0 必須完成 | 基本框架、戰鬥、時間殘影、地圖、場景轉換、完整首尾 |
| P1 高分核心 | 三個戰鬥區域、Boss、技能升級、環境解謎、完整美術與音樂 |
| P2 完成度 | 商店、NPC、支線、背包、存檔、特效、結算 |
| P3 額外擴充 | 多重結局、圖鑑、成就、挑戰模式、更多武器與隱藏區域 |

**有一件事不能照你說的盡量畫大餅：正式 Proposal。** 因為 PDF 第 16 頁明確表示，少做會扣分，與 Proposal 差異太大也會扣分。因此內部企劃可以極度豐富，但正式 Proposal 應以有把握完成的 P0～P1 為主，納入經評估能完成的 P2 功能，P3 則保留為額外擴充目標。PDF 也沒有列出 Proposal 和半成品影片的實際截止日，仍需確認課程公告。

# 十一、Demo 準備

最終必須確保你能在不用 AI 的情況下完成以下操作。

## Demo 能力檢查表

0/10

- [ ] 修改主角的血量、攻擊力及移動速度
- [ ] 新增一種道具或修改技能傷害
- [ ] 修改敵人的攻擊距離與冷卻時間
- [ ] 將時間殘影從五秒改成七秒
- [ ] 解釋 deque、vector 的用途及選擇理由
- [ ] 解釋碰撞偵測與敵人 FSM
- [ ] 解釋 Bitmap、Audio 與遊戲物件的所有權
- [ ] 現場從乾淨環境編譯執行
- [ ] 展示測試與邊界案例
- [ ] 完成 3～5 筆真實 AI 使用紀錄與 AI audit

實作期間就應該同步維護架構文件、測試與 AI 使用紀錄，而不是在 Demo 前一天才試圖理解整份程式。

---

# 十二、最終評估

| 項目 | 設計目標 |
|---|---:|
| 遊戲性 | 10/10 |
| 視覺表現 | 10/10 |
| 創意 | 10/10 |
| 音樂音效 | 10/10 |
| 內容豐富度 | 10/10 |
| 與模板差異化 | 10/10 |
| 課程評分覆蓋率 | 10/10 |
| 預估實作難度 | 7.5/10 |
| 預估 Demo 難度 | 5/10 |

**我會選 CHRONO ECHO，而不是單純複製 Hollow Knight、Hades 或 Stardew Valley。**

這個方案的優勢在於，真正有特色的時間殘影機制可以同時支撐戰鬥、解謎、Boss 設計及劇情。視覺上可以做到接近精緻獨立遊戲的方向，但底層依然是你能理解的 C++ OOP、資料結構、碰撞偵測、有限狀態機與 Allegro API。

目前交付的是完整的設計方向、功能規劃、素材連結及架構，尚未實作遊戲或下載素材。上述滿分是開發目標，不是實際評分結果；尤其八種敵人、三隻 Boss 和完整美術的工作量不小，應優先把時間殘影與第一個完整關卡做到極高品質，再擴充其他內容。
