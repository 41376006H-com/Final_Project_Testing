# 🔊 feat/audio — 音效分支

## 分支任務
負責**音效系統**：audio 層、音效檔載入與播放。

## 🎯 v0.3 衝刺任務（2026-12-17，細節與參數見 `docs/SPRINT_v0.3.md`）

- [ ] **倒數警示音**：最後 10 秒開頭 sting 一次（可選：每秒 tick）
- [ ] **暫停／恢復音效**：切換暫停時播放
- [ ] **Combo 升調**：吃食物音效 `SetSoundPitch` 隨 Combo 倍數 1.0 → 1.5
- [ ] **特殊食物音**：金＝清脆鈴聲、毒＝低嗚（素材可沿用 `tools/gen_audio.c` 自製合成）

（下方既有待辦「音效池化、BGM 依狀態音量」不強制排入本輪，有餘力再做。）

**Acceptance**：獨立編譯通過；新音效正常播放、靜音／音量鍵仍正常。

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
1. `git fetch origin && git checkout feat/audio`（分支已由組長從 develop 最新 tip 開好）
2. 開發、測試（`cmake -B build && cmake --build build && ./build/fish_game`）
3. 完成後更新 `PROJECT_STATUS.md` 自己那段
4. commit → 由組長 merge 回 `develop`
