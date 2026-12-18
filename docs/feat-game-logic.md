# 🎮 feat/game-logic — 遊戲邏輯分支

## 分支任務
負責**遊戲邏輯**：狀態機、計分、計時、主迴圈。

## 🎯 v0.4 衝刺任務（2026-12-19，細節與參數見 `docs/SPRINT_v0.4.md`）

- [ ] **障礙物接線**：呼叫 entities 的障礙物生成與碰撞；HUD 顯示關卡修飾詞＋障礙物狀態（若有）
- [ ] **玩家撞擊回饋**：**已定案：撞障礙物中斷 Combo、分數不清零**；搭配 art 飄字與 audio 音效
- [ ] **AI 魚與障礙物**：確認 AI 魚會繞行（依賴 entities 感知擴充），必要時調整感知半徑
- [ ] **接線 art／audio 新 API**：選魚預覽貼圖、Boss 貼圖、玩家標記、BGM 音量、音效池化—all 由本分支接呼叫點
- [ ] **新中文 UI 字串**：照 v0.3 模式新增，字形靠 art 腳本

**Acceptance**：獨立編譯通過；障礙物可玩（躲、繞、撞擊回饋）；各系統接線完成。
⚠️ 本輪依賴最多：entities（障礙物型別）→ art（貼圖）→ audio（API）全部先合併（順序見 `docs/SPRINT_v0.4.md`）。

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
1. `git fetch origin && git checkout feat/game-logic`（分支已由組長快進到 develop 最新 tip）
2. 開發、測試（`cmake --build build && ./build/fish_game`）
3. 完成後更新 `PROJECT_STATUS.md` 自己那段
4. commit → merge 回 `develop`
