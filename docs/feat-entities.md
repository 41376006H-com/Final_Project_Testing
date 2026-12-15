# 🧱 feat/entities — 物件系統分支

## 分支任務
負責遊戲的**物件系統**：魚、食物、碰撞偵測、物件池。

## 相關檔案
- `include/entity.h` / `src/entity.c` — 物件結構與更新
- `include/physics.h` / `src/physics.c` — 碰撞偵測

## 任務清單
- [x] Entity 通用結構（位置、速度、尺寸、active 旗標）
- [x] 魚（游動）與食物（下沉）的初始化與更新
- [x] AABB 碰撞偵測
- [ ] 物件池最佳化（避免頻繁掃描 active 旗標）
- [ ] 魚的 AI：追逐最近食物、隨機游動
- [ ] 更多物件類型（障礙物、特殊食物）

## 負責人
（組員姓名）

## 工作流程
1. `git checkout feat/entities`
2. 開發、測試（`cmake --build build && ./build/fish_game`）
3. 完成後更新 `PROJECT_STATUS.md` 自己那段
4. commit → merge 回 `develop`
