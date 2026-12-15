/*
 * audition.c - 音效試聽工具
 * 分支：feat/audio
 *
 * 用途：自動輪播 assets/audio/candidates/ 內的候選音效，
 *       讓使用者挑選喜歡的「吃食物」音效。
 *       空白鍵可重播目前音效，關閉視窗結束。
 *
 * 編譯：gcc -O2 tools/audition.c -I <raylib include> -o build/audition.exe ...
 * 執行：build\audition.exe（需在工作目錄，才能讀到 assets/）
 */
#include "raylib.h"
#include <stdio.h>

typedef struct {
    const char *file;
    const char *label;
} Candidate;

int main(void)
{
    InitWindow(640, 220, "Sound Audition");
    InitAudioDevice();
    SetTargetFPS(60);

    static const Candidate cands[] = {
        { "assets/audio/candidates/eat_real_a.wav", "A. Real chip bite (clean, isolated)" },
        { "assets/audio/candidates/eat_real_b.wav", "B. Real chip bite (loud, single)" },
        { "assets/audio/candidates/eat_real_c.wav", "C. Real chip crunch (big, thick)" },
    };
    const int n = (int)(sizeof(cands) / sizeof(cands[0]));

    Sound sounds[16];
    int loadedCount = 0;
    for (int i = 0; i < n; i++) {
        sounds[i] = LoadSound(cands[i].file);
        if (sounds[i].frameCount > 0) loadedCount++;
        else printf("skip (load failed): %s\n", cands[i].file);
    }
    if (loadedCount == 0) {
        printf("No candidate sounds found. Check assets/audio/candidates/.\n");
    }

    int idx = 0;
    float timer = 0.0f;
    const float playDur = 1.3f;   /* 每聲播放時長 */
    const float gap = 0.6f;       /* 換檔間隔 */
    bool playing = false;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        timer += dt;

        if (loadedCount > 0) {
            if (!playing && timer >= gap) {
                PlaySound(sounds[idx]);
                printf("playing: %s\n", cands[idx].label);
                playing = true;
                timer = 0.0f;
            }
            if (playing && timer >= playDur) {
                playing = false;
                timer = 0.0f;
                idx = (idx + 1) % n;
            }
            if (IsKeyPressed(KEY_SPACE)) {   /* 重播目前 */
                PlaySound(sounds[idx]);
                playing = true;
                timer = 0.0f;
            }
        }

        BeginDrawing();
        ClearBackground((Color){ 30, 30, 40, 255 });
        DrawText("SOUND AUDITION  (auto-cycling, SPACE = replay)", 12, 14, 18, RAYWHITE);

        if (loadedCount > 0) {
            DrawText(cands[idx].label, 12, 60, 26, YELLOW);
            DrawText(playing ? "> playing..." : "> waiting...", 12, 110, 20, LIGHTGRAY);
            DrawText("Listen, then close this window and tell me the number.",
                     12, 150, 16, GRAY);
        } else {
            DrawText("No candidates found.", 12, 60, 22, RED);
        }
        EndDrawing();
    }

    for (int i = 0; i < n; i++) {
        if (sounds[i].frameCount > 0) UnloadSound(sounds[i]);
    }
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
