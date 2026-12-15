/*
 * main.c - 遊戲進入點與主迴圈
 * 分支：feat/game-logic（主迴圈）整合各模組
 *
 * 狀態機：MENU → PLAYING → GAME_OVER →（重新開始）→ PLAYING
 *   - MENU／GAME_OVER：按 ENTER 或 SPACE 開始／重新開始
 *   - PLAYING：計時、定時生成食物、魚 AI、碰撞計分
 *
 * 主迴圈流程（PLAYING）：
 *   1. game_update()   更新遊戲狀態（計時、難度遞增）
 *   2. 生成食物         依 game_should_spawn_food()（伴隨水花音效）
 *   3. entity_update() 更新所有物件位置
 *   4. 碰撞偵測         魚吃到食物 → 計分 + 音效
 *   4.5 音訊控制        M 靜音、- / = 音量、BGM 循環
 *   5. renderer 繪製    背景、物件、UI（含最高分）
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
#define MAX_FISH      5     /* 起始魚群數量 */
#define MAX_FISH_CAP  12    /* 難度遞增上限：魚最多增加到此數量 */

/* 生成初始魚群（數量依參數） */
static void spawn_fish_group(EntityPool *pool, int count)
{
    for (int i = 0; i < count; i++) {
        Entity *f = entity_pool_spawn(pool, ENTITY_FISH,
                        (float)GetRandomValue(0, SCREEN_WIDTH - 40),
                        (float)GetRandomValue(SCREEN_HEIGHT / 2, SCREEN_HEIGHT - 60));
        if (f == NULL) break;   /* 池滿（理論上不會） */
        f->vx = (float)GetRandomValue(-80, 80);
        f->vy = (float)GetRandomValue(-20, 20);
    }
}

/* 計算目前物件池中的魚數量 */
static int count_fish(const EntityPool *pool)
{
    int n = 0;
    for (int i = 0; i < ENTITY_POOL_CAPACITY; i++) {
        if (pool->items[i].active && pool->items[i].type == ENTITY_FISH) n++;
    }
    return n;
}

/* 依經過時間線性增加魚的目標數量（MAX_FISH → MAX_FISH_CAP） */
static int target_fish_count(float elapsed)
{
    const float ramp = 60.0f;   /* 60 秒內從起始數量增到上限 */
    float t = elapsed / ramp;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    int count = MAX_FISH + (int)((MAX_FISH_CAP - MAX_FISH) * t);
    if (count > MAX_FISH_CAP) count = MAX_FISH_CAP;
    return count;
}

