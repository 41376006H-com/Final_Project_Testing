# 🎨 feat/art — 美術／繪圖分支

## 分支任務
負責**美術與繪圖**：renderer 層、sprite、動畫、背景。

## 🎯 v0.4 衝刺任務（2026-12-19，細節與參數見 `docs/SPRINT_v0.4.md`）

- [x] **選魚預覽貼圖**：`draw_select()` 佔位色塊換成實際魚貼圖（`assets/sprites/fish_*.png`），保留選取框與名稱；預覽魚加游動擺動動畫（✅ 完成：新增 `renderer_draw_fish_preview()`，五張預覽卡各自相位擺動；貼圖缺失退回色塊）
- [x] **Boss 貼圖**：移除深紅佔位色塊，改用 **`assets/sprites/boss_1.png`～`boss_4.png`**（✅ 已產出：各 128×128、朝右、透明背景，原創繪製，供 Boss 關卡 5/10/15/20）。Boss 體型 ×2 繪製要正確（✅ 完成：繪製約 112px＝一般魚兩倍，含擺動與朝向翻轉；`spawn_boss()` 以 `skinId` 存 Boss 編號——**跨分支接線，需知會 entities／game-logic 負責人**；貼圖缺失退回深紅色塊）
- [x] **玩家魚視覺標記**：玩家魚頭頂加**小箭頭標記**（已定案；✅ 完成：黃色向下三角形）
- [ ] **障礙物繪製**：岩石／海草／氣泡柱——**重用 `assets/sprites/` 既有 Kenney 素材**（`background_rock_a/b.png`、`background_seaweed_*.png`、`bubble_*.png`），尺寸依 SPRINT 第五節表格（⏳ 繪製 API `renderer_draw_obstacle()` 已就緒：岩石 60×60、海草 40×100 搖曳、氣泡柱 30×80，位置雜湊固定貼圖、缺圖退回色塊；**尚無呼叫端**——等待 feat/entities 的 `ENTITY_OBSTACLE` 型別合併後由 `renderer_draw_entity()` 接上）
- [x] 新中文 UI 字串由 codepoint 自動產生腳本保證，**不需手動補表**（✅ 完成：CMake `gen_font_codepoints` 目標於建置時自動產生 `include/font_codepoints.h`）

**Acceptance**：獨立編譯通過；選魚畫面與 Boss 為貼圖、玩家魚一眼可辨、障礙物有繪製。
⚠️ 障礙物型別依賴 feat/entities（合併順序 entities → art）；等待期間可先用佔位色塊。

## 🎯 延伸更新（2026-12-20）— 可愛卡通風魚

- [x] **程序化卡通魚**：小魚從 Kenney 貼圖改為程序化圖形繪製（圓潤身體＋大眼＋腮紅＋微笑、柔和粉彩配色）；選魚預覽與遊戲內魚共用同一繪製函式，視覺一致
- [x] **FishSkin 魚皮表（7 種）**：0 藍波波／1 圓橘／2 翠玉／3 粉圓／4 紅龍＝可選魚；5 亮黃／6 薰衣草＝野生魚限定；每種含 body／belly／fin／accent 四色＋spots 旗標
- [x] **一皮＝一種熱帶魚**（同卡通風格、不同魚種體型與花紋）：0 藍波波＝標準圓身＋背部圓斑、1 圓橘＝天使魚（高身＋燕尾＋中高背鰭）、2 翠玉＝小丑魚（扁長身＋三道白直紋）、3 粉圓＝圓盤魚（高圓身＋大扇尾）、4 紅龍＝獅子魚（長身＋深色橫帶＋背棘＋底鬚、無側鰭）、5 亮黃＝刺Tail魚（圓身＋高背鰭＋圓斑）、6 薰衣草＝孔雀魚（小身＋大扇尾＋三色彩斑）
- [x] **體型略大**：繪製尺寸 56 → 66px（大於碰撞盒 40×20，維持「繪製大於碰撞」慣例）
- [x] **朝向鏡射**：朝左＝水平鏡射幾何（偏移 dx×(-1)、旋轉角×(-1)），兩方向皆完整；搖尾巴、胸鰭拍動每隻魚相位不同步
- [x] **選魚畫面魚名稱**（使用者確認）：藍波波、圓橘、翠玉、粉圓、紅龍；各名稱顯示於所屬卡片正下方置中——修復原本 `renderer_draw_text_centered()` 全螢幕置中導致五個名稱重疊在畫面中央的 bug，新增 `renderer_draw_text_centered_at()` API；並修正 CMake `font_codepoints.h` 的 DEPENDS（原只依賴產生腳本，新增中文字串時字型表不會重新產生）
- [x] **兩個繪圖 bug 修復**（本機 Intel UHD／OpenGL 3.3 實證）：
  - 背面剔除預設啟用、只繪製「視覺逆時針」繞向，且水平鏡射會翻轉繞向 → 新增 `draw_tri_fixed()` 以叉積自動修正繞向，所有三角形皆走此函式
  - `Color` 初始值必須寫滿四個值：只寫三個時 C 會把 alpha 零初始化為 0 → 全透明不可見（`FISH_SKINS` 最初因此「只剩眼睛腮紅可見」）

**Acceptance**：獨立編譯通過；選魚預覽與遊戲內魚皆為完整卡通魚、朝左朝右皆完整、Boss 不變。（✅ 使用者實測確認）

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
