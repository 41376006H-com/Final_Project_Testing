# 📋 SPRINT v0.4 衝刺計劃

> **本文件是本輪任務分派依據。各分支的 agent 開始工作前，必讀本文件＋`docs/feat-<你的分支>.md`。**
> 起點：`develop`（含 v0.3 全部內容）。四支功能分支已快進到 develop 最新 tip，直接 checkout 即可開工。

---

## 一、本版目標

v0.3 已把計分／Combo／特殊食物／修飾詞／音效做完。v0.4 聚焦三件事：

1. **玩法深度**：障礙物系統（躲、繞、卡位的新變數）
2. **視覺整合收尾**：選魚預覽貼圖化、Boss 貼圖、玩家魚視覺標記（v0.2 留下的整合尾巴）
3. **技術債清理**：音效池化（同音短間隔不中斷）、BGM 依遊戲狀態調整音量

**範圍限制**：本輪不加新關卡、不改核心參數（食物下沉速度、生成間隔等沿用 v0.3 表）；新參數一律先列入本文件第五節表格，經組長確認才動工。

---

## 二、分支工作總表

| 順序 | 分支 | 本輪工作 | 主要檔案 | 依賴 |
|---|---|---|---|---|
| 1 | `feat/entities` | 障礙物物件、碰撞規則、物件池擴充 | `include/entity.h`、`src/entity.c` | 無（地基，先合併） |
| 2 | `feat/art` | 選魚預覽貼圖、Boss 貼圖、玩家魚標記、障礙物繪製 | `src/renderer.c`、`include/renderer.h` | 需 entities 的障礙物型別（可先用佔位色塊並行） |
| 3 | `feat/audio` | 音效池化、BGM 狀態音量 | `src/audio.c`、`include/audio.h` | 無（獨立） |
| 4 | `feat/game-logic` | 障礙物玩法规則、HUD 整合、各系統接線 | `src/game.c`、`src/main.c`、`include/game.h` | entities＋art＋audio 全部先合併 |

**合併順序：`entities → art → audio → game-logic`**（沿用 v0.3 理由：地基先、依賴多的最後）。

---

## 三、各分支任務細項

### 1. feat/entities — 障礙物系統

1. **障礙物型別**：`Entity` 新增 `obstacleType`（至少：岩石、海草、氣泡柱三種；欄位命名與註解沿用 `foodType` 的 precedent，標註「來源分支：feat/entities」）。
2. **碰撞規則**：魚（含玩家）撞到障礙物→短時間減速或反彈（不可穿牆、不可卡死）；食物不受影響（穿過障礙物，見第五節）。
3. **生成規則**：障礙物在每關開始時生成（位置固定或緩慢漂移），不隨時間增生；生成數量依關卡線性成長（第五節表格）。
4. **物件池**：沿用既有池化機制，確認池容量足夠（第五節表格）。
5. **AI 感知**：魚的 AI 需「看到」障礙物並繞行（至少玩家以外的 AI 魚不撞死在原地）。

### 2. feat/art — 視覺整合

1. **選魚預覽貼圖**：`draw_select()` 的佔位色塊換成實際魚貼圖（`assets/sprites/fish_*.png`），保留選取框與名稱；預覽魚可加游動擺動動畫。
2. **Boss 貼圖**：移除深紅佔位色塊，改用 **`assets/sprites/boss_1.png`～`boss_4.png`**（✅ 已產出：各 128×128、朝右、透明背景，供 Boss 關卡 5/10/15/20，見下方「素材來源」）。Boss 體型 ×2 的繪製要正確。
3. **玩家魚視覺標記**：玩家魚頭頂加**小箭頭標記**（已定案：最直覺、不遮魚身；實作時可依效果調整大小）。
4. **障礙物繪製**：岩石／海草／氣泡柱——**直接重用 `assets/sprites/` 既有 Kenney 素材**（`background_rock_a/b.png`、`background_seaweed_*.png`、`bubble_*.png`），不需新素材；尺寸依第五節表格調整。
5. **字型**：新中文 UI 字串（障礙物名稱、Boss 名稱等）由 codepoint 自動產生腳本保證，**不需手動補表**。

### 3. feat/audio — 音效池化與 BGM

1. **音效池化**：同一音效短間隔重複觸發時不中斷前一次播放（例如 Combo 連吃）；實作方式（多通道或節流）由本分支決定，Acceptance 見下。
2. **BGM 狀態音量**：PLAYING 正常音量、暫停／選單降低、GAME_OVER **淡出（已定案：0.5s 淡出後停止）**；API 需讓 game-logic 呼叫。
3. **API 文件**：新 API 寫入 `docs/feat-audio.md` 的接線指南段落，供 game-logic 使用。

### 4. feat/game-logic — 玩法整合

