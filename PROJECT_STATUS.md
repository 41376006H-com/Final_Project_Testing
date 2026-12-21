# 🐟 2D 餵魚遊戲 - 開發進度追蹤

> **更新規則**：每次發版（merge 到 develop 或 release 新版本）時，
> 由該分支負責人更新自己那段。完成的項目打 ✅，並把摘要寫進「版本紀錄」表。

---

## 📌 版本紀錄

| 版本 | 日期 | 分支 | 摘要 |
|------|------|------|------|
| v0.1 | 2026-12-15 | develop | 專案骨架建立：CMake + Raylib、物件系統、遊戲邏輯、繪圖／音效佔位層、主迴圈可執行 |
| v0.2 | 2026-12-15 | develop → main | 美術貼圖（Kenney Fish Pack）、音效系統（吃食物／水花／BGM＋音量／靜音）、物件池與魚 AI、基礎遊戲邏輯整併 |
| v0.3 | 2026-12-19 | develop → main | Combo 系統、關卡修正器、Boss 重設計、特殊食物、音效（倒數／暫停／Combo 升調／特殊食物）、AI 感知半徑與下沉深度門檻等玩法修正 |

---

## 🌿 分支進度

### 🧱 feat/entities（物件系統）

- **負責人**：陳樂祈
- **目前狀態**：🔨 進行中（v0.4：障礙物系統；細節與參數見 `docs/SPRINT_v0.4.md`、交接見 `docs/feat-entities.md`）
- **v0.4 衝刺（2026-12-19，起點＝develop tip，含 v0.3 全部內容）**：
  - [ ] 障礙物型別：`Entity` 新增 `ENTITY_OBSTACLE`／`obstacleType`（岩石／海草／氣泡柱），沿用 `foodType` precedent
  - [ ] 碰撞規則：魚撞→減速（×0.4、0.8s）或反彈（速度反向 ×0.5）；不可穿牆、不可卡死；食物穿過障礙物
  - [ ] 生成規則：每關開始生成（數量 3＋關卡數、上限 10），不隨時間增生
  - [ ] 物件池：沿用池化機制，確認容量足夠
  - [ ] AI 感知：魚的 AI 需看到並繞行障礙物（感知半徑沿用 v0.3，不另調）
  - 範圍：只改 `include/entity.h`、`src/entity.c`（必要時 `src/physics.c`）；繪製屬 feat/art、接線屬 feat/game-logic
- **⚠️ 重要（feat/game-logic 已改 `Entity` 結構，2026-12，Branch 前務必詳讀 `include/entity.h`）**：
  - `isPlayer`：玩家操控的魚——跳過 AI、滑鼠控制、吃到食物才計分
  - `isBoss`：Boss 魚——體型大、速度快、吃食物不計分
  - `skinId`：魚外觀 ID（0~4 對應五種可選貼圖；`-1`＝隨機）
  - `speedMul`：AI 追逐速度倍率（Boss／高關卡用；1.0＝原速）
