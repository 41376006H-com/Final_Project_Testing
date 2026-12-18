# 🔊 feat/audio — 音效分支

## 分支任務
負責**音效系統**：audio 層、音效檔載入與播放。

## 🎯 v0.4 衝刺任務（2026-12-19，細節與參數見 `docs/SPRINT_v0.4.md`）

- [ ] **音效池化**：同一音效短間隔重複觸發不中斷前一次播放（Combo 連吃情境）；實作方式（多通道或節流）由本分支決定
- [ ] **BGM 狀態音量**：PLAYING 正常、暫停／選單降低、GAME_OVER **淡出 0.5s 後停止（已定案）**；API 供 game-logic 呼叫
- [ ] **API 文件**：新 API 寫入下方接線指南，供 game-logic 使用

**Acceptance**：獨立編譯通過；Combo 連吃音效不互相中斷；BGM 音量隨狀態變化。
⚠️ 參數以 `docs/SPRINT_v0.4.md` 第五節為準（✅ 已確認）。

## 🔌 v0.4 API 接線指南（供 feat/game-logic）

音效層只負責「播放」，**呼叫點由 game-logic 接**（合併順序：audio 先於 game-logic）：

| 情境 | 呼叫方式 |
|------|----------|
| 倒數進入最後 10 秒（開頭一次） | `audio_play(SOUND_COUNTDOWN);` |
| 倒數每秒提示（可選） | `audio_play(SOUND_TICK);` |
| 切換暫停（依新狀態選） | 暫停中→`audio_play(SOUND_RESUME);`／恢復中→`audio_play(SOUND_PAUSE);` |
| 玩家吃食物（含 Combo） | `audio_play_pitched(SOUND_EAT, audio_combo_pitch(combo));`（無 Combo 時 `audio_play(SOUND_EAT);` 即可） |
| 吃到金食物 | `audio_play(SOUND_GOLD);`（可與吃食物音疊加） |
| 吃到毒食物 | `audio_play(SOUND_POISON);` |

注意：
- `audio_play()` 每次播放前會把音高重設為 1.0，Combo 升調不會殘留到下一次。
- 所有播放都經過靜音／主音量檢查，`M`／`-`／`=` 鍵行為不變。
- 新音效檔若載入失敗（檔缺失）只會印警告、不影響其他音效，遊戲可繼續執行。

## 相關檔案
- `include/audio.h` / `src/audio.c` — 音效抽象層（raylib Audio 封裝）
- `assets/audio/` — 音效檔放置處

## 任務清單
- [x] audio 音效抽象層（SOUND_EAT、SOUND_SPLASH 識別碼）
- [x] 取得音效素材（吃食物 `eat.wav`、水花 `splash.wav`、背景音樂 `bgm.wav`）放入 `assets/audio/`
- [x] `LoadSound` / `PlaySound` 實作載入與播放
- [x] `UnloadSound` 釋放資源
- [x] 音量控制（`-` / `=`）與靜音切換（`M`）
- [x] BGM 循環播放（`audio_update()` 每幀偵測）
- [ ] 音效池化（同時多個同類音效時重疊播放）
- [ ] 依遊戲狀態調整 BGM 音量（例如 GAME_OVER 時淡出）

## 負責人
（組員姓名）

## 工作流程
1. `git fetch origin && git checkout feat/audio`（分支已由組長快進到 develop 最新 tip）
2. 開發、測試（`cmake -B build && cmake --build build && ./build/fish_game`）
3. 完成後更新 `PROJECT_STATUS.md` 自己那段
4. commit → 由組長 merge 回 `develop`
