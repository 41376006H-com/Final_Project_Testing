/*
 * game.h - 遊戲邏輯（狀態機、計分、生成、關卡制、最高分）
 * 分支：feat/game-logic
 *
 * v0.3 新增（2026-12）：
 *   - 選魚畫面（GAME_STATE_SELECT，5 種魚）
 *   - 20 關卡制：分數跨關累計，達標才進入下一關
 *   - Boss 關：5/15 小 Boss、10/20 大 Boss（難度 20 > 15 > 10 > 5）
 *   - 只有玩家魚計分（競爭魚與 Boss 搶食物但不計分）
 *
 * v0.3 第二輪（2026-12）：
 *   - 暫停功能（P／ESC，僅 PLAYING 有效）
 *   - 倒數警示（最後 10 秒計時變紅）
 */
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>

/* ===== 常數 ===== */
#define GAME_MAX_LEVEL     20     /* 關卡總數 */
#define GAME_FISH_COUNT    5      /* 可選魚數量（對應五種貼圖） */
#define GAME_DURATION      60.0f  /* 每關時間（秒） */
#define SCORE_PER_FOOD     10     /* 每顆食物分數 */

/* 遊戲狀態 */
typedef enum {
    GAME_STATE_MENU,       /* 選單（按 ENTER／SPACE 進入選魚） */
    GAME_STATE_SELECT,     /* 選魚畫面（←→ 選擇、ENTER 開始） */
    GAME_STATE_PLAYING,    /* 進行中 */
    GAME_STATE_GAME_OVER,  /* 結束（按 ENTER／SPACE 回選魚） */
} GameState;

/* 遊戲全域狀態 */
typedef struct Game {
    GameState state;    /* 目前狀態 */
    int score;          /* 分數（跨關卡累計） */
    int highScore;      /* 最高分（檔案持久化） */
    float spawnTimer;   /* 計時器：距離下次生成食物 */
    float spawnInterval;/* 食物生成間隔（秒，固定 1.5） */
    float timeLeft;     /* 本關剩餘時間（秒） */
    float elapsed;      /* 本關已進行時間（秒） */

    /* --- feat/game-logic 新增（2026-12） --- */
    int   level;            /* 目前關卡（1~20） */
    int   selectedFishId;   /* 選取的魚外觀 ID（0~4） */
    int   targetScore;      /* 本關達標分數（關內新增分數需 ≥ 此值） */
    int   levelStartScore;  /* 本關開始時的分數（判斷達標用） */
    bool  allCleared;       /* 是否已通過全部 20 關 */
    float bannerTimer;      /* 關卡橫幅提示剩餘秒數 */
    char  banner[64];       /* 關卡橫幅文字（如「第 3 關 通過！」） */
    bool  paused;           /* 暫停中（僅 PLAYING 有效；遊戲計時凍結） */
} Game;

/* 初始化遊戲（進入選單狀態、讀取最高分） */
void game_init(Game *g);

/* 每幀更新（計時、關卡切換判定、橫幅倒數） */
void game_update(Game *g, float dt);

/* MENU → SELECT（進入選魚畫面） */
void game_goto_select(Game *g);

/* SELECT：左右切換選取的魚（dir：-1 左、+1 右，循環） */
void game_select_move(Game *g, int dir);

/* SELECT → PLAYING：以選取的魚開始新的一輪（第 1 關、分數歸零） */
void game_start_run(Game *g);

/* ===== 關卡參數查詢（供 main.c 生成與 renderer 顯示） ===== */
bool  game_is_boss_level(int level);   /* 是否 Boss 關（5/10/15/20） */
bool  game_is_big_boss(int level);     /* 是否大 Boss（10/20；否則小 Boss） */
int   game_level_target(int level);    /* 本關達標分數 */
int   game_level_opponents(int level); /* 開關時的競爭魚數量 */
float game_level_speed_mul(int level); /* 競爭魚速度倍率 */
float game_boss_speed_mul(int level);  /* Boss 速度倍率 */
float game_boss_size_mul(int level);   /* Boss 體型倍率 */

/* 是否應該生成食物（會自動重置計時器） */
bool game_should_spawn_food(Game *g);

/* 玩家魚吃到食物時呼叫（加計分、即時更新最高分） */
void game_on_food_eaten(Game *g);

/* 是否打破最高分記錄（結束畫面顯示用） */
bool game_is_new_high_score(const Game *g);

/* 切換暫停（僅 PLAYING 有效；暫停中遊戲計時與生成全部凍結） */
void game_toggle_pause(Game *g);

#endif /* GAME_H */
