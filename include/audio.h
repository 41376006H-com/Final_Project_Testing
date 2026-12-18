/*
 * audio.h - 音效抽象層（封裝 raylib Audio）
 * 分支：feat/audio
 *
 * 音效檔放置於 assets/audio/：
 *   - eat.wav       魚吃食物「卡滋」脆音（真實錄製，BigSoundBank CC0）
 *   - splash.wav    水花（自製合成，見 tools/gen_audio.c）
 *   - bgm.wav       背景音樂（自製合成，悠閒和弦墊，16 秒無縫循環）
 *   - countdown.wav 倒數警示 sting（自製合成；最後 10 秒開頭播放）
 *   - tick.wav      倒數每秒 tick（自製合成；可選，輕量短音）
 *   - pause.wav     暫停音效（自製合成；下行嗶聲）
 *   - resume.wav    恢復音效（自製合成；上行嗶聲）
 *   - gold.wav      金食物清脆鈴聲（自製合成）
 *   - poison.wav    毒食物低嗚（自製合成）
 *
 * 提供：播放（含音高調整）、Combo 升調、循環 BGM、
 *       音量控制（0.0~1.0）、靜音切換、
 *       音效池化節流（v0.4）、BGM 狀態音量（v0.4）。
 */
#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

/* 音效識別碼 */
typedef enum {
    SOUND_EAT,       /* 魚吃食物 */
    SOUND_SPLASH,    /* 水花（食物落水） */
    SOUND_BGM,       /* 背景音樂（循環播放） */
    SOUND_COUNTDOWN, /* 倒數警示 sting（最後 10 秒開頭，v0.3） */
    SOUND_TICK,      /* 倒數每秒 tick（可選；輕量短音，v0.3） */
    SOUND_PAUSE,     /* 暫停音效（下行嗶聲，v0.3） */
    SOUND_RESUME,    /* 恢復音效（上行嗶聲，v0.3） */
    SOUND_GOLD,      /* 金食物：清脆鈴聲（v0.3） */
    SOUND_POISON,    /* 毒食物：低嗚（v0.3） */
    SOUND_COUNT      /* 音效數量（必須放最後） */
} SoundId;

/* 初始化音訊（載入音效檔，需先 InitAudioDevice） */
bool audio_init(void);

/* 播放音效（一次性，音高 1.0）；BGM 請用 audio_update() 自動維持循環 */
void audio_play(SoundId id);

/* 播放音效並指定音高（v0.3：Combo 升調用）。
 * pitch 會夾在 [0.5, 2.0]；播放後音高保持到下次播放為止，
 * 因此 audio_play() 會先重設為 1.0。 */
void audio_play_pitched(SoundId id, float pitch);

/* Combo 升調換算（v0.3）：Combo 倍數 1~5 → 音高 1.0 → 1.5（線性）。
 * 超出範圍自動夾限；combo <= 0 視為 1。供 game-logic 計算吃食物音高。 */
float audio_combo_pitch(int combo);

/* BGM 狀態（v0.4）：供 game-logic 依遊戲狀態切換 BGM 音量 */
typedef enum {
    BGM_STATE_PLAYING,  /* 進行中：100% 音量 */
    BGM_STATE_DUCKED,   /* 暫停／選單：40% 音量 */
    BGM_STATE_FADE_OUT  /* 結束：淡出 0.5s 後停止 */
} BgmState;

/* 設定 BGM 狀態（v0.4）。音量與淡出由 audio_update() 每幀套用。
 * 重複呼叫相同狀態為無操作；從 FADE_OUT 切回其他狀態會自動恢復循環。 */
void audio_set_bgm_state(BgmState state);

/* 查詢目前 BGM 狀態（v0.4） */
BgmState audio_get_bgm_state(void);

/* 每幀呼叫：維持 BGM 循環播放、同步靜音狀態 */
void audio_update(void);

/* 音量控制：volume 範圍 0.0（無聲）~ 1.0（最大） */
void audio_set_volume(float volume);
float audio_get_volume(void);

/* 靜音切換 */
void audio_set_muted(bool muted);
void audio_toggle_muted(void);
bool audio_is_muted(void);

/* 關閉音訊、釋放資源 */
void audio_shutdown(void);

#endif /* AUDIO_H */
