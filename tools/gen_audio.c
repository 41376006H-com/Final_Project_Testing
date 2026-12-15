/*
 * gen_audio.c - 合成音效產生器
 * 分支：feat/audio
 *
 * 用途：Kenney 免費音效包內沒有合适的「水花」與「可循環背景音樂」，
 *       因此以程式合成 WAV 檔（自製素材，無授權問題）。
 *
 * 輸出：
 *   assets/audio/splash.wav - 水花（輕柔灑飼料感：細碎噪音 + 微小水滴叮聲）
 *   assets/audio/bgm.wav    - 背景音樂（Cmaj7-Am7-Fmaj7-G7 悠閒和弦墊，16 秒無縫循環）
 *
 * 編譯：gcc -O2 tools/gen_audio.c -o build/gen_audio.exe -lm
 * 執行：build\gen_audio.exe assets\audio
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>

#define SAMPLE_RATE 44100
#define PI 3.14159265358979f

/* ---------- 小端序寫入工具 ---------- */
static void put_u32(FILE *f, unsigned int v)
{
    fputc(v & 0xFF, f); fputc((v >> 8) & 0xFF, f);
    fputc((v >> 16) & 0xFF, f); fputc((v >> 24) & 0xFF, f);
}
static void put_u16(FILE *f, unsigned int v)
{
    fputc(v & 0xFF, f); fputc((v >> 8) & 0xFF, f);
}
static void put_tag(FILE *f, const char *tag)
{
    fwrite(tag, 1, 4, f);
}

/* 寫入 16-bit PCM WAV 檔（單聲道） */
static bool write_wav(const char *path, const float *samples, int count)
{
    FILE *f = fopen(path, "wb");
    if (!f) { fprintf(stderr, "無法建立 %s\n", path); return false; }

    unsigned int dataLen = (unsigned int)count * 2;
    put_tag(f, "RIFF"); put_u32(f, 36 + dataLen); put_tag(f, "WAVE");
    put_tag(f, "fmt "); put_u32(f, 16); put_u16(f, 1);      /* PCM */
    put_u16(f, 1);                                           /* mono */
    put_u32(f, SAMPLE_RATE);
    put_u32(f, SAMPLE_RATE * 2);                             /* byte rate */
    put_u16(f, 2);                                           /* block align */
    put_u16(f, 16);                                          /* bits */
    put_tag(f, "data"); put_u32(f, dataLen);

    for (int i = 0; i < count; i++) {
        float s = samples[i];
        if (s > 1.0f) s = 1.0f;
        if (s < -1.0f) s = -1.0f;
        int v = (int)(s * 32767.0f);
        put_u16(f, (unsigned int)(v & 0xFFFF));
    }
    fclose(f);
    printf("已輸出 %s（%.2f 秒）\n", path, (float)count / SAMPLE_RATE);
    return true;
}

/* ---------- 水花音效（輕柔，灑飼料感） ---------- */
/*
 * 目標：輕、短、不突出，像灑魚飼料粒落入水面的細碎聲。
 * 構成：
 *   1. 短促的高音噪音 → 飼料粒落水的「沙擦」聲（較高低通保留清脆高音）
 *   2. 數個極小的水滴「叮」聲錯落分佈 → 粒狀撞擊感
 *   3. 移除重低音咕嚕聲，整體音量降低，不搶戲
 */
static void gen_splash(const char *path)
{
    const float dur = 0.28f;
    int n = (int)(dur * SAMPLE_RATE);
    float *buf = calloc((size_t)n, sizeof(float));
    if (!buf) return;

    /* 1. 輕柔噪音（飼料粒落水的細碎聲） */
    float lp = 0.0f;
    const float lpA = 0.45f;          /* 較高的低通係數 → 保留較多高音，更清脆 */
    for (int i = 0; i < n; i++) {
        float t = (float)i / SAMPLE_RATE;
        float noise = ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;
        lp += lpA * (noise - lp);
        /* 包絡：柔和 attack + 較快衰減（短促，不拖尾） */
        float env = (1.0f - expf(-t * 350.0f)) * expf(-t * 18.0f);
        buf[i] = lp * env * 0.22f;    /* 音量降低，不突出 */
    }

    /* 2. 細小水滴「叮」聲，錯落分佈（極輕，增加粒狀撞擊感） */
    static const float dropT[4] = { 0.03f, 0.09f, 0.16f, 0.22f };
    static const float dropF[4] = { 1500.0f, 1200.0f, 1800.0f, 1350.0f };
    for (int d = 0; d < 4; d++) {
        int start = (int)(dropT[d] * SAMPLE_RATE);
        int len = (int)(0.045f * SAMPLE_RATE);   /* 每個水滴約 45ms */
        for (int j = 0; j < len && start + j < n; j++) {
            float lt = (float)j / SAMPLE_RATE;
            float env = (1.0f - expf(-lt * 900.0f)) * expf(-lt * 70.0f);  /* 快起快收 */
            buf[start + j] += sinf(2.0f * PI * dropF[d] * lt) * env * 0.05f;
        }
    }

    write_wav(path, buf, n);
    free(buf);
}

