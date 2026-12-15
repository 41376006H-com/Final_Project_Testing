/*
 * audio.h - 音效抽象層（封裝 raylib Audio）
 * 分支：feat/audio
 *
 * 音效檔放置於 assets/audio/：
 *   - eat.wav    魚吃食物「卡滋」脆音（真實錄製，BigSoundBank CC0）
 *   - splash.wav 水花（自製合成，見 tools/gen_audio.c）
 *   - bgm.wav    背景音樂（自製合成，悠閒和弦墊，16 秒無縫循環）
 *
 * 提供：播放、循環 BGM、音量控制（0.0~1.0）、靜音切換。
 */
#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

/* 音效識別碼 */
typedef enum {
    SOUND_EAT,    /* 魚吃食物 */
    SOUND_SPLASH, /* 水花（食物落水） */
    SOUND_BGM,    /* 背景音樂（循環播放） */
    SOUND_COUNT   /* 音效數量（必須放最後） */
} SoundId;

/* 初始化音訊（載入音效檔，需先 InitAudioDevice） */
bool audio_init(void);

/* 播放音效（一次性）；BGM 請用 audio_update() 自動維持循環 */
void audio_play(SoundId id);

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
