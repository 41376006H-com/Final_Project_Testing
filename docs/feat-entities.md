# 🧱 feat/entities — 物件系統分支

## 分支任務
負責遊戲的**物件系統**：魚、食物、碰撞偵測、物件池。

## 🎯 v0.3 衝刺任務（2026-12-17，細節與參數見 `docs/SPRINT_v0.3.md`）

- [x] **AI 感知半徑**：`Entity` 新增 `senseRadius`（一般魚隨機 200～320px、Boss 420px）；`entity_update_ai()` 只追逐半徑內最近食物，半徑外隨機游蕩 → 解決魚群聚頂緣、飼料秒吃
- [x] **食物下沉放慢**：`vy` 50 → 35 px/s
- [x] **特殊食物基礎欄位**：`foodType`（0一般／1金／2毒／3彩虹）、食物 `attractAll` 旗標（彩虹用，AI 忽略半徑）；在 `entity.h` 標註「需知會負責人」
- [x] （順便）配合 `isPlayer`／`isBoss`／`speedMul` 調整 AI 行為（下方既有待辦）

**Acceptance**：獨立編譯通過；魚群不再堵在頂緣、每顆食物有沉入水中被爭搶的過程。

## ⚠️ 開始工作前必讀（2026-12 更新）

**組長已從 `develop` 最新 tip 開好新的 `feat/entities` 分支（舊分支已刪除）。直接抓取並切換：**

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
- [ ] 障礙物（尚未實作，留待後續版本）

## 負責人
陳樂祈

## 工作流程
1. 抓取並切換到分支（見上方指令）
2. 開發、測試（`cmake -B build && cmake --build build && ./build/fish_game`）
3. 完成後更新 `PROJECT_STATUS.md` 自己那段
4. commit → 由組長 merge 回 `develop`