- **v0.3 衝刺（2026-12，細節見 `docs/SPRINT_v0.3.md`）**：
  - [x] AI 感知半徑 `senseRadius`：一般魚初始化隨機 200～320px、Boss 固定 420px（`ENTITY_BOSS_SENSE`）；`entity_update_ai()` 只追半徑內最近食物，半徑外隨機游蕩 → 局部爭奪取代全局蜂群，解決魚群聚頂緣、飼料秒吃
  - [x] 食物下沉放慢：`vy` 50 → 35 px/s，每顆飼料有沉入水中被爭搶的過程
  - [x] 特殊食物基礎欄位：`foodType`（0一般／1金／2毒／3彩虹，預設 0）＋`attractAll` 旗標（true＝所有 AI 忽略感知半徑追逐，彩虹飼料用）；效果（計分／迴避）屬 game-logic，本輪只鋪欄位
  - [x] 配合既有欄位調整 AI：`isPlayer` 防衛性 early return、`isBoss` 執行時改用 420px 半徑、`speedMul` 維持套用
  - [x] rand 種子化抽成 `entity_seed_random()`（`senseRadius` 在 init 就要隨機，種子不能延遲到 AI 執行）
  - [x] v0.3.1 再調整（實測「飼料秒吃」後續修）：
    - 飼料水平擺動：下沉時正弦擺動（幅度 15px、角速度 1.5 rad/s、週期約 4.2 秒），淨位移為零不會飄出視窗（`main.c` 對食物無水平邊界處理，故不用等速漂移）；重用 `aiTimer` 當相位、隨機初始相位避免同步
    - 游蕩距離加遠：`ENTITY_FISH_WANDER_SPEED` 50→70、換向間隔 1~2 秒→2~4 秒（新常數 `ENTITY_FISH_WANDER_DIR_MIN／MAX`），無目標的魚掃過更大範圍
  - [x] v0.3.2 反應遲疑（實測「魚群秒搶飼料」後續修）：
    - 新常數 `ENTITY_FISH_REACT_TIME 0.4f`＋新欄位 `reactTimer`：AI 鎖定新目標後 0.4 秒內視同沒看見（維持游蕩），倒數歸零才全速追逐；失去目標時重置，下次鎖定重新遲疑
    - 調查備註：實測魚貼圖可見魚身（約 50×28px）大於碰撞盒（40×20px），碰撞必須實際重疊、不存在「隔空吃」；「秒吃」主因是飼料生成於 y=0 頂緣、附近魚 1~2 秒內即截走
  - [x] v0.3.3 下沉深度門檻（實測「頂端魚太多」後續修）：
    - 新常數 `ENTITY_AI_MIN_DEPTH 80.0f`：AI 兩個搜尋迴圈（attractAll＋感知半徑）都跳過「中心 y ＜ 80px」的新鮮飼料——頂緣變成禁止搶食區，打破「飼料生頂緣→魚聚頂緣→下一顆還是被截」的自我增強循環
    - 一般魚與 Boss 一致；玩家魚不受影響（AI 本來就 early return）；場上飼料全在門檻上方時魚自然游蕩
    - 疊加 v0.3.2 遲疑：飼料落水後約 2.7 秒（沉 80px ≈2.3s＋遲疑 0.4s）魚群才開始反應，攔截點分散在整個水層
- **v0.2 既有建設**：
  - [x] `Entity` 通用結構（位置、速度、尺寸、active 旗標）
  - [x] 魚（游動、撞牆反彈）與食物（下沉）的初始化與更新
  - [x] AABB 碰撞偵測（`physics.c`）
  - [x] 魚的 AI：追逐最近食物、隨機游動（`entity_update_ai()`）
  - [x] 物件池最佳化（`EntityPool`：free-index stack，spawn／回收 O(1)）
- **接下來要做**：
  - v0.4 障礙物系統（見上方 v0.4 衝刺）
  - 特殊食物效果端已於 v0.3 由 game-logic 接線完成（計分／迴避）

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
- **目前狀態**：✅ v0.4 完成＋延伸更新（小魚改程序化卡通繪製、7 種熱帶魚各具體型／花紋特徵、選魚畫面顯示魚名稱；Boss 維持貼圖；障礙物繪製 API 已就緒、待 feat/entities 合併）
- **本次新增**：
  - [x] `renderer.c` 繪圖抽象層（封裝 raylib）
  - [x] 佔位色塊：藍＝水、橘＝魚、黃＝食物
  - [x] 取得 Kenney「Fish Pack」2.0（CC0）素材放入 `assets/sprites/`（含 LICENSE.txt）
  - [x] `LoadTexture` + `DrawTexturePro` 取代色塊（素材缺失時自動退回色塊）
  - [x] 魚的游動動畫：七色貼圖、依 `vx` 翻轉朝向、繞中心擺動
  - [x] 背景圖層：水漸層、沙底圖塊、岩石、海藻搖曳、上升泡泡
