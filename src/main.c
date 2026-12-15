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
#define MAX_FISH      5

int main(void)
{
    renderer_init(SCREEN_WIDTH, SCREEN_HEIGHT, "2D 餵魚遊戲 (v0.1 骨架)");
    audio_init();

    Game game;
    game_init(&game);

    /* 物件池：固定容量，free-index stack 讓 spawn／回收都是 O(1) */
    static EntityPool pool;
    entity_pool_init(&pool);

    /* 生成初始魚群 */
    for (int i = 0; i < MAX_FISH; i++) {
        Entity *f = entity_pool_spawn(&pool, ENTITY_FISH,
                        (float)GetRandomValue(0, SCREEN_WIDTH - 40),
                        (float)GetRandomValue(SCREEN_HEIGHT / 2, SCREEN_HEIGHT - 60));
        if (f == NULL) break;   /* 池滿（理論上不會：MAX_FISH 遠小於容量） */
        f->vx = (float)GetRandomValue(-80, 80);
        f->vy = (float)GetRandomValue(-20, 20);
    }

    /* ===== 主迴圈 ===== */
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        /* 1. 更新遊戲狀態（計時、倒數） */
        game_update(&game, dt);

        /* 2. 定時生成食物（物件池 O(1) 取槽；池滿時忽略此次生成） */
        if (game_should_spawn_food(&game)) {
            Entity *food = entity_pool_spawn(&pool, ENTITY_FOOD,
                              (float)GetRandomValue(0, SCREEN_WIDTH - 8), 0.0f);
            if (food != NULL) {
                audio_play(SOUND_SPLASH);   /* 食物落水 → 水花音效 */
            }
        }

        /* 2.5 音訊：維持 BGM 循環 */
        audio_update();

        /* 3. 更新所有物件 + 邊界處理（迭代掃描 active，容量 128 成本可忽略） */
        for (int i = 0; i < ENTITY_POOL_CAPACITY; i++) {
            if (!pool.items[i].active) continue;

            /* 魚的 AI：追逐最近食物／隨機游動（只改速度） */
            if (pool.items[i].type == ENTITY_FISH) {
                entity_update_ai(&pool.items[i], pool.items, ENTITY_POOL_CAPACITY, dt);
            }

            entity_update(&pool.items[i], dt);

            if (pool.items[i].type == ENTITY_FISH) {
                /* 魚：左右撞牆反彈，限制在下半部水域 */
                if (pool.items[i].x <= 0.0f ||
                    pool.items[i].x + pool.items[i].width >= SCREEN_WIDTH) {
                    pool.items[i].vx = -pool.items[i].vx;
                }
                if (pool.items[i].y <= SCREEN_HEIGHT / 2.0f ||
                    pool.items[i].y + pool.items[i].height >= SCREEN_HEIGHT) {
                    pool.items[i].vy = -pool.items[i].vy;
                }
            } else if (pool.items[i].type == ENTITY_FOOD) {
                /* 食物：沉到海底就回收 */
                if (pool.items[i].y + pool.items[i].height >= SCREEN_HEIGHT) {
                    entity_pool_free(&pool, i);
                }
            }
        }

        /* 4. 碰撞偵測：魚吃食物 */
        for (int i = 0; i < ENTITY_POOL_CAPACITY; i++) {
            if (!pool.items[i].active || pool.items[i].type != ENTITY_FISH) continue;

            for (int j = 0; j < ENTITY_POOL_CAPACITY; j++) {
                if (!pool.items[j].active || pool.items[j].type != ENTITY_FOOD) continue;

                if (entity_collides(&pool.items[i], &pool.items[j])) {
                    entity_pool_free(&pool, j);      /* 食物被吃掉 → 回收槽位 */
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

        for (int i = 0; i < ENTITY_POOL_CAPACITY; i++) {
            renderer_draw_entity(&pool.items[i]);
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
