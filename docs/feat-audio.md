# 🔊 feat/audio — 音效分支

## 分支任務
負責**音效系統**：audio 層、音效檔載入與播放。

## 相關檔案
- `include/audio.h` / `src/audio.c` — 音效抽象層（raylib Audio 封裝）
- `assets/audio/` — 音效檔放置處

## 任務清單
- [x] audio 音效抽象層（SOUND_EAT、SOUND_SPLASH 識別碼）
- [x] 主迴圈已呼叫 `audio_play(SOUND_EAT)`（佔位）
- [ ] 取得免費音效（吃食物、水花、背景音樂）放入 `assets/audio/`
- [ ] `LoadSound` / `PlaySound` 實作載入與播放
- [ ] `UnloadSound` 釋放資源
- [ ] 音量控制與靜音切換

## 負責人
（組員姓名）

## 工作流程
1. `git checkout feat/audio`
2. 開發、測試（`cmake --build build && ./build/fish_game`）
3. 完成後更新 `PROJECT_STATUS.md` 自己那段
4. commit → merge 回 `develop`
