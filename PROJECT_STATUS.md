# 🐟 2D 餵魚遊戲 - 開發進度追蹤

> **更新規則**：每次發版（merge 到 develop 或 release 新版本）時，
> 由該分支負責人更新自己那段。完成的項目打 ✅，並把摘要寫進「版本紀錄」表。

---

## 📌 版本紀錄

| 版本 | 日期 | 分支 | 摘要 |
|------|------|------|------|
| v0.1 | 2026-12-15 | develop | 專案骨架建立：CMake + Raylib、物件系統、遊戲邏輯、繪圖／音效佔位層、主迴圈可執行 |
| v0.2 | 2026-12-15 | develop → main | 美術貼圖（Kenney Fish Pack）、音效系統（吃食物／水花／BGM＋音量／靜音）、物件池與魚 AI、基礎遊戲邏輯整併 |

---

## 🌿 分支進度

### 🧱 feat/entities（物件系統）

- **負責人**：陳樂祈
- **目前狀態**：🔨 進行中
- **⚠️ 重要（feat/game-logic 已改 `Entity` 結構，2026-12，Branch 前務必詳讀 `include/entity.h`）**：
  - `isPlayer`：玩家操控的魚——跳過 AI、滑鼠控制、吃到食物才計分
  - `isBoss`：Boss 魚——體型大、速度快、吃食物不計分
  - `skinId`：魚外觀 ID（0~4 對應五種可選貼圖；`-1`＝隨機）
  - `speedMul`：AI 追逐速度倍率（Boss／高關卡用；1.0＝原速）
- **本次新增**：
  - [x] `Entity` 通用結構（位置、速度、尺寸、active 旗標）
  - [x] 魚（游動、撞牆反彈）與食物（下沉）的初始化與更新
  - [x] AABB 碰撞偵測（`physics.c`）
  - [x] 魚的 AI：追逐最近食物、隨機游動（`entity_update_ai()`）
  - [x] 物件池最佳化（`EntityPool`：free-index stack，spawn／回收 O(1)）
- **接下來要做**：
  - 加入更多物件類型（障礙物、特殊食物）

### 🎮 feat/game-logic（遊戲邏輯）

- **負責人**：
- **目前狀態**：🔨 進行中（第二輪：解禁全屏＋暫停＋倒數警示）
- **v0.3 第一輪（已合併 `develop`）**：
  - [x] 遊戲狀態機（MENU / SELECT / PLAYING / GAME_OVER，ENTER／SPACE 切換）
  - [x] 魚選擇畫面（5 種魚預覽，←→ 選擇、ENTER 開始）
  - [x] 20 關進度系統（每關 60 秒、獨立目標分數、分數跨關累計）
  - [x] 玩家控制魚（滑鼠／觸控板跟隨游動，加速＋最大速度限制）
  - [x] Boss 關卡（第 5／15 關小 Boss、第 10／20 關大 Boss，體型與速度遞增）
  - [x] 難度遞增（每關對手 4＋關卡數、速度隨關卡提升、關內每 10 秒補一隻競爭魚）
  - [x] 計分系統（只有玩家魚吃食物得分，每條 +10 分）
  - [x] 最高分記錄（`highscore.txt` 檔案持久化，即時存檔，破紀錄時顯示「★ 新紀錄！★」）
  - [x] 關卡通過／失敗判定（達標過關、未達標 GAME_OVER、全破畫面）
  - [x] 像素風中文字型支援（Fusion Pixel Font zh_tw 繁體字形，中文 UI 正確顯示）
- **第二輪（2026-12，進行中）**：
  - [x] 魚移動全部解禁：玩家魚可游到全視窗（上下夾在 y=0／600），AI 魚在視窗頂／底反彈
  - [x] AI 生成位置全視窗隨機（競爭魚／Boss 不再只生成於下半部）
  - [x] 暫停功能（`P`／`ESC` 切換；ESC 不再直接關窗；暫停畫面＝半透明遮罩＋提示）
  - [x] 倒數警示（最後 10 秒計時變紅＋「快時間到！」提示）
- **接下來要做**：
  - 等待下次發版（merge 到 `main` 並打 tag）
  - 與 feat/art、feat/entities 整合：選魚預覽貼圖、Boss 貼圖、玩家魚視覺標記

### 🎨 feat/art（美術／繪圖）

- **負責人**：
- **目前狀態**：✅ 已合併 `develop`（貼圖版可執行）
- **本次新增**：
  - [x] `renderer.c` 繪圖抽象層（封裝 raylib）
  - [x] 佔位色塊：藍＝水、橘＝魚、黃＝食物
  - [x] 取得 Kenney「Fish Pack」2.0（CC0）素材放入 `assets/sprites/`（含 LICENSE.txt）
  - [x] `LoadTexture` + `DrawTexturePro` 取代色塊（素材缺失時自動退回色塊）
  - [x] 魚的游動動畫：七色貼圖、依 `vx` 翻轉朝向、繞中心擺動
  - [x] 背景圖層：水漸層、沙底圖塊、岩石、海藻搖曳、上升泡泡
- **接下來要做**：
  - ~~本機建置驗證~~（已完成：`cmake -B build` ＋ `cmake --build build` 通過）
  - ~~中文字型支援~~（已由 feat/game-logic 引入像素風中文字型解決，見上）
  - 與 feat/game-logic／feat/entities 整合：選魚預覽貼圖、Boss 貼圖（待分工確認）

### 🔊 feat/audio（音效）

- **負責人**：
- **目前狀態**：✅ 完成
- **本次新增**：
  - [x] 音效素材放入 `assets/audio/`：
    - `eat.wav`：吃食物「卡滋」脆音，**真實錄製**咬薯片（BigSoundBank「Eating potato chips #2」，CC0），以 `tools/trim_wav.c` 裁剪原音 ~8.0s 處大口脆咬、轉 16-bit 並正規化
    - `splash.wav`：水花，自製合成（`tools/gen_audio.c`）
    - `bgm.wav`：背景音樂，自製合成（Cmaj7-Am7-Fmaj7-G7 悠閒和弦墊，16 秒無縫循環，無節奏脈衝）
  - [x] `audio.c` 以 `LoadSound` / `PlaySound` / `UnloadSound` 實作載入、播放、釋放
  - [x] 音量控制：`audio_set_volume()`（0.0~1.0，`SetMasterVolume`），按鍵 `-` / `=` 調整
  - [x] 靜音切換：`audio_toggle_muted()`，按鍵 `M`（靜音時停止 BGM）
  - [x] BGM 循環：`audio_update()` 每幀偵測，未播放時自動重新播放
  - [x] 食物生成時播放水花音效；UI 顯示音量／靜音狀態
- **接下來要做**：
  - [ ] 音效池化（同時多個同類音效時重疊播放）
  - [ ] 依遊戲狀態調整 BGM 音量（例如 GAME_OVER 時淡出）

---

## 📝 圖例

- 狀態：⏳ 未開始 ／ 🔨 進行中 ／ ✅ 完成
- 勾選：`[x]` 已完成 ／ `[ ]` 未完成
