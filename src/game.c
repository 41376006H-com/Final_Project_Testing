/*
 * game.c - 遊戲邏輯實作（狀態機、20 關卡制、最高分持久化）
 * 分支：feat/game-logic
 *
 * v0.3 關卡制設計（2026-12）：
 *   - 每關 60 秒；關內新增分數 ≥ 目標分數即「通過」，時間到才結算
 *   - 通過 → 進入下一關（分數、魚、難度延續）；未通過 → 本輪結束回選魚
 *   - 分數跨關累計，最高分即時持久化到 highscore.txt
 *   - 難度來源：關卡參數（競爭魚數量／速度），食物生成固定 1.5 秒
 */
#include "game.h"

#include <stdio.h>

#define FOOD_SPAWN_INTERVAL  1.5f   /* 食物生成間隔（秒，固定不遞增） */
#define HIGHSCORE_FILE       "highscore.txt"

/* ===== 關卡參數 ===== */

bool game_is_boss_level(int level)
{
    return level == 5 || level == 10 || level == 15 || level == 20;
}

bool game_is_big_boss(int level)
{
    return level == 10 || level == 20;   /* 5/15 為小 Boss */
}

int game_level_target(int level)
{
    /* 基礎目標：90 + 關卡×10；Boss 關 ×1.6 */
    int t = 90 + level * 10;
    if (game_is_boss_level(level)) {
        t = (int)(t * 1.6f + 0.5f);
    }
    return t;
}

int game_level_opponents(int level)
{
    /* 開關競爭魚數量：4 + 關卡（第 1 關 5 尾 … 第 20 關 24 尾） */
    return 4 + level;
}

float game_level_speed_mul(int level)
{
    /* 競爭魚速度 = 80 + 關卡×2.5 px/s；AI 基底追逐速度 100 px/s → 換算倍率 */
    return (80.0f + level * 2.5f) / 100.0f;
}

float game_boss_speed_mul(int level)
{
    /* Boss 速度倍率；難度順序 20 > 15 > 10 > 5 */
    switch (level) {
    case 5:  return 1.20f;   /* 小 Boss（最簡單） */
    case 15: return 1.35f;   /* 小 Boss（較難） */
    case 10: return 1.45f;   /* 大 Boss（更難） */
    case 20: return 1.60f;   /* 大 Boss（最難） */
    default: return 1.0f;
    }
}

float game_boss_size_mul(int level)
{
    /* Boss 體型倍率（相對一般魚 40×20） */
    switch (level) {
    case 5:  return 1.4f;    /* 小 Boss */
    case 15: return 1.5f;
    case 10: return 1.8f;    /* 大 Boss */
    case 20: return 2.0f;
    default: return 1.0f;
    }
}

/* ===== 最高分持久化 ===== */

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

/* ===== 狀態與流程 ===== */

void game_init(Game *g)
{
    g->state = GAME_STATE_MENU;    /* 啟動後先停在選單 */
    g->score = 0;
    g->highScore = load_high_score();
    g->spawnTimer = 0.0f;
    g->spawnInterval = FOOD_SPAWN_INTERVAL;
    g->timeLeft = GAME_DURATION;
    g->elapsed = 0.0f;

    g->level = 1;
    g->selectedFishId = 0;
    g->targetScore = game_level_target(1);
    g->levelStartScore = 0;
    g->allCleared = false;
    g->bannerTimer = 0.0f;
    g->banner[0] = '\0';
    g->paused = false;
}

void game_goto_select(Game *g)
{
    g->state = GAME_STATE_SELECT;
    g->paused = false;
}

void game_select_move(Game *g, int dir)
{
    /* 循環切換：0~4 */
    g->selectedFishId =
        (g->selectedFishId + dir + GAME_FISH_COUNT) % GAME_FISH_COUNT;
}

void game_start_run(Game *g)
{
    g->state = GAME_STATE_PLAYING;
    g->score = 0;
    g->level = 1;
    g->levelStartScore = 0;
    g->targetScore = game_level_target(1);
    g->allCleared = false;
    g->spawnTimer = 0.0f;
    g->spawnInterval = FOOD_SPAWN_INTERVAL;
    g->timeLeft = GAME_DURATION;
    g->elapsed = 0.0f;
    g->bannerTimer = 0.0f;
    g->banner[0] = '\0';
    g->paused = false;
}

/* 時間到：結算本關（通過 → 下一關；未通過 → 遊戲結束） */
static void end_level(Game *g)
{
    bool reached = (g->score - g->levelStartScore) >= g->targetScore;

    if (!reached) {
        /* 未達標：本輪結束，回選魚畫面重新開始 */
        g->state = GAME_STATE_GAME_OVER;
        return;
    }

    if (g->level >= GAME_MAX_LEVEL) {
        /* 全部 20 關通過！ */
        g->allCleared = true;
        g->state = GAME_STATE_GAME_OVER;
        return;
    }

    /* 進入下一關：分數與魚延續，時間重置，顯示橫幅提示 */
    snprintf(g->banner, sizeof(g->banner), "第 %d 關 通過！", g->level);
    g->bannerTimer = 2.0f;

    g->level++;
    g->levelStartScore = g->score;
    g->targetScore = game_level_target(g->level);
    g->timeLeft = GAME_DURATION;
    g->elapsed = 0.0f;
    g->spawnTimer = 0.0f;
}

void game_update(Game *g, float dt)
{
    if (g->state != GAME_STATE_PLAYING) return;
    if (g->paused) return;   /* 暫停中：計時與橫幅全部凍結 */

    if (g->bannerTimer > 0.0f) g->bannerTimer -= dt;

    g->spawnTimer += dt;
    g->timeLeft -= dt;
    g->elapsed += dt;

    if (g->timeLeft <= 0.0f) {
        g->timeLeft = 0.0f;
        end_level(g);
    }
}

bool game_should_spawn_food(Game *g)
{
    if (g->state != GAME_STATE_PLAYING) return false;
    if (g->paused) return false;   /* 暫停中不生成食物 */

    if (g->spawnTimer >= g->spawnInterval) {
        g->spawnTimer = 0.0f;
        return true;
    }
    return false;
}

void game_on_food_eaten(Game *g)
{
    if (g->paused) return;   /* 暫停中不吃食物（理論上不會發生，防御性檢查） */

    g->score += SCORE_PER_FOOD;

    /* 即時更新並持久化最高分（寫檔只在破紀錄時發生，頻率極低） */
    if (g->score > g->highScore) {
        g->highScore = g->score;
        save_high_score(g->highScore);
    }
}

bool game_is_new_high_score(const Game *g)
{
    return g->score > 0 && g->score >= g->highScore;
}

/* ===== 暫停（第二輪新增） ===== */

void game_toggle_pause(Game *g)
{
    if (g->state != GAME_STATE_PLAYING) return;
    g->paused = !g->paused;
}
