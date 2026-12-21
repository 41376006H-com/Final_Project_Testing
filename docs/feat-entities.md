# 🧱 feat/entities — 物件系統分支

## 分支任務
負責遊戲的**物件系統**：魚、食物、碰撞偵測、物件池。

## 🎯 v0.4 衝刺任務（2026-12-19，細節與參數見 `docs/SPRINT_v0.4.md`）

- [ ] **障礙物型別**：`Entity` 新增 `obstacleType`（岩石／海草／氣泡柱；欄位標註「來源分支：feat/entities」，沿用 `foodType` precedent）
- [ ] **碰撞規則**：魚撞障礙物→減速（×0.4、0.8s）或反彈（速度反向 ×0.5）；不可穿牆、不可卡死；食物穿過障礙物
- [ ] **生成規則**：每關開始生成（數量 3＋關卡數、上限 10），不隨時間增生
- [ ] **物件池**：沿用池化機制，確認容量足夠
- [ ] **AI 感知**：魚的 AI 需看到並繞行障礙物（AI 魚不撞死在原地）

**Acceptance**：獨立編譯通過；魚會繞障礙物、玩家撞擊有減速／反彈回饋、無卡死或穿牆。
⚠️ 參數以 `docs/SPRINT_v0.4.md` 第五節為準（✅ 已確認）。

## ⚠️ 開始工作前必讀（2026-12-19 更新）

**v0.3 已發版。`feat/entities` 已快進到 `develop` 最新 tip（含 v0.3 全部內容），直接抓取並切換：**

```bash
git fetch origin
git checkout feat/entities
```

新分支以最新 `develop` 為基礎，已包含 `Entity` 結構的所有變更與本文件。

### `Entity` 結構已被 feat/game-logic 修改（`include/entity.h`）

新增 4 個欄位，物件系統的 AI／更新邏輯需要配合：

| 欄位 | 型別 | 意義 |
|------|------|------|
| `isPlayer` | `bool` | 玩家操控的魚：**跳過 AI**、由滑鼠控制、吃到食物**才計分** |
| `isBoss` | `bool` | Boss 魚：體型大、速度快，吃到食物**不計分** |
| `skinId` | `int` | 魚外觀 ID（0~4 對應五種可選貼圖；`-1`＝隨機） |
| `speedMul` | `float` | AI 追逐速度倍率（Boss／高關卡用；`1.0`＝原速） |

另外 `entity.h` 新增了兩個常數：
- `ENTITY_PLAYER_FISH_SPEED`（140.0f）：玩家魚最大速度
- `ENTITY_PLAYER_ACCEL`（6.0f）：玩家魚加速平滑係數

## 🔧 v0.4 障礙物系統 — 實作交接

### 起點與範圍
- **起點**：`develop` tip（含 v0.3 全部內容）；`feat/entities` 已快進到此 tip。
- **範圍**：只改 `include/entity.h`、`src/entity.c`（必要時 `src/physics.c`）。
  **不要動** `renderer.c`（繪製屬 feat/art）、`game.c`／`main.c`（接線屬 feat/game-logic）。
- **跨分支需求**用「需知會負責人」註解標記（沿用 `isPlayer`／`foodType` 的 precedent）。

### `Entity` 結構現況（`include/entity.h`，動工前務必詳讀）
`Entity` 已累積多分支欄位，障礙物要**新增**而非重寫：

| 區塊 | 欄位 | 來源分支 |
|------|------|----------|
| 通用 | `type`、`x/y`、`vx/vy`、`width/height`、`active`、`aiTimer` | 地基 |
| game-logic | `isPlayer`、`isBoss`、`skinId`、`speedMul`、`facing`、`facingY`、`slowTimer` | feat/game-logic、feat/art |
| entities（v0.3） | `senseRadius`、`foodType`、`attractAll`、`reactTimer` | feat/entities |

**障礙物要新增的欄位／型別（本輪工作）：**
- `EntityType` 列舉新增 `ENTITY_OBSTACLE`（岩石／海草／氣泡柱可再用 `obstacleType` 細分，或各自獨立型別，依你判斷）。
- 新增 `int obstacleType`（岩石／海草／氣泡柱；命名與註解沿用 `foodType` precedent，標註「來源分支：feat/entities」）。
- 撞擊計時器可**重用既有 `slowTimer` 模式**（毒餌減速已有計時器先例），或新增專用欄位，但需在註解寫明。

### 障礙物任務細節（對應 SPRINT 三.1）
1. **型別**：至少岩石、海草、氣泡柱三種；尺寸依第五節表格。
2. **碰撞規則**：魚（含玩家）撞到→短時間減速（×0.4、0.8s）或反彈（速度反向 ×0.5）；**不可穿牆、不可卡死**；食物不受影響（穿過障礙物，避免死局）。
3. **生成規則**：每關開始生成（位置固定或緩慢漂移），**不隨時間增生**；數量依關卡線性成長（3＋關卡數、上限 10）。
4. **物件池**：沿用既有池化機制（`EntityPool` free-index stack），確認 `ENTITY_POOL_CAPACITY`（目前 128）足夠容納魚＋食物＋障礙物。
5. **AI 感知**：`entity_update_ai()` 需「看到」障礙物並繞行，讓 AI 魚不撞死在原地；感知半徑沿用 v0.3（200～320px、Boss 420px），不另調。

### 參數（以 `docs/SPRINT_v0.4.md` 第五節為準，✅ 已確認）
| 參數 | 預設值 |
|---|---|
| 障礙物數量（每關） | 3＋關卡數（上限 10） |
| 障礙物尺寸 | 岩石 60×60、海草 40×100、氣泡柱 30×80 |
| 撞擊減速 | ×0.4、持續 0.8s（沿用毒餌減速計時器模式） |
| 撞擊反彈 | 速度反向 ×0.5 |
| 食物與障礙物交互 | 食物穿過障礙物（不卡住，避免死局） |
| AI 感知半徑 | 沿用 v0.3（200～320px、Boss 420px），不另調 |

### 獨立編譯驗證（每支分支必須可獨立建置、執行）
```bash
cmake -B build && cmake --build build && ./build/fish_game
```
不得依賴其他分支尚未合併的變更；障礙物可先用佔位色塊（繪製由 feat/art 接手）。

## 相關檔案
- `include/entity.h` / `src/entity.c` — 物件結構與更新
- `include/physics.h` / `src/physics.c` — 碰撞偵測

## 任務清單
- [x] Entity 通用結構（位置、速度、尺寸、active 旗標）
- [x] 魚（游動）與食物（下沉）的初始化與更新
- [x] AABB 碰撞偵測
- [x] 物件池最佳化（避免頻繁掃描 active 旗標）
- [x] 魚的 AI：追逐最近食物、隨機游動
- [x] 配合 `isPlayer`／`isBoss`／`speedMul` 調整 AI 行為（玩家魚跳過 AI、Boss 用速度倍率）
- [x] 特殊食物（`foodType`／`attractAll` 欄位已上 develop）
- [ ] 障礙物（v0.4 任務，見上方衝刺任務與「v0.4 障礙物系統 — 實作交接」）

## 負責人
陳樂祈

## 工作流程
1. `git fetch origin && git checkout feat/entities`（分支已由組長快進到 develop 最新 tip）
2. 開發、測試（`cmake -B build && cmake --build build && ./build/fish_game`）
3. 完成後更新 `PROJECT_STATUS.md` 自己那段
4. commit → 由組長 merge 回 `develop`

> **Git 操作一律由組長／使用者執行**（`checkout`／`commit`／`push`／`merge`／`tag`）；agent 只修改檔案。