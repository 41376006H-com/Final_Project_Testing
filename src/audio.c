/*
 * audio.c - 音效層實作
 * 分支：feat/audio
 *
 * TODO(feat/audio)：
 *   - 在 audio_init() 用 LoadSound() 載入 assets/audio/ 內的 wav 檔
 *   - 在 audio_play() 用 PlaySound() 播放
 *   - audio_shutdown() 用 UnloadSound() 釋放
 */
#include "audio.h"
#include "raylib.h"
#include <stdio.h>

static Sound s_sounds[SOUND_COUNT];
static bool s_loaded[SOUND_COUNT];
static bool s_initialized = false;

bool audio_init(void)
{
    /* TODO(feat/audio)：載入真實音效檔，例如：
     * s_sounds[SOUND_EAT] = LoadSound("assets/audio/eat.wav");
     */
    for (int i = 0; i < SOUND_COUNT; i++) {
        s_loaded[i] = false;
    }

    s_initialized = true;
    printf("[audio] 音效系統初始化（目前為佔位，尚未載入音效檔）\n");
    return true;
}

void audio_play(SoundId id)
{
    if (!s_initialized) return;
    if (id < 0 || id >= SOUND_COUNT) return;

    /* TODO(feat/audio)：PlaySound(s_sounds[id]); */
    (void)id;
}

void audio_shutdown(void)
{
    /* TODO(feat/audio)：UnloadSound(s_sounds[i]); */
    s_initialized = false;
}
