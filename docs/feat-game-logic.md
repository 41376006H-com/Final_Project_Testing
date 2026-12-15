# 🎮 feat/game-logic — 遊戲邏輯分支

## 分支任務
負責**遊戲邏輯**：狀態機、計分、計時、主迴圈。

## 相關檔案
- `include/game.h` / `src/game.c` — 遊戲狀態與規則
- `src/main.c` — 主迴圈整合

## 任務清單
- [x] 遊戲狀態機（MENU / PLAYING / GAME_OVER，ENTER／SPACE 切換）
- [x] 計時器（60 秒倒數）與食物定時生成
- [x] 計分系統（每條食物 +10 分）
- [x] 主迴圈整合
- [x] 選單畫面（開始／結束／重新開始）
- [x] 難度遞增（食物生成變慢 1.5s→3.0s、魚變多 5→12）
- [x] 最高分記錄（`highscore.txt` 檔案持久化）
- [x] 像素風中文字型支援（Ark Pixel Font，中文 UI 正確顯示）

## 負責人
（組員姓名）

## 工作流程
1. `git checkout feat/game-logic`
2. 開發、測試（`cmake --build build && ./build/fish_game`）
3. 完成後更新 `PROJECT_STATUS.md` 自己那段
4. commit → merge 回 `develop`
