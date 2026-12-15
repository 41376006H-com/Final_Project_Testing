/*
 * audio.h - 音效抽象層（封裝 raylib Audio）
 * 分支：feat/audio
 *
 * 音效檔放置於 assets/audio/，
 * 目前為佔位實作，之後載入真實音效檔。
 */
#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

/* 音效識別碼 */
typedef enum {
    SOUND_EAT,    /* 魚吃食物 */
    SOUND_SPLASH, /* 水花（預留） */
    SOUND_COUNT   /* 音效數量（必須放最後） */
} SoundId;

/* 初始化音訊（載入音效檔） */
bool audio_init(void);

/* 播放音效 */
void audio_play(SoundId id);

/* 關閉音訊、釋放資源 */
void audio_shutdown(void);

#endif /* AUDIO_H */
