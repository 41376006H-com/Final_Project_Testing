/*
 * audio.c - 音效層實作
 * 分支：feat/audio
 *
 * 使用 raylib 的 LoadSound / PlaySound / UnloadSound 管理音效，
 * 音量以 SetMasterVolume 統一控制，靜音時停止 BGM 並將主音量設為 0。
 *
 * v0.4 新增（見 docs/SPRINT_v0.4.md）：
 *   - 音效池化節流：同一音效 0.15s 內重複觸發跳過，Combo 連吃不互相中斷
 *   - BGM 狀態音量：PLAYING 100%／暫停選單 40%／GAME_OVER 淡出 0.5s 後停止
 *
 * 音效檔來源（見 assets/audio/CREDITS.md）：
 *   - eat.wav       真實錄製咬薯片脆音（BigSoundBank，CC0），裁剪自原音 ~8.0s
 *   - splash.wav    tools/gen_audio.c 合成（水花）
 *   - bgm.wav       tools/gen_audio.c 合成（Cmaj7-Am7-Fmaj7-G7 悠閒和弦墊，16 秒無縫循環）
 *   - countdown.wav tools/gen_audio.c 合成（倒數警示 sting，雙音警報）
 *   - tick.wav      tools/gen_audio.c 合成（倒數每秒 tick，輕量短音）
 *   - pause.wav     tools/gen_audio.c 合成（暫停，下行嗶聲）
 *   - resume.wav    tools/gen_audio.c 合成（恢復，上行嗶聲）
 *   - gold.wav      tools/gen_audio.c 合成（金食物，清脆鈴聲）
 *   - poison.wav    tools/gen_audio.c 合成（毒食物，低嗚）
 */
#include "audio.h"
#include "raylib.h"
#include <stdio.h>

/* 音效檔路徑（相對於執行目錄） */
static const char *SOUND_FILES[SOUND_COUNT] = {
    [SOUND_EAT]       = "assets/audio/eat.wav",
    [SOUND_SPLASH]    = "assets/audio/splash.wav",
    [SOUND_BGM]       = "assets/audio/bgm.wav",
    [SOUND_COUNTDOWN] = "assets/audio/countdown.wav",
    [SOUND_TICK]      = "assets/audio/tick.wav",
    [SOUND_PAUSE]     = "assets/audio/pause.wav",
    [SOUND_RESUME]    = "assets/audio/resume.wav",
    [SOUND_GOLD]      = "assets/audio/gold.wav",
    [SOUND_POISON]    = "assets/audio/poison.wav",
};

static Sound  s_sounds[SOUND_COUNT];
static bool   s_loaded[SOUND_COUNT];
static bool   s_initialized = false;

static float  s_volume = 0.5f;   /* 主音量 0.0 ~ 1.0 */
static bool   s_muted  = false;

/* v0.4 參數（見 docs/SPRINT_v0.4.md 第五節，組長已確認） */
#define AUDIO_THROTTLE_SEC 0.15f  /* 音效池化：同一音效最小觸發間隔 */
#define BGM_DUCK_RATIO     0.40f  /* BGM 暫停／選單音量比例 */
#define BGM_FADE_SEC       0.5f   /* BGM 結束淡出時長 */

/* v0.4：音效池化節流——記錄每個音效上次播放時間，短間隔內重複觸發直接跳過 */
static double s_last_play[SOUND_COUNT];

/* v0.4：BGM 狀態音量 */
static BgmState s_bgm_state  = BGM_STATE_PLAYING;  /* 目前 BGM 狀態 */
static bool     s_bgm_fading = false;              /* 是否正在淡出 */
static float    s_fade_from  = 1.0f;               /* 淡出起點的音量比例 */
static double   s_fade_start = 0.0;                /* 淡出開始時間（GetTime） */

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

    /* v0.4：重設池化節流時間戳與 BGM 狀態 */
    for (int i = 0; i < SOUND_COUNT; i++) s_last_play[i] = -1.0;
    s_bgm_state  = BGM_STATE_PLAYING;
    s_bgm_fading = false;

    printf("[audio] 音效系統初始化完成（eat=%d splash=%d bgm=%d countdown=%d tick=%d "
           "pause=%d resume=%d gold=%d poison=%d）\n",
           s_loaded[SOUND_EAT], s_loaded[SOUND_SPLASH], s_loaded[SOUND_BGM],
           s_loaded[SOUND_COUNTDOWN], s_loaded[SOUND_TICK],
           s_loaded[SOUND_PAUSE], s_loaded[SOUND_RESUME],
           s_loaded[SOUND_GOLD], s_loaded[SOUND_POISON]);
    return s_loaded[SOUND_EAT] || s_loaded[SOUND_SPLASH];
}