- **v0.4 衝刺（2026-12，細節見 `docs/SPRINT_v0.4.md`）**：
  - [x] 選魚預覽貼圖：`draw_select()` 佔位色塊 → 實際魚貼圖＋游動擺動（`renderer_draw_fish_preview()`）
  - [x] Boss 貼圖：深紅佔位色塊 → `boss_1~4.png`（關卡 5/10/15/20；繪製約 112px＝一般魚兩倍、含擺動與翻轉；`spawn_boss()` 借用 `skinId` 存 Boss 編號，**跨分支接線需知會 entities／game-logic**）
  - [x] 玩家魚視覺標記：頭頂黃色向下三角形
  - [ ] 障礙物繪製：`renderer_draw_obstacle()` API 已就緒（岩石 60×60、海草 40×100、氣泡柱 30×80，重用背景 Kenney 素材）；待 feat/entities 的 `ENTITY_OBSTACLE` 合併後接上
  - [x] 新中文 UI 字串由 codepoint 腳本自動產生（CMake 建置時自動生成 `font_codepoints.h`）
- **延伸更新（2026-12-20）**：
  - [x] 小魚美術改**程序化卡通繪製**（圓潤身體＋大眼＋腮紅＋微笑、柔和粉彩），取代 Kenney 魚貼圖；選魚預覽與遊戲內魚共用同一繪製函式、視覺一致
  - [x] FishSkin 魚皮表 7 種（5 種可選＋2 種野生限定：亮黃／薰衣草），含 body／belly／fin／accent 四色
  - [x] **一皮＝一種熱帶魚**（同卡通風格、不同體型與花紋）：0 藍波波＝標準圓身＋圓斑、1 圓橘＝天使魚（高身＋燕尾）、2 翠玉＝小丑魚（白直紋）、3 粉圓＝圓盤魚（高圓身＋大扇尾）、4 紅龍＝獅子魚（長身＋橫帶＋背棘＋底鬚、無側鰭）、5 亮黃＝刺Tail魚（圓身＋扇尾＋圓斑）、6 薰衣草＝孔雀魚（小身＋大扇尾＋彩斑）
  - [x] 魚身略大（繪製 56 → 66px）；朝左鏡射幾何（兩方向皆完整）；搖尾／胸鰭拍動每隻魚相位不同步
  - [x] **選魚畫面魚名稱**（使用者確認）：藍波波、圓橘、翠玉、粉圓、紅龍；各名稱顯示於所屬卡片正下方置中——修復 `renderer_draw_text_centered()` 全螢幕置中導致五個名稱重疊在畫面中央的 bug（新增 `renderer_draw_text_centered_at()`）；並修正 CMake `font_codepoints.h` 的 DEPENDS（原只依賴產生腳本，新增中文字串時字型表不會重新產生）
  - [x] 修復兩個繪圖 bug：背面剔除繞向（新增 `draw_tri_fixed()` 自動修正，鏡射安全）＋ Color alpha 零初始化（初始值必須寫滿四值，否則全透明）
- **接下來要做**：
  - ~~本機建置驗證~~（已完成：`cmake -B build` ＋ `cmake --build build` 通過）
  - ~~中文字型支援~~（已由 feat/game-logic 引入像素風中文字型解決，見上）
  - 與 feat/game-logic／feat/entities 整合：選魚預覽貼圖、Boss 貼圖（待分工確認）

### 🔊 feat/audio（音效）