int main(void)
{
    renderer_init(SCREEN_WIDTH, SCREEN_HEIGHT, "2D 餵魚遊戲");
    audio_init();

    Game game;
    game_init(&game);

    /* 物件池：固定容量，free-index stack 讓 spawn／回收都是 O(1) */
    static EntityPool pool;
    entity_pool_init(&pool);

    /* ===== 主迴圈 ===== */
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        /* --- 狀態切換：MENU／GAME_OVER 按 ENTER 或 SPACE 開始／重新開始 --- */
        bool startPressed = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);

        if (game.state == GAME_STATE_MENU && startPressed) {
            game_start(&game);
            entity_pool_init(&pool);          /* 重置物件池 */
            spawn_fish_group(&pool, MAX_FISH); /* 生成初始魚群 */
        }
        else if (game.state == GAME_STATE_GAME_OVER && startPressed) {
            game_start(&game);
            entity_pool_init(&pool);
            spawn_fish_group(&pool, MAX_FISH);
        }

        /* --- PLAYING：遊戲邏輯更新 --- */
        if (game.state == GAME_STATE_PLAYING) {
            /* 1. 更新遊戲狀態（計時、難度遞增） */
            game_update(&game, dt);

            /* 2. 定時生成食物（物件池 O(1) 取槽；池滿時忽略此次生成） */
            if (game_should_spawn_food(&game)) {
                Entity *food = entity_pool_spawn(&pool, ENTITY_FOOD,
                                  (float)GetRandomValue(0, SCREEN_WIDTH - 8), 0.0f);
                if (food != NULL) {
                    audio_play(SOUND_SPLASH);   /* 食物落水 → 水花音效 */
                }
            }

            /* 2.4 難度遞增：魚的數量隨時間增加（不超過上限） */
            int currentFish = count_fish(&pool);
            int target = target_fish_count(game.elapsed);
            if (currentFish < target) {
                spawn_fish_group(&pool, 1);   /* 每次補一隻，平滑增加 */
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
        }

        /* 4.5 音訊控制：M 靜音切換、- / = 調整音量（任何狀態都可用） */
        if (IsKeyPressed(KEY_M)) {
            audio_toggle_muted();
        }
        if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) {
            audio_set_volume(audio_get_volume() - 0.1f);
        }
        if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) {
            audio_set_volume(audio_get_volume() + 0.1f);
        }
        if (game.state == GAME_STATE_PLAYING) audio_update();

        /* 5. 繪製 */
        renderer_begin();
        renderer_draw_background();

        /* 物件（PLAYING／GAME_OVER 都畫，GAME_OVER 保留最後畫面） */
        for (int i = 0; i < ENTITY_POOL_CAPACITY; i++) {
            renderer_draw_entity(&pool.items[i]);
        }

        if (game.state == GAME_STATE_MENU) {
            /* --- 選單畫面 --- */
            renderer_draw_text_centered("2D 餵魚遊戲", SCREEN_HEIGHT / 2 - 80, 48, 255, 255, 255);
            renderer_draw_text_centered("按 ENTER 或 SPACE 開始", SCREEN_HEIGHT / 2, 24, 255, 255, 255);
            renderer_draw_text_centered(TextFormat("最高分: %d", game.highScore),
                                        SCREEN_HEIGHT / 2 + 50, 20, 255, 220, 100);
        }
        else if (game.state == GAME_STATE_PLAYING) {
            /* --- 遊戲中 UI --- */
            renderer_draw_text(TextFormat("分數: %d", game.score), 10, 10, 24, 255, 255, 255);
            renderer_draw_text(TextFormat("時間: %.0f", game.timeLeft), 10, 40, 24, 255, 255, 255);
            renderer_draw_text(TextFormat("最高分: %d", game.highScore), 10, 70, 20, 255, 220, 100);
        }
        else if (game.state == GAME_STATE_GAME_OVER) {
            /* --- 結束畫面 --- */
            renderer_draw_text_centered("時間到！", SCREEN_HEIGHT / 2 - 80, 48, 255, 255, 255);
            renderer_draw_text_centered(TextFormat("分數: %d", game.score),
                                        SCREEN_HEIGHT / 2 - 20, 28, 255, 255, 255);
            if (game_is_new_high_score(&game)) {
                renderer_draw_text_centered("★ 新紀錄！ ★", SCREEN_HEIGHT / 2 + 20, 24, 255, 220, 100);
            }
            renderer_draw_text_centered(TextFormat("最高分: %d", game.highScore),
                                        SCREEN_HEIGHT / 2 + 55, 20, 255, 220, 100);
            renderer_draw_text_centered("按 ENTER 或 SPACE 重新開始",
                                        SCREEN_HEIGHT / 2 + 90, 22, 255, 255, 255);
        }

        /* 音量／靜音狀態提示（所有狀態都顯示） */
        if (audio_is_muted()) {
            renderer_draw_text("已靜音（按 M 取消）", 10, SCREEN_HEIGHT - 30, 18, 255, 100, 100);
        } else {
            renderer_draw_text(TextFormat("音量: %.0f%%（M 靜音、- / = 調整）",
                                          audio_get_volume() * 100.0f),
                               10, SCREEN_HEIGHT - 30, 18, 255, 255, 255);
        }

        renderer_end();
    }

    audio_shutdown();
    renderer_close();
    return 0;
}