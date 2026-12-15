# 🎮 feat/game-logic — 遊戲邏輯分支

## 分支任務
負責**遊戲邏輯**：狀態機、計分、計時、主迴圈。

## 相關檔案
- `include/game.h` / `src/game.c` — 遊戲狀態與規則
- `include/entity.h` / `src/entity.c` — 物件（新增 isPlayer／isBoss／skinId／speedMul）
- `src/main.c` — 主迴圈整合
- `src/renderer.c` — 繪圖（魚配色、字型）

## 任務清單
- [x] 遊戲狀態機（MENU / SELECT / PLAYING / GAME_OVER，ENTER／SPACE 切換）
- [x] 魚選擇畫面（5 種魚預覽，←→ 選擇、ENTER 開始）
- [x] 20 關進度系統（每關 60 秒、獨立目標分數、分數跨關累計）
- [x] 玩家控制魚（滑鼠／觸控板跟隨游動，加速＋最大速度限制）
- [x] Boss 關卡（第 5／15 關小 Boss、第 10／20 關大 Boss，體型與速度遞增）
- [x] 難度遞增（每關對手 4＋關卡數、速度隨關卡提升、關內每 10 秒補一隻競爭魚）
- [x] 計分系統（只有玩家魚吃食物得分，每條 +10 分）
- [x] 最高分記錄（`highscore.txt` 檔案持久化，即時存檔）
- [x] 關卡通過／失敗判定（達標過關、未達標 GAME_OVER、全破畫面）
- [x] 像素風中文字型支援（Fusion Pixel Font zh_tw 繁體字形，中文 UI 正確顯示）

## 負責人
（組員姓名）

## 工作流程
1. `git checkout feat/game-logic`
2. 開發、測試（`cmake --build build && ./build/fish_game`）
3. 完成後更新 `PROJECT_STATUS.md` 自己那段
4. commit → merge 回 `develop`