- **負責人**：
- **目前狀態**：✅ v0.4 完成（`feat/audio` 領先 develop 1 個 commit `6400a7f`，已推送、待 merge）
- **v0.2 既有**：
  - [x] 音效素材放入 `assets/audio/`：
    - `eat.wav`：吃食物「卡滋」脆音，**真實錄製**咬薯片（BigSoundBank「Eating potato chips #2」，CC0），以 `tools/trim_wav.c` 裁剪原音 ~8.0s 處大口脆咬、轉 16-bit 並正規化
    - `splash.wav`：水花，自製合成（`tools/gen_audio.c`）
    - `bgm.wav`：背景音樂，自製合成（Cmaj7-Am7-Fmaj7-G7 悠閒和弦墊，16 秒無縫循環，無節奏脈衝）
  - [x] `audio.c` 以 `LoadSound` / `PlaySound` / `UnloadSound` 實作載入、播放、釋放
  - [x] 音量控制：`audio_set_volume()`（0.0~1.0，`SetMasterVolume`），按鍵 `-` / `=` 調整
  - [x] 靜音切換：`audio_toggle_muted()`，按鍵 `M`（靜音時停止 BGM）
  - [x] BGM 循環：`audio_update()` 每幀偵測，未播放時自動重新播放
  - [x] 食物生成時播放水花音效；UI 顯示音量／靜音狀態
- **v0.3 新增（2026-12，細節見 `docs/SPRINT_v0.3.md`、接線指南見 `docs/feat-audio.md`）**：
  - [x] 倒數警示音：`SOUND_COUNTDOWN`（雙音警報 sting，最後 10 秒開頭播一次）＋ `SOUND_TICK`（每秒 tick，可選用）
  - [x] 暫停／恢復音效：`SOUND_PAUSE`（下行嗶聲）／`SOUND_RESUME`（上行嗶聲）
  - [x] Combo 升調：`audio_play_pitched(id, pitch)` ＋ `audio_combo_pitch(combo)`（倍數 1~5 → 音高 1.0 → 1.5）；`audio_play()` 每次播放重設音高 1.0，升調不殘留
  - [x] 特殊食物音：`SOUND_GOLD`（鐘形泛音清脆鈴聲）、`SOUND_POISON`（98Hz 震音低嗚）
  - [x] 新音效以 `tools/gen_audio.c` 合成（固定種子；新函式排在 splash／bgm 之後，既有檔維持位元組一致）
  - [x] 獨立編譯通過；呼叫點（倒數／暫停／Combo／特殊食物）由 feat/game-logic 接線（合併順序 audio 先於 game-logic）
- **v0.4 新增（2026-12-19，細節見 `docs/SPRINT_v0.4.md`、接線指南見 `docs/feat-audio.md`）**：
  - [x] 音效池化節流：`audio_play_pitched()` 以「同音效上次播放時間戳」節流，0.15s 內重複觸發跳過，避免 Combo 連吃中斷前一次播放
  - [x] BGM 狀態 API：`BgmState { BGM_STATE_PLAYING, BGM_STATE_DUCKED, BGM_STATE_FADE_OUT }`＋`audio_set_bgm_state()`／`audio_get_bgm_state()`；`audio_update()` 每幀處理淡出（0.5s）與 ducked 音量（40%）
  - [x] 保留 v0.3 行為：`audio_set_muted(true)` 停止 BGM、靜音時 `audio_update()` 不重啟 BGM、`audio_play()` 播放前重設音高 1.0
  - [x] 獨立編譯通過（強制重建、無警告）；啟動測試通過（9 音效載入、音訊裝置初始化、4 秒執行期無錯誤）
  - [ ] 呼叫點（BGM 狀態切換、撞擊／池化音效）由 feat/game-logic 接線（合併順序 audio 先於 game-logic）
- **接下來要做**：
  - [x] 音效池化（節流實作，見上）
  - [x] 依遊戲狀態調整 BGM 音量（BGM 狀態 API，見上）
  - [ ] 等待組長 merge 回 `develop`（合併順序 `entities → art → audio → game-logic`）

---

## 📝 圖例

- 狀態：⏳ 未開始 ／ 🔨 進行中 ／ ✅ 完成
- 勾選：`[x]` 已完成 ／ `[ ]` 未完成
