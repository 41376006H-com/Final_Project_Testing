# 🎨 feat/art — 美術／繪圖分支

## 分支任務
負責**美術與繪圖**：renderer 層、sprite、動畫、背景。

## 相關檔案
- `include/renderer.h` / `src/renderer.c` — 繪圖抽象層（raylib 封裝）
- `assets/sprites/` — 圖片素材放置處

## 任務清單
- [x] renderer 繪圖抽象層（封裝 raylib）
- [x] 佔位色塊：藍＝水、橘＝魚、黃＝食物
- [ ] 取得 2D 免費素材（建議 Kenney.nl，CC0 授權）放入 `assets/sprites/`
- [ ] `LoadTexture` + `DrawTexturePro` 取代色塊
- [ ] 魚的游動動畫（sprite sheet）
- [ ] 背景圖層（水、沙底、泡泡）

## 負責人
（組員姓名）

## 工作流程
1. `git checkout feat/art`
2. 開發、測試（`cmake --build build && ./build/fish_game`）
3. 完成後更新 `PROJECT_STATUS.md` 自己那段
4. commit → merge 回 `develop`
