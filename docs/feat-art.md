# 🎨 feat/art — 美術／繪圖分支

## 分支任務
負責**美術與繪圖**：renderer 層、sprite、動畫、背景。

## 🎯 v0.4 衝刺任務（2026-12-19，細節與參數見 `docs/SPRINT_v0.4.md`）

- [ ] **選魚預覽貼圖**：`draw_select()` 佔位色塊換成實際魚貼圖（`assets/sprites/fish_*.png`），保留選取框與名稱；預覽魚加游動擺動動畫
- [ ] **Boss 貼圖**：移除深紅佔位色塊，改用 **`assets/sprites/boss_1.png`～`boss_4.png`**（✅ 已產出：各 128×128、朝右、透明背景，原創繪製，供 Boss 關卡 5/10/15/20）。Boss 體型 ×2 繪製要正確
- [ ] **玩家魚視覺標記**：玩家魚頭頂加**小箭頭標記**（已定案）
- [ ] **障礙物繪製**：岩石／海草／氣泡柱——**重用 `assets/sprites/` 既有 Kenney 素材**（`background_rock_a/b.png`、`background_seaweed_*.png`、`bubble_*.png`），尺寸依 SPRINT 第五節表格
- [ ] 新中文 UI 字串由 codepoint 自動產生腳本保證，**不需手動補表**

**Acceptance**：獨立編譯通過；選魚畫面與 Boss 為貼圖、玩家魚一眼可辨、障礙物有繪製。
⚠️ 障礙物型別依賴 feat/entities（合併順序 entities → art）；等待期間可先用佔位色塊。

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
1. `git fetch origin && git checkout feat/art`（分支已由組長快進到 develop 最新 tip）
2. 開發、測試（`cmake -B build && cmake --build build && ./build/fish_game`）
3. 完成後更新 `PROJECT_STATUS.md` 自己那段
4. commit → 由組長 merge 回 `develop`
