/*
 * trim_wav.c - 從 24-bit WAV 裁剪一段、轉為 16-bit PCM WAV
 * 用法：trim_wav.exe <input.wav> <start_ms> <len_ms> <output.wav> [normalize]
 *   normalize：選填，將峰值正規化到 -1 dBFS（讓音量一致）
 * 裁剪處會加 5ms 淡入、40ms 淡出，避免爆音。
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

static uint32_t rd32(const uint8_t *p){ return p[0]|(p[1]<<8)|(p[2]<<16)|((uint32_t)p[3]<<24); }
static uint16_t rd16(const uint8_t *p){ return p[0]|(p[1]<<8); }
static void wr32(uint8_t *p, uint32_t v){ p[0]=v&0xFF; p[1]=(v>>8)&0xFF; p[2]=(v>>16)&0xFF; p[3]=(v>>24)&0xFF; }
static void wr16(uint8_t *p, uint16_t v){ p[0]=v&0xFF; p[1]=(v>>8)&0xFF; }

/* 讀 24-bit 取樣並符號擴展為 float（-1.0 ~ 1.0） */
static float read24(const uint8_t *buf, long off)
{
    int32_t raw = (int32_t)buf[off] | ((int32_t)buf[off+1] << 8) | ((int32_t)buf[off+2] << 16);
    if (raw & 0x800000) raw |= (int32_t)0xFF000000;
    return (float)raw / 8388608.0f;   /* 2^23 */
}

int main(int argc, char **argv)
{
    if (argc < 5) {
        fprintf(stderr, "用法: %s <input.wav> <start_ms> <len_ms> <output.wav> [normalize]\n", argv[0]);
        return 1;
    }
    const char *inPath  = argv[1];
    long startMs = atol(argv[2]);
    long lenMs   = atol(argv[3]);
    const char *outPath = argv[4];
    int normalize = (argc >= 6);

    FILE *f = fopen(inPath, "rb");
    if (!f) { fprintf(stderr, "無法開啟 %s\n", inPath); return 1; }
    fseek(f, 0, SEEK_END);
    long fsz = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *buf = malloc(fsz);
    if (fread(buf, 1, fsz, f) != (size_t)fsz) { fprintf(stderr, "讀檔失敗\n"); return 1; }
    fclose(f);

    if (memcmp(buf, "RIFF", 4) || memcmp(buf+8, "WAVE", 4)) { fprintf(stderr, "非 WAV\n"); return 1; }

    long pos = 12, srate = 0, bits = 0, channels = 0;
    long dataStart = 0, dataLen = 0;
    while (pos + 8 <= fsz) {
        char id[5] = {0};
        memcpy(id, buf+pos, 4);
        uint32_t sz = rd32(buf+pos+4);
        if (!strcmp(id, "fmt ")) {
            channels = rd16(buf+pos+10);
            srate    = (int)rd32(buf+pos+12);
            bits     = rd16(buf+pos+22);
        } else if (!strcmp(id, "data")) {
            dataStart = pos+8;
            dataLen   = sz;
        }
        pos += 8 + sz + (sz & 1);
    }
    if (bits != 24 || channels != 1) { fprintf(stderr, "僅支援 24-bit mono\n"); return 1; }

    long nSamples   = dataLen / 3;
    long startSample = (startMs * srate) / 1000;
    long lenSamples  = (lenMs * srate) / 1000;
    if (startSample + lenSamples > nSamples) lenSamples = nSamples - startSample;
    if (lenSamples <= 0) { fprintf(stderr, "裁剪範圍無效\n"); return 1; }

    /* 讀出裁剪區間為 float */
    float *seg = malloc(sizeof(float) * lenSamples);
    float peak = 0;
    for (long i = 0; i < lenSamples; i++) {
        float s = read24(buf, dataStart + (startSample + i) * 3);
        seg[i] = s;
        float a = fabsf(s);
        if (a > peak) peak = a;
    }
    free(buf);

    /* 正規化增益 */
    float gain = 1.0f;
    if (normalize && peak > 1e-6f) gain = 0.891f / peak;   /* -1 dBFS ≈ 0.891 */

    /* 淡入淡出取樣數 */
    long fadeIn  = (5 * srate) / 1000;   if (fadeIn  > lenSamples/2) fadeIn  = lenSamples/2;
    long fadeOut = (40 * srate) / 1000;  if (fadeOut > lenSamples/2) fadeOut = lenSamples/2;

    /* 轉 16-bit */
    int16_t *out = malloc(sizeof(int16_t) * lenSamples);
    for (long i = 0; i < lenSamples; i++) {
        float s = seg[i] * gain;
        float env = 1.0f;
        if (i < fadeIn)            env = (float)i / fadeIn;
        else if (i >= lenSamples - fadeOut) env = (float)(lenSamples - i) / fadeOut;
        s *= env;
        if (s > 1.0f) s = 1.0f;
        if (s < -1.0f) s = -1.0f;
        float v = s * 32767.0f;
        out[i] = (int16_t)(v >= 0 ? v + 0.5f : v - 0.5f);
    }
    free(seg);

    /* 寫 16-bit PCM WAV */
    long dataSize = lenSamples * 2;
    long fileSz   = 44 + dataSize;
    uint8_t *w = malloc(fileSz);
    memcpy(w, "RIFF", 4);
    wr32(w+4, (uint32_t)(fileSz - 8));
    memcpy(w+8, "WAVE", 4);
    memcpy(w+12, "fmt ", 4);
    wr32(w+16, 16);            /* fmt chunk size */
    wr16(w+20, 1);             /* PCM */
    wr16(w+22, 1);             /* mono */
    wr32(w+24, (uint32_t)srate);
    wr32(w+28, (uint32_t)(srate * 2));   /* byte rate */
    wr16(w+32, 2);             /* block align */
    wr16(w+34, 16);            /* bits */
    memcpy(w+36, "data", 4);
    wr32(w+40, (uint32_t)dataSize);
    memcpy(w+44, out, dataSize);

    FILE *o = fopen(outPath, "wb");
    if (!o) { fprintf(stderr, "無法寫入 %s\n", outPath); return 1; }
    fwrite(w, 1, fileSz, o);
    fclose(o);
    free(w); free(out);

    printf("已輸出 %s：%ld ms（%ld samples, %ld Hz, 16-bit%s, peak=%.3f, gain=%.3f）\n",
           outPath, lenMs, lenSamples, (long)srate, normalize ? ", normalize" : "", peak, gain);
    return 0;
}