1. **障礙物接線**：呼叫 entities 的障礙物生成與碰撞；HUD 顯示當前關卡修飾詞＋障礙物狀態（若有）。
2. **玩家撞擊回饋**：**已定案：撞障礙物中斷 Combo、分數不清零**；搭配 art 飄字與 audio 音效。
3. **AI 魚與障礙物**：確認 AI 魚會繞行（依賴 entities 的感知擴充），必要時調整感知半徑。
4. **接線 art／audio 新 API**：選魚預覽貼圖、Boss 貼圖、玩家標記、BGM 音量、音效池化—all 由本分支接呼叫點。
5. **新中文 UI 字串**：照 v0.3 模式新增，字形靠 art 腳本。

---

## 四、合併順序與理由

`entities → art → audio → game-logic`

1. **entities 先**：障礙物是新的物件型別＋碰撞規則，art 的繪製與 game-logic 的接線都依賴它。
2. **art 次之**：貼圖整合影響所有畫面，早合併可讓 game-logic 直接接。
3. **audio 再次**：獨立性高，但 BGM 音量 API 需要 game-logic 呼叫點。
4. **game-logic 最後**：依賴最多，放最後合併衝突最少。

---

## 五、參數預設值（✅ 組長已確認，實作時以本表為準）

| 參數 | 預設值 |
|---|---|
| 障礙物數量（每關） | 3＋關卡數（上限 10） |
| 障礙物尺寸 | 岩石 60×60、海草 40×100、氣泡柱 30×80 |
| 撞擊減速 | ×0.4、持續 0.8s（沿用毒餌減速機制的計時器模式） |
| 撞擊反彈 | 速度反向 ×0.5 |
| 撞擊與 Combo | 中斷 Combo、分數不清零 |
| 食物與障礙物交互 | 食物穿過障礙物（不卡住，避免死局） |
| AI 感知半徑 | 沿用 v0.3（200～320px、Boss 420px），不另調 |
| 音效池化節流 | 同音效最小間隔 0.15s（可調） |
| BGM 音量 | PLAYING 100%、暫停／選單 40%、GAME_OVER 淡出 0.5s 後停止 |

### 素材來源（Boss 貼圖）

**✅ 已定案並產出**：`assets/sprites/boss_1.png`～`boss_4.png`（各 128×128、朝右、透明背景），供 Boss 關卡 5/10/15/20 使用。

- **產製方式**：組長提供 4 張 Anglerfish／Shark 照片（`boss_1..4.jpeg`）作為造型參考（僅參考，不放入Repo）；由本專案以 `tools/make_boss_sprite.py` 程式繪製原創貼圖（扁平卡通風、對齊 Kenney Fish Pack 風格），無第三方版權問題。對應：1=鯊魚(藍青張口)、2=鮟鱇(深紫大眼)、3=鯊魚(灰閉口)、4=鮟鱇(藍灰垂釣燈)。
- **注意**：參考照片（含帶浮水印的圖庫預覽圖）**不得 commit、不得直接使用**；`boss_1..4.png` 為原創產物，LICENSE.txt 已登記。
- **往後新增素材的通用規則**：只使用可自由使用的素材（CC0 優先；其次 CC-BY 需附註署名）。推薦站點：kenney.nl（本專案已在用其 Fish Pack）、opengameart.org、craftpix.net 免費區。格式：PNG、透明背景、約 64～128px 寬。交付：放入 `assets/sprites/` 並在 `LICENSE.txt` 補一筆來源與授權，commit 後告知 agent 檔名即可接線。

---

## 六、Agent 注意事項（必讀）

1. **Git 操作一律由組長／使用者執行**：`checkout`／`commit`／`push`／`merge`／`tag` 皆然；agent 只修改檔案（見 `AGENT.md` 開發規則 5、6）。
2. **開工前確認分支**：`git branch --show-current` 必須是你負責的 `feat/xxx`；不在對的分支就先請組長切換。
3. **只改自己分支範圍內的檔案**：例如 feat/entities 不要動 `renderer.c`；跨分支需求用「需知會負責人」註解標記（沿用 `isPlayer` 的 precedent）。
4. **每支分支必須獨立可編譯、可執行**：`cmake -B build && cmake --build build && ./build/fish_game`；不得依賴其他分支尚未合併的變更。
5. **程式碼註解與 UI 文字一律繁體中文**。
6. **參數異動需組長確認**：本文件第五節表格外的任何新參數，先提出再動工。

---

## 七、Release 流程（發版時執行）

1. 四支分支全部 merge 回 `develop` 後，在 `develop` 上完整建置＋實際啟動測試（不只是 `Built target`）。
2. 更新 `PROJECT_STATUS.md`：版本紀錄表加 v0.4 列、各分支狀態更新。
3. 回測通過後依 Release 規則：`develop → main`（`--no-ff`）＋ annotated tag `v0.4`。