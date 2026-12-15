# 🎨 feat/art — 美術／繪圖分支

## 分支任務
負責**美術與繪圖**：renderer 層、sprite、動畫、背景。

## 相關檔案
- `include/renderer.h` / `src/renderer.c` — 繪圖抽象層（raylib 封裝）
- `assets/sprites/` — 圖片素材放置處

## 任務清單
- [x] renderer 繪圖抽象層（封裝 raylib）
- [x] 佔位色塊：藍＝水、橘＝魚、黃＝食物
- [x] 取得 2D 免費素材（Kenney「Fish Pack」2.0，CC0）放入 `assets/sprites/`
- [x] `LoadTexture` + `DrawTexturePro` 取代色塊
- [x] 魚的游動動畫（七色貼圖、依 vx 翻轉、擺動動畫）
- [x] 背景圖層（水漸層、沙底、海藻、岩石、泡泡）
- [ ] 與 feat/game-logic／feat/entities 整合：選魚預覽貼圖、Boss 貼圖、玩家魚視覺標記

## 負責人
（組員姓名）

## 工作流程
1. `git fetch origin && git checkout feat/art`（分支已由組長從 develop 最新 tip 開好）
2. 開發、測試（`cmake -B build && cmake --build build && ./build/fish_game`）
3. 完成後更新 `PROJECT_STATUS.md` 自己那段
4. commit → 由組長 merge 回 `develop`
