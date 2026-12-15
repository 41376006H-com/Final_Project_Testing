/*
 * game.h - 遊戲邏輯（狀態機、計分、生成、難度遞增、最高分）
 * 分支：feat/game-logic
 */
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>

/* 遊戲狀態 */
typedef enum {
    GAME_STATE_MENU,       /* 選單（按 ENTER／SPACE 開始） */
    GAME_STATE_PLAYING,    /* 進行中 */
    GAME_STATE_GAME_OVER,  /* 結束（按 ENTER／SPACE 重新開始） */
} GameState;

/* 遊戲全域狀態 */
typedef struct Game {
    GameState state;    /* 目前狀態 */
    int score;          /* 分數 */
    int highScore;      /* 最高分（檔案持久化） */
    float spawnTimer;   /* 計時器：距離下次生成食物 */
    float spawnInterval;/* 目前生成間隔（秒，隨難度遞增而變長） */
    float timeLeft;     /* 剩餘時間（秒） */
    float elapsed;      /* 本局已進行時間（秒，驅動難度遞增） */
} Game;

/* 初始化遊戲（進入選單狀態、讀取最高分） */
void game_init(Game *g);

/* 每幀更新（計時、難度遞增、狀態切換） */
void game_update(Game *g, float dt);

/* 從選單／結束畫面「開始／重新開始」一局（重置計時、計分、難度） */
void game_start(Game *g);

/* 是否應該生成食物（會自動重置計時器） */
bool game_should_spawn_food(Game *g);

/* 魚吃到食物時呼叫（加計分） */
void game_on_food_eaten(Game *g);

/* 是否打破最高分記錄（回傳 true 表示已更新並寫入檔案） */
bool game_is_new_high_score(const Game *g);

#endif /* GAME_H */