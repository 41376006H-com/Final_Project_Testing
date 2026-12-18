# 🎨 feat/art — 美術／繪圖分支

## 分支任務
負責**美術與繪圖**：renderer 層、sprite、動畫、背景。

## 🎯 v0.3 衝刺任務（2026-12-17，細節與參數見 `docs/SPRINT_v0.3.md`）

- [ ] **缺字方案 A：codepoint 自動產生**：`tools/gen_font_codepoints.py` 掃描 `src/`、`include/` 字串 literal 的非 ASCII 字 → 產生 `include/font_codepoints.h`；`CMakeLists.txt` 加 `add_custom_command` 每次建置自動重跑；`renderer.c` 刪除手工表（含錯誤的 0x64D4「擔」）改用產生檔
- [ ] **飄字**：`renderer_draw_float_text()`（上浮＋淡出約 1 秒），供 +10／+50／−20／×N 使用
- [ ] **粒子回饋**：吃食物時少量泡泡上升淡出
- [ ] **特殊食物配色**：金＝金色、毒＝暗紫、彩虹＝循環閃色（依 `foodType` 繪製）

**Acceptance**：獨立編譯通過；暫停畫面與「快時間到！」無缺字；新增中文字不手動補表也能顯示。
⚠️ 動 `renderer.c` 前注意 `docs/SPRINT_v0.3.md` 的「前置建議」（feat/game-logic 第二輪尚未 merge 回 develop）。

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
