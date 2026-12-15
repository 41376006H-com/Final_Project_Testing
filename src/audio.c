/*
 * audio.c - 音效層實作
 * 分支：feat/audio
 *
 * 使用 raylib 的 LoadSound / PlaySound / UnloadSound 管理音效，
 * 音量以 SetMasterVolume 統一控制，靜音時停止 BGM 並將主音量設為 0。
 *
 * 音效檔來源（見 assets/audio/CREDITS.md）：
 *   - eat.wav    真實錄製咬薯片脆音（BigSoundBank，CC0），裁剪自原音 ~8.0s
 *   - splash.wav tools/gen_audio.c 合成（水花）
 *   - bgm.wav    tools/gen_audio.c 合成（Cmaj7-Am7-Fmaj7-G7 悠閒和弦墊，16 秒無縫循環）
 */
#include "audio.h"
#include "raylib.h"
#include <stdio.h>

/* 音效檔路徑（相對於執行目錄） */
static const char *SOUND_FILES[SOUND_COUNT] = {
    [SOUND_EAT]    = "assets/audio/eat.wav",
    [SOUND_SPLASH] = "assets/audio/splash.wav",
    [SOUND_BGM]    = "assets/audio/bgm.wav",
};

static Sound  s_sounds[SOUND_COUNT];
static bool   s_loaded[SOUND_COUNT];
static bool   s_initialized = false;

static float  s_volume = 0.5f;   /* 主音量 0.0 ~ 1.0 */
static bool   s_muted  = false;

/* 依目前音量／靜音狀態套用主音量 */
static void apply_volume(void)
{
    SetMasterVolume(s_muted ? 0.0f : s_volume);
}

bool audio_init(void)
{
    for (int i = 0; i < SOUND_COUNT; i++) {
        s_loaded[i] = false;
        if (SOUND_FILES[i] == NULL) continue;

        s_sounds[i] = LoadSound(SOUND_FILES[i]);
        if (s_sounds[i].frameCount > 0) {   /* 載入失敗時回傳全零 Sound */
            s_loaded[i] = true;
        } else {
            fprintf(stderr, "[audio] 載入失敗：%s\n", SOUND_FILES[i]);
        }
    }

    apply_volume();
    s_initialized = true;
    printf("[audio] 音效系統初始化完成（eat=%d splash=%d bgm=%d）\n",
           s_loaded[SOUND_EAT], s_loaded[SOUND_SPLASH], s_loaded[SOUND_BGM]);
    return s_loaded[SOUND_EAT] || s_loaded[SOUND_SPLASH];
}

void audio_play(SoundId id)
{
    if (!s_initialized || s_muted) return;
    if (id < 0 || id >= SOUND_COUNT) return;
    if (!s_loaded[id]) return;

    PlaySound(s_sounds[id]);
}

void audio_update(void)
{
    if (!s_initialized) return;

    /* BGM：未靜音且未在播放時重新觸發，形成循環 */
    if (!s_muted && s_loaded[SOUND_BGM] && !IsSoundPlaying(s_sounds[SOUND_BGM])) {
        PlaySound(s_sounds[SOUND_BGM]);
    }
}

void audio_set_volume(float volume)
{
    if (volume < 0.0f) volume = 0.0f;
    if (volume > 1.0f) volume = 1.0f;
    s_volume = volume;
    apply_volume();
}

float audio_get_volume(void)
{
    return s_volume;
}

void audio_set_muted(bool muted)
{
    s_muted = muted;

    if (muted) {
        StopSound(s_sounds[SOUND_BGM]);   /* 靜音時停止 BGM */
    }
    apply_volume();
}

void audio_toggle_muted(void)
{
    audio_set_muted(!s_muted);
}

bool audio_is_muted(void)
{
    return s_muted;
}

void audio_shutdown(void)
{
    if (!s_initialized) return;

    for (int i = 0; i < SOUND_COUNT; i++) {
        if (s_loaded[i]) {
            UnloadSound(s_sounds[i]);
            s_loaded[i] = false;
        }
    }
    s_initialized = false;
}
