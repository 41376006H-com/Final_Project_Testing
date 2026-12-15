/*
 * analyze_wav.c - 分析 24-bit WAV 的短期能量（RMS），找出咬脆聲的峰值位置
 * 用法：analyze_wav.exe <input.wav>
 * 輸出：每 25ms 視窗的 RMS（換算成 0~100 的相對能量），標示候選「一口」區段
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

static uint32_t rd32(const uint8_t *p){ return p[0]|(p[1]<<8)|(p[2]<<16)|((uint32_t)p[3]<<24); }
static uint16_t rd16(const uint8_t *p){ return p[0]|(p[1]<<8); }

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "用法: %s <input.wav>\n", argv[0]); return 1; }

    FILE *f = fopen(argv[1], "rb");
    if (!f) { fprintf(stderr, "無法開啟 %s\n", argv[1]); return 1; }

    fseek(f, 0, SEEK_END);
    long fsz = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *buf = malloc(fsz);
    fread(buf, 1, fsz, f);
    fclose(f);

    if (memcmp(buf, "RIFF", 4) || memcmp(buf+8, "WAVE", 4)) {
        fprintf(stderr, "非 WAV 檔\n"); return 1;
    }

    /* 遍歷 chunk 找 fmt 與 data */
    long pos = 12;
    int channels=0, bits=0, srate=0, audioFmt=0;
    long dataStart=0, dataLen=0;
    while (pos + 8 <= fsz) {
        char id[5] = {0};
        memcpy(id, buf+pos, 4);
        uint32_t sz = rd32(buf+pos+4);
        if (!strcmp(id, "fmt ")) {
            audioFmt = rd16(buf+pos+8);
            channels = rd16(buf+pos+10);
            srate    = (int)rd32(buf+pos+12);
            bits     = rd16(buf+pos+22);
        } else if (!strcmp(id, "data")) {
            dataStart = pos+8;
            dataLen   = sz;
        }
        pos += 8 + sz + (sz & 1);
    }

    printf("格式: %d-bit, %d ch, %d Hz, dataLen=%ld\n", bits, channels, srate, dataLen);
    if (bits != 24) { fprintf(stderr, "此工具僅支援 24-bit\n"); return 1; }

    long nSamples = dataLen / 3;          /* 24-bit mono: 3 bytes/sample */
    long totalMs  = (long)(nSamples * 1000 / srate);
    printf("總時長: %ld ms (%ld samples)\n\n", totalMs, nSamples);

    /* 每 25ms 一個視窗，計算 RMS */
    int winMs = 25;
    long winSamples = srate * winMs / 1000;
    double maxRms = 0;
    double *rms = malloc(sizeof(double) * (nSamples/winSamples + 2));
    int nWin = 0;
    for (long start = 0; start + winSamples <= nSamples; start += winSamples) {
        double sum = 0;
        for (long i = 0; i < winSamples; i++) {
            long off = dataStart + start*3 + i*3;
            int32_t raw = (int32_t)buf[off] | ((int32_t)buf[off+1] << 8) | ((int32_t)buf[off+2] << 16);
            if (raw & 0x800000) raw |= (int32_t)0xFF000000;   /* 24-bit 符號擴展 */
            sum += (double)raw * raw;
        }
        double r = sqrt(sum / winSamples);
        rms[nWin++] = r;
        if (r > maxRms) maxRms = r;
    }

    printf("時間(ms)  能量條 (相對最大 RMS)\n");
    for (int w = 0; w < nWin; w++) {
        int t = w * winMs;
        int bars = (int)(rms[w] / maxRms * 50.0);
        /* 只印出有聲音的視窗 */
        if (rms[w] > maxRms * 0.02) {
            printf("%6d  ", t);
            for (int b = 0; b < bars; b++) putchar('#');
            printf("  %.3f\n", rms[w]);
        }
    }

    free(buf); free(rms);
    return 0;
}