void audio_play(SoundId id)
{
    audio_play_pitched(id, 1.0f);
}

void audio_play_pitched(SoundId id, float pitch)
{
    if (!s_initialized || s_muted) return;
    if (id < 0 || id >= SOUND_COUNT) return;
    if (!s_loaded[id]) return;

    /* 音高夾限，避免異常參數產生怪聲 */
    if (pitch < 0.5f) pitch = 0.5f;
    if (pitch > 2.0f) pitch = 2.0f;

    /* 池化節流（v0.4）：同一音效在最小間隔內重複觸發時跳過，
     * 避免 Combo 連吃時中斷前一次播放（raylib PlaySound 會重頭播放） */
    double now = GetTime();
    if (now - s_last_play[id] < AUDIO_THROTTLE_SEC) return;
    s_last_play[id] = now;

    /* 每次播放前重設音高：SetSoundPitch 會殘留在串流緩衝區上，
     * 不重設的話下一次 audio_play() 會沿用上次 Combo 升調的音高 */
    SetSoundPitch(s_sounds[id], pitch);
    PlaySound(s_sounds[id]);
}

float audio_combo_pitch(int combo)
{
    /* Combo 倍數 1~5 → 音高 1.0 → 1.5（線性；上限與 game-logic 的 Combo 上限一致） */
    if (combo < 1) combo = 1;
    if (combo > 5) combo = 5;
    return 1.0f + 0.125f * (float)(combo - 1);
}

void audio_set_bgm_state(BgmState state)
{
    if (!s_initialized) return;
    if (state == s_bgm_state) return;   /* 重複呼叫相同狀態為無操作 */

    if (state == BGM_STATE_FADE_OUT) {
        /* 記錄淡出起點：離開狀態的音量比例（PLAYING=1.0 / DUCKED=0.4） */
        s_fade_from  = (s_bgm_state == BGM_STATE_DUCKED) ? BGM_DUCK_RATIO : 1.0f;
        s_fade_start = GetTime();
        /* BGM 確定在播放才需要淡出；否則直接停止 */
        s_bgm_fading = s_loaded[SOUND_BGM] && IsSoundPlaying(s_sounds[SOUND_BGM]);
        if (!s_bgm_fading && s_loaded[SOUND_BGM]) StopSound(s_sounds[SOUND_BGM]);
    }
    /* 音量比例由 audio_update() 每幀套用（自愈式，一併涵蓋靜音／音量變更） */
    s_bgm_state = state;
}

BgmState audio_get_bgm_state(void)
{
    return s_bgm_state;
}

void audio_update(void)
{
    if (!s_initialized) return;
    if (!s_loaded[SOUND_BGM]) return;

    if (s_bgm_state == BGM_STATE_FADE_OUT) {
        /* 淡出：線性降低音量，時間到即停止且不再自動循環 */
        if (s_bgm_fading) {
            float t = (float)(GetTime() - s_fade_start) / BGM_FADE_SEC;
            if (t >= 1.0f) {
                StopSound(s_sounds[SOUND_BGM]);
                s_bgm_fading = false;
            } else {
                SetSoundVolume(s_sounds[SOUND_BGM], s_fade_from * (1.0f - t));
            }
        }
        return;
    }

    /* 一般狀態（PLAYING／DUCKED）：每幀套用目標音量比例
     * （自愈式：從 FADE_OUT 返回、靜音／主音量變更後都能自動恢復） */
    float target = (s_bgm_state == BGM_STATE_DUCKED) ? BGM_DUCK_RATIO : 1.0f;
    SetSoundVolume(s_sounds[SOUND_BGM], target);

    /* 循環：未靜音且未在播放時重新觸發 */
    if (!s_muted && !IsSoundPlaying(s_sounds[SOUND_BGM])) {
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
