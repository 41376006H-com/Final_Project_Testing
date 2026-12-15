/*
 * gen_bubble.c - 「啵啵啵」气泡音效候選產生器
 * 分支：feat/audio
 *
 * 用途：產生多種 bubble/bloop 風格的吃食物音效候選，供試聽挑選。
 *       輸出到 assets/audio/candidates/。
 *
 * 合成原理：一個「啵」= 頻率由 f0 上升至 f1 的正弦波（模擬氣泡上升），
 *           快速 attack + 指數衰減包絡，疊加少量二次泛音增加厚度。
 *
 * 編譯：gcc -O2 tools/gen_bubble.c -o build/gen_bubble.exe -lm
 * 執行：build\gen_bubble.exe assets\audio\candidates
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>

#define SAMPLE_RATE 44100
#define PI 3.14159265358979f

/* ---------- 小端序 WAV 寫入（單聲道 16-bit） ---------- */
static void put_u32(FILE *f, unsigned int v)
{
    fputc(v & 0xFF, f); fputc((v >> 8) & 0xFF, f);
    fputc((v >> 16) & 0xFF, f); fputc((v >> 24) & 0xFF, f);
}
static void put_u16(FILE *f, unsigned int v)
{
    fputc(v & 0xFF, f); fputc((v >> 8) & 0xFF, f);
}
static void put_tag(FILE *f, const char *tag) { fwrite(tag, 1, 4, f); }

static bool write_wav(const char *path, const float *samples, int count)
{
    FILE *f = fopen(path, "wb");
    if (!f) { fprintf(stderr, "cannot create %s\n", path); return false; }

    unsigned int dataLen = (unsigned int)count * 2;
    put_tag(f, "RIFF"); put_u32(f, 36 + dataLen); put_tag(f, "WAVE");
    put_tag(f, "fmt "); put_u32(f, 16); put_u16(f, 1);
    put_u16(f, 1);
    put_u32(f, SAMPLE_RATE);
    put_u32(f, SAMPLE_RATE * 2);
    put_u16(f, 2);
    put_u16(f, 16);
    put_tag(f, "data"); put_u32(f, dataLen);

    for (int i = 0; i < count; i++) {
        float s = samples[i];
        if (s > 1.0f) s = 1.0f;
        if (s < -1.0f) s = -1.0f;
        int v = (int)(s * 32767.0f);
        put_u16(f, (unsigned int)(v & 0xFFFF));
    }
    fclose(f);
    printf("wrote %s (%.2f s)\n", path, (float)count / SAMPLE_RATE);
    return true;
}

/* ---------- 單個「啵」 ---------- */
/*
 * 在 buf[start..start+len) 疊加一個 bloop：
 *   - 頻率線性由 f0 升至 f1（氣泡上升感）
 *   - 包絡：極快 attack（避免爆音）+ 指數衰減
 *   - 疊 15% 二次泛音增加厚度
 */
static void add_bloop(float *buf, int start, int len,
                      float f0, float f1, float amp)
{
    float phase = 0.0f;
    for (int i = 0; i < len; i++) {
        int idx = start + i;
        float t = (float)i / (float)len;              /* 0..1 */
        float freq = f0 + (f1 - f0) * t;
        phase += 2.0f * PI * freq / SAMPLE_RATE;
        float ts = (float)i / SAMPLE_RATE;            /* 秒 */
        float env = (1.0f - expf(-ts * 900.0f)) * expf(-ts * 22.0f);
        float s = sinf(phase) * 0.85f + sinf(phase * 2.0f) * 0.15f;
        buf[idx] += s * env * amp;
    }
}

/* 配置一個固定長度（秒）的緩衝區 */
static float *make_buffer(float seconds)
{
    int n = (int)(seconds * SAMPLE_RATE);
    float *buf = calloc((size_t)n, sizeof(float));
    return buf;
}

/* ---------- 候選 1：單聲「啵」（低→高） ---------- */
static void gen_bubble_1(const char *path)
{
    float *buf = make_buffer(0.4f);
    if (!buf) return;
    int len = (int)(0.16f * SAMPLE_RATE);
    add_bloop(buf, 0, len, 250.0f, 700.0f, 0.85f);
    write_wav(path, buf, (int)(0.4f * SAMPLE_RATE));
    free(buf);
}

/* ---------- 候選 2：「啵啵啵」（三聲，音高漸升） ---------- */
static void gen_bubble_2(const char *path)
{
    float *buf = make_buffer(0.8f);
    if (!buf) return;
    int len = (int)(0.15f * SAMPLE_RATE);
    int gap = (int)(0.17f * SAMPLE_RATE);   /* 每聲間隔 */
    add_bloop(buf, 0 * gap,        len, 260.0f, 680.0f, 0.80f);
    add_bloop(buf, 1 * gap + 0,    len, 300.0f, 760.0f, 0.80f);
    add_bloop(buf, 2 * gap + 0,    len, 340.0f, 840.0f, 0.80f);
    write_wav(path, buf, (int)(0.8f * SAMPLE_RATE));
    free(buf);
}

/* ---------- 候選 3：短促高音「啵」（可愛 pops） ---------- */
static void gen_bubble_3(const char *path)
{
    float *buf = make_buffer(0.4f);
    if (!buf) return;
    int len = (int)(0.09f * SAMPLE_RATE);
    add_bloop(buf, 0, len, 500.0f, 1100.0f, 0.85f);
    write_wav(path, buf, (int)(0.4f * SAMPLE_RATE));
    free(buf);
}

/* ---------- 候選 4：氣泡滾滾（六聲漸快，像水滾） ---------- */
static void gen_bubble_4(const char *path)
{
    float *buf = make_buffer(1.2f);
    if (!buf) return;

    /* 六聲：間隔漸短、音高各異 */
    static const float starts[]  = { 0.00f, 0.13f, 0.24f, 0.34f, 0.43f, 0.51f };
    static const float f0s[]     = { 220, 260, 240, 300, 280, 320 };
    static const float f1s[]     = { 520, 580, 560, 640, 620, 700 };
    int len = (int)(0.10f * SAMPLE_RATE);

    for (int i = 0; i < 6; i++) {
        int start = (int)(starts[i] * SAMPLE_RATE);
        add_bloop(buf, start, len, f0s[i], f1s[i], 0.75f);
    }
    write_wav(path, buf, (int)(1.2f * SAMPLE_RATE));
    free(buf);
}

int main(int argc, char **argv)
{
    const char *outDir = (argc > 1) ? argv[1] : "assets/audio/candidates";
    char path[512];

    srand(54321);

    snprintf(path, sizeof(path), "%s/bubble_1.wav", outDir);
    gen_bubble_1(path);

    snprintf(path, sizeof(path), "%s/bubble_2.wav", outDir);
    gen_bubble_2(path);

    snprintf(path, sizeof(path), "%s/bubble_3.wav", outDir);
    gen_bubble_3(path);

    snprintf(path, sizeof(path), "%s/bubble_4.wav", outDir);
    gen_bubble_4(path);

    return 0;
}
