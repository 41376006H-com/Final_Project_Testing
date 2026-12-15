/*
 * gen_crunch.c - 「卡滋」薯片脆音音效候選產生器
 * 分支：feat/audio
 *
 * 用途：產生多種 crunchy / chip-crunch 風格的吃食物音效候選，供試聽挑選。
 *       輸出到 assets/audio/candidates/。
 *
 * 合成原理：一次「咬」= 一連串極短的高頻噪音爆點（模擬薯片碎裂），
 *           外層包絡快速 attack + 指數衰減；多次咬合成「 continuously 咀嚼」。
 *           用一極性高通濾波器把能量集中在 1~4kHz（薯片脆音的頻段）。
 *
 * 編譯：gcc -O2 tools/gen_crunch.c -o build/gen_crunch.exe -lm
 * 執行：build\gen_crunch.exe assets\audio\candidates
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>

#define SAMPLE_RATE 44100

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

/* ---------- 一極性高通濾波（把低頻去掉，留下脆亮的高頻） ---------- */
static void highpass(float *buf, int len, float cutoff)
{
    /* 單極點：y[n] = a*(y[n-1] + x[n] - x[n-1]) */
    float rc = 1.0f / (2.0f * 3.14159265358979f * cutoff);
    float dt = 1.0f / SAMPLE_RATE;
    float a = rc / (rc + dt);
    float y1 = 0.0f, x1 = 0.0f;
    for (int i = 0; i < len; i++) {
        float x = buf[i];
        float y = a * (y1 + x - x1);
        buf[i] = y;
        y1 = y; x1 = x;
    }
}

/* ---------- 一次「咬」：高頻噪音爆點 + 內部細碎裂 ---------- */
/*
 * 在 buf[start..start+len) 疊加一次咬：
 *   - 主體：白噪音，極快 attack + 指數衰減包絡
 *   - 內部再疊 2~4 個更短的「碎裂」爆點，增加卡滋層次
 */
static void add_bite(float *buf, int start, int len, float amp)
{
    for (int i = 0; i < len; i++) {
        int idx = start + i;
        if (idx < 0 || idx >= start + len) continue;
        float ts = (float)i / SAMPLE_RATE;
        /* 包絡：attack 約 0.5ms，衰減約 25ms */
        float env = (1.0f - expf(-ts * 2000.0f)) * expf(-ts * 40.0f);
        float noise = ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;
        buf[idx] += noise * env * amp;
    }

    /* 內部細碎裂：在咬的範圍內隨機撒幾個更短、更亮的爆點 */
    int cracks = 2 + (rand() % 3);   /* 2~4 個 */
    for (int c = 0; c < cracks; c++) {
        int offset = rand() % (len / 2);
        int clen = 40 + rand() % 120;          /* 約 1~3ms */
        float camp = amp * (0.4f + 0.4f * ((float)rand() / RAND_MAX));
        for (int i = 0; i < clen; i++) {
            int idx = start + offset + i;
            if (idx < 0 || idx >= start + len) continue;
            float ts = (float)i / SAMPLE_RATE;
            float env = expf(-ts * 300.0f);     /* 極快衰減 */
            float noise = ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;
            buf[idx] += noise * env * camp;
        }
    }
}

/* ---------- 候選 1：單口脆咬 ---------- */
static void gen_crunch_1(const char *path)
{
    int total = (int)(0.35f * SAMPLE_RATE);
    float *buf = calloc((size_t)total, sizeof(float));
    if (!buf) return;
    int len = (int)(0.06f * SAMPLE_RATE);
    add_bite(buf, 0, len, 0.9f);
    highpass(buf, total, 1200.0f);
    write_wav(path, buf, total);
    free(buf);
}

/* ---------- 候選 2：兩口卡滋 ---------- */
static void gen_crunch_2(const char *path)
{
    int total = (int)(0.6f * SAMPLE_RATE);
    float *buf = calloc((size_t)total, sizeof(float));
    if (!buf) return;
    int len = (int)(0.055f * SAMPLE_RATE);
    int gap = (int)(0.16f * SAMPLE_RATE);
    add_bite(buf, 0,          len, 0.85f);
    add_bite(buf, gap,        len, 0.80f);
    highpass(buf, total, 1200.0f);
    write_wav(path, buf, total);
    free(buf);
}

/* ---------- 候選 3：三口咀嚼（薯片連咬） ---------- */
static void gen_crunch_3(const char *path)
{
    int total = (int)(0.85f * SAMPLE_RATE);
    float *buf = calloc((size_t)total, sizeof(float));
    if (!buf) return;
    int len = (int)(0.05f * SAMPLE_RATE);
    int gap = (int)(0.13f * SAMPLE_RATE);
    add_bite(buf, 0 * gap,        len, 0.85f);
    add_bite(buf, 1 * gap,        len, 0.80f);
    add_bite(buf, 2 * gap,        len, 0.75f);
    highpass(buf, total, 1200.0f);
    write_wav(path, buf, total);
    free(buf);
}

/* ---------- 候選 4：持續咀嚼（多口細碎，像一直吃） ---------- */
static void gen_crunch_4(const char *path)
{
    int total = (int)(1.2f * SAMPLE_RATE);
    float *buf = calloc((size_t)total, sizeof(float));
    if (!buf) return;
    int len = (int)(0.04f * SAMPLE_RATE);
    /* 六口，間隔漸短、力度遞減，模擬 continuously 咀嚼 */
    static const float starts[] = { 0.00f, 0.11f, 0.21f, 0.30f, 0.38f, 0.45f };
    for (int i = 0; i < 6; i++) {
        int start = (int)(starts[i] * SAMPLE_RATE);
        float amp = 0.85f - 0.06f * i;
        add_bite(buf, start, len, amp);
    }
    highpass(buf, total, 1200.0f);
    write_wav(path, buf, total);
    free(buf);
}

int main(int argc, char **argv)
{
    const char *outDir = (argc > 1) ? argv[1] : "assets/audio/candidates";
    char path[512];

    srand(98765);   /* 固定種子，結果可重現 */

    snprintf(path, sizeof(path), "%s/crunch_1.wav", outDir);
    gen_crunch_1(path);

    snprintf(path, sizeof(path), "%s/crunch_2.wav", outDir);
    gen_crunch_2(path);

    snprintf(path, sizeof(path), "%s/crunch_3.wav", outDir);
    gen_crunch_3(path);

    snprintf(path, sizeof(path), "%s/crunch_4.wav", outDir);
    gen_crunch_4(path);

    return 0;
}
