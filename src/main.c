/*
 * main.c - 遊戲進入點與主迴圈
 * 分支：feat/game-logic（主迴圈）整合各模組
 *
 * 主迴圈流程：
 *   1. game_update()   更新遊戲狀態（計時）
 *   2. 生成食物         依 game_should_spawn_food()（伴隨水花音效）
 *   3. entity_update() 更新所有物件位置
 *   4. 碰撞偵測         魚吃到食物 → 計分 + 音效
 *   4.5 音訊控制        M 靜音、- / = 音量、BGM 循環
 *   5. renderer 繪製    背景、物件、UI
 */
#include <stdio.h>
#include "raylib.h"
#include "game.h"
#include "entity.h"
#include "physics.h"
#include "renderer.h"
#include "audio.h"

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600
#define MAX_ENTITIES  128
#define MAX_FISH      5

int main(void)
{
    renderer_init(SCREEN_WIDTH, SCREEN_HEIGHT, "2D 餵魚遊戲 (v0.1 骨架)");
    audio_init();

    Game game;
    game_init(&game);

    /* 物件池：固定大小，用 active 旗標回收 */
    static Entity entities[MAX_ENTITIES];
    for (int i = 0; i < MAX_ENTITIES; i++) {
        entities[i].active = false;
    }

    /* 生成初始魚群 */
    int fishCount = 0;
    for (int i = 0; i < MAX_ENTITIES && fishCount < MAX_FISH; i++) {
        if (!entities[i].active) {
            entity_init(&entities[i], ENTITY_FISH,
                        (float)GetRandomValue(0, SCREEN_WIDTH - 40),
                        (float)GetRandomValue(SCREEN_HEIGHT / 2, SCREEN_HEIGHT - 60));
            entities[i].vx = (float)GetRandomValue(-80, 80);
            entities[i].vy = (float)GetRandomValue(-20, 20);
            fishCount++;
        }
    }

    /* ===== 主迴圈 ===== */
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        /* 1. 更新遊戲狀態（計時、倒數） */
        game_update(&game, dt);

        /* 2. 定時生成食物（食物落水 → 水花音效） */
        if (game_should_spawn_food(&game)) {
            for (int i = 0; i < MAX_ENTITIES; i++) {
                if (!entities[i].active) {
                    entity_init(&entities[i], ENTITY_FOOD,
                                (float)GetRandomValue(0, SCREEN_WIDTH - 8), 0.0f);
                    audio_play(SOUND_SPLASH);
                    break;
                }
            }
        }

        /* 2.5 音訊：維持 BGM 循環 */
        audio_update();

        /* 3. 更新所有物件 + 邊界處理 */
        for (int i = 0; i < MAX_ENTITIES; i++) {
            if (!entities[i].active) continue;

            entity_update(&entities[i], dt);

            if (entities[i].type == ENTITY_FISH) {
                /* 魚：左右撞牆反彈，限制在下半部水域 */
                if (entities[i].x <= 0.0f ||
                    entities[i].x + entities[i].width >= SCREEN_WIDTH) {
                    entities[i].vx = -entities[i].vx;
                }
                if (entities[i].y <= SCREEN_HEIGHT / 2.0f ||
                    entities[i].y + entities[i].height >= SCREEN_HEIGHT) {
                    entities[i].vy = -entities[i].vy;
                }
            } else if (entities[i].type == ENTITY_FOOD) {
                /* 食物：沉到海底就消失 */
                if (entities[i].y + entities[i].height >= SCREEN_HEIGHT) {
                    entities[i].active = false;
                }
            }
        }

        /* 4. 碰撞偵測：魚吃食物 */
        for (int i = 0; i < MAX_ENTITIES; i++) {
            if (!entities[i].active || entities[i].type != ENTITY_FISH) continue;

            for (int j = 0; j < MAX_ENTITIES; j++) {
                if (!entities[j].active || entities[j].type != ENTITY_FOOD) continue;

                if (entity_collides(&entities[i], &entities[j])) {
                    entities[j].active = false;      /* 食物被吃掉 */
                    game_on_food_eaten(&game);       /* 計分 */
                    audio_play(SOUND_EAT);           /* 吃食物音效 */
                }
            }
        }

        /* 4.5 音訊控制：M 靜音切換、- / = 調整音量 */
        if (IsKeyPressed(KEY_M)) {
            audio_toggle_muted();
        }
        if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) {
            audio_set_volume(audio_get_volume() - 0.1f);
        }
        if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) {
            audio_set_volume(audio_get_volume() + 0.1f);
        }

        /* 5. 繪製 */
        renderer_begin();
        renderer_draw_background();

        for (int i = 0; i < MAX_ENTITIES; i++) {
            renderer_draw_entity(&entities[i]);
        }

        renderer_draw_text(TextFormat("分數: %d", game.score), 10, 10, 24, 255, 255, 255);
        renderer_draw_text(TextFormat("時間: %.0f", game.timeLeft), 10, 40, 24, 255, 255, 255);

        /* 音量／靜音狀態提示 */
        if (audio_is_muted()) {
            renderer_draw_text("已靜音（按 M 取消）", 10, SCREEN_HEIGHT - 30, 18, 255, 100, 100);
        } else {
            renderer_draw_text(TextFormat("音量: %.0f%%（M 靜音、- / = 調整）",
                                          audio_get_volume() * 100.0f),
                               10, SCREEN_HEIGHT - 30, 18, 255, 255, 255);
        }

        if (game.state == GAME_STATE_GAME_OVER) {
            renderer_draw_text("時間到！", SCREEN_WIDTH / 2 - 60, SCREEN_HEIGHT / 2 - 20, 40, 255, 255, 255);
        }

        renderer_end();
    }

    audio_shutdown();
    renderer_close();
    return 0;
}
