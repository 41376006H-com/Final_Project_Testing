/*
 * game.c - 遊戲邏輯實作
 * 分支：feat/game-logic
 */
#include "game.h"

#define GAME_DURATION 60.0f   /* 單局時間（秒） */
#define FOOD_SPAWN_INTERVAL 1.5f  /* 食物生成間隔（秒） */
#define SCORE_PER_FOOD 10

void game_init(Game *g)
{
    g->state = GAME_STATE_PLAYING;  /* 骨架階段直接進入遊戲，選單之後再做 */
    g->score = 0;
    g->spawnTimer = 0.0f;
    g->spawnInterval = FOOD_SPAWN_INTERVAL;
    g->timeLeft = GAME_DURATION;
}

void game_update(Game *g, float dt)
{
    if (g->state != GAME_STATE_PLAYING) return;

    g->spawnTimer += dt;
    g->timeLeft -= dt;

    if (g->timeLeft <= 0.0f) {
        g->timeLeft = 0.0f;
        g->state = GAME_STATE_GAME_OVER;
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
