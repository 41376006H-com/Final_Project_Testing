# 🧱 feat/entities — 物件系統分支

## 分支任務
負責遊戲的**物件系統**：魚、食物、碰撞偵測、物件池。

## 🎯 v0.4 衝刺任務（2026-12-19，細節與參數見 `docs/SPRINT_v0.4.md`）

- [x] **障礙物型別**：`Entity` 新增 `obstacleType`（岩石／海草／氣泡柱；欄位標註「來源分支：feat/entities」，沿用 `foodType` precedent）
- [x] **碰撞規則**：魚撞障礙物→減速（×0.4、0.8s）或反彈（速度反向 ×0.5）；不可穿牆、不可卡死；食物穿過障礙物
- [x] **生成規則**：每關開始生成（數量 3＋關卡數、上限 10），不隨時間增生
- [x] **物件池**：沿用池化機制，確認容量足夠（魚≈4＋食物＋障礙物≤10 ≪ 128）
- [x] **AI 感知**：魚的 AI 需看到並繞行障礙物（AI 魚不撞死在原地）

**Acceptance**：獨立編譯通過；魚會繞障礙物、玩家撞擊有減速／反彈回饋、無卡死或穿牆。
⚠️ 參數以 `docs/SPRINT_v0.4.md` 第五節為準（✅ 已確認）。

### 實作說明（2026-12-19 完成）

- 新增 `ENTITY_OBSTACLE` 型別與 `obstacleType`／`obstacleSlowTimer` 欄位；
  減速計時器與毒餌 `slowTimer` 獨立，避免兩種減速互相干擾。
- 新 API：`entity_spawn_obstacles()`（生成）與 `entity_obstacle_response()`（碰撞反應），
  宣告於 `entity.h`、實作於 `entity.c`，皆以「來源分支：feat/entities」標註。
- AI 閃避：`entity_ai_avoid_obstacles()` 於追逐／游蕩分支尾端疊加排斥向量，
  強度隨距離線性衰減、疊加後夾回原速度上限。
- ⚠️ **接線邊界**：兩個新 API 的呼叫點屬於 feat/game-logic 範疇（`game.c`／`main.c`），
  本分支不改動這些檔案——因此本分支可編譯、可執行，但**遊戲內暫時不會出現障礙物**，
  實際遊玩測試需等 game-logic 接線（預期中的邊界，非缺陷）。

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
- [x] 障礙物（v0.4 任務，見上方衝刺任務；2026-12-19 完成，待 game-logic 接線後遊戲內生效）

## 負責人
陳樂祈

## 工作流程
1. `git fetch origin && git checkout feat/entities`（分支已由組長快進到 develop 最新 tip）
2. 開發、測試（`cmake -B build && cmake --build build && ./build/fish_game`）
3. 完成後更新 `PROJECT_STATUS.md` 自己那段
4. commit → 由組長 merge 回 `develop`