/* ---------- 背景音樂（無縫循環，悠閒氛圍） ---------- */
/*
 * 設計目標：悠閒、放鬆、無「坑坑坑」節奏感。
 *
 * 構成：
 *   1. 和弦墊：Cmaj7 - Am7 - Fmaj7 - G7（I-vi-IV-V 進行），每和弦 4 秒。
 *      相鄰和弦以「邊界後交叉淡入淡出」相接：出和弦在邊界後 R 秒內淡出、
 *      進和弦同時淡入，兩者重疊區以餘弦曲線互補 → 總音量恆定、無縫、無脈衝。
 *   2. 溫暖音色：每個和弦含 4 個正弦（根/三/五/七），外加低八度根音增加厚度；
 *      輕微失諧（detune）避免電子感。
 *   3. 極稀疏的高音點綴：每 4 秒一個極輕的長音（慢 attack、長 release），
 *      像遠處的口琴，音量很低，不干擾氛圍。
 * 總長 16 秒，44100Hz，單聲道。
 */

/* 計算 chord ci 在時間 t 的包絡（含循環 wrap）。
 * 和弦 nominal 區間 [ci*T, ci*T+T]；
 * 淡入 [ci*T, ci*T+R]、滿音量 [ci*T+R, ci*T+T]、淡出 [ci*T+T, ci*T+T+R]。 */
static float chord_env(float t, int ci, float T, float R, float period)
{
    float start = ci * T;
    float end = start + T;
    float best = 0.0f;
    for (int wrap = -1; wrap <= 1; wrap++) {
        float tt = t + wrap * period;
        float e = 0.0f;
        if (tt >= start && tt < start + R) {
            float u = (tt - start) / R;
            e = 0.5f - 0.5f * cosf(PI * u);          /* 0 -> 1 */
        } else if (tt >= start + R && tt <= end) {
            e = 1.0f;
        } else if (tt > end && tt <= end + R) {
            float u = (tt - end) / R;
            e = 0.5f + 0.5f * cosf(PI * u);          /* 1 -> 0 */
        }
        if (e > best) best = e;
    }
    return best;
}

static void gen_bgm(const char *path)
{
    /* 和弦（根/三/五/七，Hz）：Cmaj7 / Am7 / Fmaj7 / G7 */
    static const float chords[4][4] = {
        { 130.81f, 164.81f, 196.00f, 246.94f },  /* Cmaj7 */
        { 110.00f, 130.81f, 164.81f, 196.00f },  /* Am7   */
        {  87.31f, 110.00f, 130.81f, 164.81f },  /* Fmaj7 */
        {  98.00f, 123.47f, 146.83f, 174.61f },  /* G7    */
    };
    const float T = 4.0f;        /* 每和弦 4 秒 */
    const float R = 1.2f;        /* 交叉淡入淡出時長 */
    const int nChords = 4;
    const float period = T * (float)nChords;          /* 16 秒循環 */
    int n = (int)(period * SAMPLE_RATE);
    float *buf = calloc((size_t)n, sizeof(float));
    if (!buf) return;

    /* 高音點綴：每和弦一個長音（和弦根音上方兩八度），極輕、慢起長收 */
    static const float sparkle[4] = { 523.25f, 440.00f, 349.23f, 392.00f };

    for (int i = 0; i < n; i++) {
        float t = (float)i / SAMPLE_RATE;
        float s = 0.0f;

        for (int ci = 0; ci < nChords; ci++) {
            float env = chord_env(t, ci, T, R, period);
            if (env <= 0.0f) continue;

            /* 和弦本體：4 個正弦 + 輕微失諧 */
            for (int k = 0; k < 4; k++) {
                float f = chords[ci][k];
                /* 兩個略微失諧的正弦疊加，營造溫暖、厚實感 */
                s += sinf(2.0f * PI * f * t) * 0.5f;
                s += sinf(2.0f * PI * f * 1.003f * t) * 0.5f;
            }
            /* 低八度根音增加深度 */
            s += sinf(2.0f * PI * chords[ci][0] * 0.5f * t) * 0.6f;
            s *= env * 0.045f;                    /* 墊音量（低，避免蓋過遊戲音） */
        }

        /* 高音點綴：慢 attack（0.8s）+ 長 release（3s），極輕 */
        int ci = (int)(t / T) % nChords;
        float local = t - (float)ci * T;
        if (local < T + 3.0f) {
            float aEnv = (1.0f - expf(-local * 2.5f));          /* 慢起 */
            float rEnv = expf(-fmaxf(0.0f, local - 1.0f) * 0.5f); /* 慢收 */
            s += sinf(2.0f * PI * sparkle[ci] * t) * aEnv * rEnv * 0.020f;
        }

        buf[i] = s;
    }

    write_wav(path, buf, n);
    free(buf);
}

int main(int argc, char **argv)
{
    const char *outDir = (argc > 1) ? argv[1] : "assets/audio";
    char path[512];

    srand(12345);   /* 固定種子 → 每次產生相同檔，方便版控比對 */

    snprintf(path, sizeof(path), "%s/splash.wav", outDir);
    gen_splash(path);

    snprintf(path, sizeof(path), "%s/bgm.wav", outDir);
    gen_bgm(path);

    return 0;
}
