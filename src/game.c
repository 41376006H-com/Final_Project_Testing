/*
 * game.c - 遊戲邏輯實作（狀態機、難度遞增、最高分持久化）
 * 分支：feat/game-logic
 */
#include "game.h"

#include <stdio.h>

#define GAME_DURATION       60.0f   /* 單局時間（秒） */
#define FOOD_SPAWN_START    1.5f    /* 起始食物生成間隔（秒） */
#define FOOD_SPAWN_END      3.0f    /* 結束食物生成間隔（秒，難度遞增後） */
#define RAMP_DURATION       60.0f   /* 難度遞增總時長（秒，與單局等長） */
#define SCORE_PER_FOOD      10

#define HIGHSCORE_FILE      "highscore.txt"

/* 難度線性插值：依 elapsed 在 [start, end] 間變化，夾在 0~1 */
static float lerp_range(float start, float end, float t)
{
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return start + (end - start) * t;
}

/* 讀取最高分（檔案不存在或損壞時回傳 0） */
static int load_high_score(void)
{
    FILE *f = fopen(HIGHSCORE_FILE, "r");
    if (f == NULL) return 0;

    int score = 0;
    if (fscanf(f, "%d", &score) != 1) score = 0;
    fclose(f);

    if (score < 0) score = 0;
    return score;
}

/* 寫入最高分（失敗時靜默忽略，不影響遊戲） */
static void save_high_score(int score)
{
    FILE *f = fopen(HIGHSCORE_FILE, "w");
    if (f == NULL) return;

    fprintf(f, "%d\n", score);
    fclose(f);
}

void game_init(Game *g)
{
    g->state = GAME_STATE_MENU;    /* 啟動後先停在選單 */
    g->score = 0;
    g->highScore = load_high_score();
    g->spawnTimer = 0.0f;
    g->spawnInterval = FOOD_SPAWN_START;
    g->timeLeft = GAME_DURATION;
    g->elapsed = 0.0f;
}

void game_start(Game *g)
{
    g->state = GAME_STATE_PLAYING;
    g->score = 0;
    g->spawnTimer = 0.0f;
    g->spawnInterval = FOOD_SPAWN_START;
    g->timeLeft = GAME_DURATION;
    g->elapsed = 0.0f;
}

void game_update(Game *g, float dt)
{
    if (g->state != GAME_STATE_PLAYING) return;

    g->spawnTimer += dt;
    g->timeLeft -= dt;
    g->elapsed += dt;

    /* 難度遞增：食物生成間隔隨時間線性拉長（1.5s → 3.0s） */
    g->spawnInterval = lerp_range(FOOD_SPAWN_START, FOOD_SPAWN_END,
                                  g->elapsed / RAMP_DURATION);

    if (g->timeLeft <= 0.0f) {
        g->timeLeft = 0.0f;
        g->state = GAME_STATE_GAME_OVER;

        /* 更新並持久化最高分 */
        if (g->score > g->highScore) {
            g->highScore = g->score;
            save_high_score(g->highScore);
        }
    }
}

bool game_should_spawn_food(Game *g)
{
    if (g->state != GAME_STATE_PLAYING) return false;

    if (g->spawnTimer >= g->spawnInterval) {
        g->spawnTimer = 0.0f;
        return true;
    }
    return false;
}

void game_on_food_eaten(Game *g)
{
    g->score += SCORE_PER_FOOD;
}

bool game_is_new_high_score(const Game *g)
{
    return g->score > 0 && g->score >= g->highScore;
}