/*
 * game.c - 遊戲邏輯實作（狀態機、20 關卡制、最高分持久化）
 * 分支：feat/game-logic
 *
 * v0.3 關卡制設計（2026-12）：
 *   - 每關 60 秒；關內新增分數 ≥ 目標分數即「通過」
 *   - 達標立即進入下一關（分數、魚、難度延續），不必等時間耗盡
 *   - 時間到仍未達標 → 本輪結束回選魚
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
    /* Boss 關（5/10/15/20）只留 Boss 魚：競爭魚數量歸零，
     * 讓 Boss 成為場上唯一的 AI 威脅（v0.4 新規則）。 */
    if (game_is_boss_level(level)) return 0;

    /* 開關競爭魚數量（v0.3 修正）：3 + 關卡/2，曲線較平緩
     * （第 1 關 3 尾、第 3 關 4 尾、第 20 關 13 尾）。
     * 原公式 4 + 關卡搭配「每 10 秒補 1 尾」的機制會越積越多，
     * 該補魚機制已一併移除（魚群只在關卡切換時同步）。 */
    return 3 + level / 2;
}

float game_level_speed_mul(int level)
{
    /* 競爭魚速度 = 80 + 關卡×2.5 px/s；AI 基底追逐速度 100 px/s → 換算倍率 */
    return (80.0f + level * 2.5f) / 100.0f;
}

float game_boss_speed_mul(int level)
{
    /* Boss 速度倍率（v0.3 重設計）：一律 0.7，比一般對手（≥0.8）慢，
     * 讓 Boss 變成「大而慢、靠範圍搶食」的威脅而非純速度壓制。
     * 難度差異改由體型倍率（game_boss_size_mul）與關卡修飾詞表現。 */
    (void)level;
    return 0.7f;
}

float game_boss_size_mul(int level)
{
    /* Boss 體型倍率（v0.3 重設計）：一律 ×2（相對一般魚 40×20），
     * AABB 變大＝吃食物範圍變大，搭配 speedMul 0.7 的「大而慢」設計 */
    (void)level;
    return 2.0f;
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
    game_reset_combo(g);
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
    game_reset_combo(g);
}

/* 進入下一關：分數與魚延續，時間重置，顯示橫幅提示。
 * 呼叫前必須已確認「達標且未達最高關」。 */
static void advance_level(Game *g)
{
    snprintf(g->banner, sizeof(g->banner), "第 %d 關 通過！", g->level);
    g->bannerTimer = 2.0f;

    g->level++;
    g->levelStartScore = g->score;
    g->targetScore = game_level_target(g->level);
    g->timeLeft = GAME_DURATION;
    g->elapsed = 0.0f;
    g->spawnTimer = 0.0f;
}

/* 檢查是否達標：達標即直接進入下一關（或全關卡通過）。
 * 回傳 true 表示狀態已改變（升級或全破）。
 * 由 game_update()（時間到）與 game_on_food_eaten()（吃食物瞬間）呼叫。 */
static bool check_level_clear(Game *g)
{
    bool reached = (g->score - g->levelStartScore) >= g->targetScore;
    if (!reached) return false;

    if (g->level >= GAME_MAX_LEVEL) {
        /* 全部 20 關通過！ */
        g->allCleared = true;
        g->state = GAME_STATE_GAME_OVER;
        return true;
    }

    advance_level(g);
    return true;
}

/* 時間到：結算本關（達標 → 下一關；未達標 → 遊戲結束） */
static void end_level(Game *g)
{
    if (!check_level_clear(g)) {
        /* 未達標：本輪結束，回選魚畫面重新開始 */
        g->state = GAME_STATE_GAME_OVER;
    }
}

