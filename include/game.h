/*
 * game.h - 遊戲邏輯（狀態機、計分、生成）
 * 分支：feat/game-logic
 */
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>

/* 遊戲狀態 */
typedef enum {
    GAME_STATE_MENU,       /* 選單（預留） */
    GAME_STATE_PLAYING,    /* 進行中 */
    GAME_STATE_GAME_OVER,  /* 結束 */
} GameState;

/* 遊戲全域狀態 */
typedef struct Game {
    GameState state;    /* 目前狀態 */
    int score;          /* 分數 */
    float spawnTimer;   /* 計時器：距離下次生成食物 */
    float spawnInterval; /* 生成間隔（秒） */
    float timeLeft;     /* 剩餘時間（秒） */
} Game;

/* 初始化遊戲 */
void game_init(Game *g);

/* 每幀更新（計時、狀態切換） */
void game_update(Game *g, float dt);

/* 是否應該生成食物（會自動重置計時器） */
bool game_should_spawn_food(Game *g);

/* 魚吃到食物時呼叫（加計分） */
void game_on_food_eaten(Game *g);

#endif /* GAME_H */
