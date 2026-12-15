# 🧱 feat/entities — 物件系統分支

## 分支任務
負責遊戲的**物件系統**：魚、食物、碰撞偵測、物件池。

## ⚠️ Branch 前必讀（2026-12 更新）

**請從 `develop` 最新 tip 開新分支，不要用舊的 `feat/entities` 分支**
（舊分支停在 `5b25696`，只有文件，缺少後續所有程式碼，包含 `Entity` 結構的變更）。

```bash
git checkout develop
git pull origin develop
git checkout -b feat/entities-v2   # 或任何你順手的分支名
```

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
- [ ] 配合 `isPlayer`／`isBoss`／`speedMul` 調整 AI 行為（玩家魚跳過 AI、Boss 用速度倍率）
- [ ] 更多物件類型（障礙物、特殊食物）

## 負責人
陳樂祈

## 工作流程
1. 從 `develop` tip 開新分支（見上方指令）
2. 開發、測試（`cmake -B build && cmake --build build && ./build/fish_game`）
3. 完成後更新 `PROJECT_STATUS.md` 自己那段
4. commit → 由組長 merge 回 `develop`