void game_update(Game *g, float dt)
{
    if (g->state != GAME_STATE_PLAYING) return;
    if (g->paused) return;   /* 暫停中：計時與橫幅全部凍結 */

    if (g->bannerTimer > 0.0f) g->bannerTimer -= dt;

    g->spawnTimer += dt;
    g->timeLeft -= dt;
    g->elapsed += dt;
    game_update_combo(g, dt);   /* Combo 視窗倒數（v0.3） */

    if (g->timeLeft <= 0.0f) {
        g->timeLeft = 0.0f;
        end_level(g);
    }

    /* 達標立即過關：不必等到時間耗盡（吃食物瞬間也會觸發，見 game_on_food_eaten） */
    if (g->state == GAME_STATE_PLAYING) {
        check_level_clear(g);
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

/* 玩家魚吃到食物時呼叫（加計分、即時更新最高分）。
 * v0.3：分數改由呼叫端用 game_combo_tick() 取得的倍數計算後傳入，
 *       此函式只負責「加減分＋最高分持久化」，不再寫死 SCORE_PER_FOOD。 */
void game_on_food_eaten(Game *g, int points)
{
    if (g->paused) return;   /* 暫停中不吃食物（理論上不會發生，防御性檢查） */

    g->score += points;
    if (g->score < 0) g->score = 0;   /* 毒餌扣分不低於 0 */

    /* 即時更新並持久化最高分（寫檔只在破紀錄時發生，頻率極低） */
    if (g->score > g->highScore) {
        g->highScore = g->score;
        save_high_score(g->highScore);
    }

    /* 達標立即過關：吃食物瞬間就檢查，不必等時間耗盡 */
    check_level_clear(g);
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
    /* 暫停／恢復音效由呼叫端（main.c）依切換後的狀態播放，
     * 此處不直接呼叫 audio，維持 game.c 不依賴音訊層。 */
}

/* ===== Combo 系統（v0.3 新增） ===== */

void game_reset_combo(Game *g)
{
    g->combo = 0;
    g->comboTimer = 0.0f;
}

/* 玩家吃到「一般／金」食物時呼叫：回傳本次倍數（1~5），並刷新 Combo 視窗。
 * 回傳後呼叫端用 SCORE_PER_FOOD × 倍數（或金食物 +50 × 倍數）計分。 */
int game_combo_tick(Game *g)
{
    if (g->comboTimer > 0.0f) {
        g->combo++;
        if (g->combo > GAME_COMBO_MAX) g->combo = GAME_COMBO_MAX;
    } else {
        g->combo = 1;   /* 視窗已過：重新起算 */
    }
    g->comboTimer = GAME_COMBO_WINDOW;
    return g->combo;
}

/* 玩家吃到「毒」食物：Combo 中斷（倍數歸 1、視窗重置），回傳 −20 分。
 * 減速效果由呼叫端（main.c）套用在玩家魚上。 */
int game_combo_break(Game *g)
{
    g->combo = 0;
    g->comboTimer = 0.0f;
    return -20;
}

/* 每幀呼叫：Combo 視窗倒數，歸零時倍數失效（下次吃重新起算） */
void game_update_combo(Game *g, float dt)
{
    if (g->comboTimer > 0.0f) {
        g->comboTimer -= dt;
        if (g->comboTimer <= 0.0f) {
            g->comboTimer = 0.0f;
            g->combo = 0;
        }
    }
}

/* ===== 關卡修飾詞（v0.3 新增） ===== */

/* 第 3 關起每關一個，依關卡循環三種：海流漂移 → 高速下沉 → 對手加速 */
GameModifier game_level_modifier(int level)
{
    if (level < 3) return MODIFIER_NONE;
    return (GameModifier)(((level - 3) % 3) + 1);
}

/* 修飾詞中文名稱（HUD 顯示用；MODIFIER_NONE 回傳空字串） */
const char *game_modifier_name(GameModifier m)
{
    switch (m) {
    case MODIFIER_DRIFT:   return "海流漂移";
    case MODIFIER_SINK:    return "高速下沉";
    case MODIFIER_HASTE:   return "對手加速";
    default:               return "";
    }
}

/* 修飾詞對「食物下沉速度」的倍率（只有高速下沉會加快） */
float game_modifier_sink_mul(GameModifier m)
{
    return (m == MODIFIER_SINK) ? 1.8f : 1.0f;
}

/* 修飾詞對「對手速度倍率」的加成（只有對手加速會 +30%） */
float game_modifier_speed_bonus(GameModifier m)
{
    return (m == MODIFIER_HASTE) ? 0.3f : 0.0f;
}
