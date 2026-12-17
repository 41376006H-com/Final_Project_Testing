/*
 * main.c - 遊戲進入點與主迴圈
 * 分支：feat/game-logic（主迴圈）整合各模組
 *
 * 狀態機（v0.3）：MENU → SELECT → PLAYING → GAME_OVER →（回選魚）→ SELECT
 *   - MENU：按 ENTER／SPACE 進入選魚畫面
 *   - SELECT：←→／A D／滑鼠拖曳選魚，ENTER／SPACE 開始新的一輪
 *   - PLAYING：20 關制；玩家魚用滑鼠操控，只有玩家計分；P／ESC 暫停
 *   - GAME_OVER：按 ENTER／SPACE 回選魚畫面重新開始
 *
 * 主迴圈流程（PLAYING）：
 *   1. game_update()       更新遊戲狀態（計時、關卡結算）
 *   2. 生成食物             依 game_should_spawn_food()（伴隨水花音效）
 *   3. 玩家魚跟隨滑鼠       update_player_fish()（跳過 AI）
 *   4. 競爭魚／Boss AI      entity_update_ai()
 *   5. 碰撞偵測             只有玩家魚吃到食物才計分
 *   6. renderer 繪製        背景、物件、UI（含關卡／目標／橫幅）
 *
 * 魚的活動範圍為全視窗（v0.3 第二輪解禁）：玩家魚可游到任何位置，
 * AI 魚在視窗頂／底反彈，生成位置也是全視窗隨機。
 */
#include <stdio.h>
#include <math.h>
#include "raylib.h"
#include "game.h"
#include "entity.h"
#include "physics.h"
#include "renderer.h"
#include "audio.h"

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600

/* 選魚畫面：五種魚的名稱（佔位用，美術團隊可替換） */
static const char *FISH_NAMES[GAME_FISH_COUNT] = {
    "藍寶", "橘焰", "翠玉", "粉櫻", "紅龍",
};

/* 計算物件池中的魚數量（includePlayer=false 時只數競爭魚＋Boss） */
static int count_fish(const EntityPool *pool, bool includePlayer)
{
    int n = 0;
    for (int i = 0; i < ENTITY_POOL_CAPACITY; i++) {
        const Entity *e = &pool->items[i];
        if (!e->active || e->type != ENTITY_FISH) continue;
        if (!includePlayer && e->isPlayer) continue;
        n++;
    }
    return n;
}

/* 生成一隻競爭魚（全視窗隨機位置，速度倍率依關卡） */
static void spawn_opponent(EntityPool *pool, int level)
{
    Entity *f = entity_pool_spawn(pool, ENTITY_FISH,
                    (float)GetRandomValue(0, SCREEN_WIDTH - 40),
                    (float)GetRandomValue(0, SCREEN_HEIGHT - 60));
    if (f == NULL) return;   /* 池滿（理論上不會） */
    f->vx = (float)GetRandomValue(-80, 80);
    f->vy = (float)GetRandomValue(-20, 20);
    f->speedMul = game_level_speed_mul(level);
}

/* 生成 Boss 魚（僅 Boss 關；佔位深紅色，等美術團隊貼圖） */
static void spawn_boss(EntityPool *pool, int level)
{
    if (!game_is_boss_level(level)) return;

    float sizeMul = game_boss_size_mul(level);
    Entity *b = entity_pool_spawn(pool, ENTITY_FISH,
                    (float)GetRandomValue(0, SCREEN_WIDTH - 80),
                    (float)GetRandomValue(0, SCREEN_HEIGHT - 80));
    if (b == NULL) return;

    b->isBoss = true;
    b->width  = 40.0f * sizeMul;   /* 一般魚 40×20，依倍率放大 */
    b->height = 20.0f * sizeMul;
    b->speedMul = game_boss_speed_mul(level);
    b->vx = (float)GetRandomValue(-60, 60);
    b->vy = 0.0f;
}

/* 生成玩家魚（外觀＝選取的魚） */
static void spawn_player_fish(EntityPool *pool, int skinId)
{
    Entity *p = entity_pool_spawn(pool, ENTITY_FISH,
                    SCREEN_WIDTH / 2.0f - 20.0f, SCREEN_HEIGHT * 0.75f);
    if (p == NULL) return;
    p->isPlayer = true;
    p->skinId = skinId;
}

/* 新的一輪（第 1 關）：重置物件池，生成玩家魚＋競爭魚＋Boss */
static void start_run_fish(EntityPool *pool, const Game *game)
{
    entity_pool_init(pool);
    spawn_player_fish(pool, game->selectedFishId);

    int n = game_level_opponents(game->level);
    for (int i = 0; i < n; i++) spawn_opponent(pool, game->level);
    spawn_boss(pool, game->level);
}

/*
 * 關卡切換時同步魚群（分數與魚延續，不重置物件池）：
 *   - 競爭魚補到本關數量（4 + 關卡）
 *   - Boss 關確保場上有一隻 Boss
 */
static void sync_level_fish(EntityPool *pool, const Game *game)
{
    int need = game_level_opponents(game->level) - count_fish(pool, false);
    for (int i = 0; i < need; i++) spawn_opponent(pool, game->level);

    if (game_is_boss_level(game->level)) {
        bool hasBoss = false;
        for (int i = 0; i < ENTITY_POOL_CAPACITY; i++) {
            if (pool->items[i].active && pool->items[i].isBoss) {
                hasBoss = true;
                break;
            }
        }
        if (!hasBoss) spawn_boss(pool, game->level);
    }
}

/*
 * 玩家魚：跟隨滑鼠游動（follow-swim）。
 * 朝游標方向加速，指數平滑＋最大速度限制；接近游標時減速避免抖動。
 */
static void update_player_fish(Entity *p, float dt)
{
    Vector2 m = GetMousePosition();
    float tx = m.x - p->width / 2.0f;
    float ty = m.y - p->height / 2.0f;
    float dx = tx - p->x;
    float dy = ty - p->y;
    float dist = sqrtf(dx * dx + dy * dy);

    float desiredVx = 0.0f, desiredVy = 0.0f;
    if (dist > 2.0f) {
        float speed = ENTITY_PLAYER_FISH_SPEED;
        if (dist < 30.0f) speed *= dist / 30.0f;   /* 接近目標減速 */
        desiredVx = dx / dist * speed;
        desiredVy = dy / dist * speed;
    }

    /* 指數平滑：速度漸近期望值（ACCEL 越大越跟手） */
    float k = 1.0f - expf(-ENTITY_PLAYER_ACCEL * dt);
    p->vx += (desiredVx - p->vx) * k;
    p->vy += (desiredVy - p->vy) * k;
}

/* 尋找玩家魚（池內唯一 isPlayer 的魚；找不到回傳 NULL） */
static Entity *find_player_fish(const EntityPool *pool)
{
    for (int i = 0; i < ENTITY_POOL_CAPACITY; i++) {
        if (pool->items[i].active && pool->items[i].isPlayer) {
            return (Entity *)&pool->items[i];
        }
    }
    return NULL;
}

/* 取得玩家魚目前吃到的分數是否達標（關內新增分數） */
static int level_earned(const Game *g)
{
    return g->score - g->levelStartScore;
}

/* ===== 各狀態的更新與繪製 ===== */

/*
 * 暫停鍵處理（僅 PLAYING 有效）：P／ESC 切換暫停。
 * 回傳 true 表示本幀已處理暫停（呼叫端跳過所有遊戲更新）。
 * 注意：ESC 已由 SetExitKey(KEY_NULL) 接管，不會直接關閉視窗。
 */
static void update_pause(Game *g)
{
    if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) {
        game_toggle_pause(g);
    }
}

/* MENU：按 ENTER／SPACE 進入選魚 */
static void update_menu(Game *g)
{
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        game_goto_select(g);
    }
}

static void draw_menu(const Game *g)
{
    renderer_draw_background();
    renderer_draw_text_centered("小魚餵食大作戰", 180, 40, 255, 255, 255);
    renderer_draw_text_centered("按 ENTER 或 SPACE 開始", 300, 20, 220, 220, 220);
    renderer_draw_text_centered(TextFormat("最高分：%d", g->highScore), 360, 20, 255, 215, 0);
    renderer_draw_text_centered("M 靜音　- / = 音量", 560, 16, 180, 180, 180);
}

/* SELECT：←→／A D 選魚，ENTER／SPACE 開始 */
static void update_select(Game *g)
{
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) game_select_move(g, -1);
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) game_select_move(g, +1);
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        game_start_run(g);   /* 分數歸零、第 1 關、開始計時 */
    }
}

static void draw_select(const Game *g)
{
    renderer_draw_background();
    renderer_draw_text_centered("選擇你的魚", 120, 32, 255, 255, 255);

    /* 五張預覽卡（佔位色塊，等美術團隊貼圖後替換） */
    int cardW = 100, cardH = 120, gap = 30;
    int totalW = GAME_FISH_COUNT * cardW + (GAME_FISH_COUNT - 1) * gap;
    int startX = (SCREEN_WIDTH - totalW) / 2;
    int y = 220;

    for (int i = 0; i < GAME_FISH_COUNT; i++) {
        int cx = startX + i * (cardW + gap);
        bool sel = (i == g->selectedFishId);

        /* 選取框：選取時高亮黃框＋底亮 */
        Color bg = sel ? (Color){ 255, 255, 255, 60 } : (Color){ 0, 0, 0, 60 };
        DrawRectangleRec((Rectangle){ (float)cx, (float)y, (float)cardW, (float)cardH }, bg);
        DrawRectangleLinesEx((Rectangle){ (float)cx, (float)y, (float)cardW, (float)cardH },
                             sel ? 3 : 1, sel ? YELLOW : GRAY);

        /* 魚預覽色塊（與 renderer 的魚色一致） */
        Color fishColor = renderer_get_fish_color(i);
        DrawRectangle(cx + 20, y + 30, 60, 30, fishColor);

        /* 名稱與編號 */
        renderer_draw_text_centered(FISH_NAMES[i], y + cardH - 30, 16,
                                    sel ? 255 : 255, sel ? 215 : 255, sel ? 0 : 255);
    }

    renderer_draw_text_centered("← → 選擇　ENTER 開始", 420, 20, 220, 220, 220);
    renderer_draw_text_centered(TextFormat("最高分：%d", g->highScore), 470, 18, 255, 215, 0);
}

/*
 * PLAYING 的關卡內狀態（由 main() 持有並重置）：
 *   prevLevel       上一幀的關卡（偵測關卡切換 → 同步魚群）
 *   extraFishTimer  計時：每 10 秒補一隻競爭魚
 */
typedef struct {
    int   prevLevel;
    float extraFishTimer;
} PlayState;

#define EXTRA_FISH_INTERVAL 10.0f   /* 關內每 10 秒 +1 競爭魚 */
#define OPPONENT_CAP        32      /* 競爭魚＋Boss 總數上限（效能保護） */

/* PLAYING：計時、玩家操控、AI、碰撞、關卡流程 */
static void update_playing(Game *g, EntityPool *pool, float dt, PlayState *ps)
{
    /* 0. 暫停：P／ESC 切換；暫停中所有遊戲更新凍結（背景泡泡除外） */
    update_pause(g);
    if (g->paused) return;

    /* 1. 遊戲狀態（計時、時間到結算、橫幅倒數） */
    game_update(g, dt);

    /* 1.5 關卡切換偵測：補／同步魚群（分數與魚延續，不重置池） */
    if (g->level != ps->prevLevel) {
        ps->prevLevel = g->level;
        ps->extraFishTimer = 0.0f;
        sync_level_fish(pool, g);
    }

    /* 2. 定時生成食物（池滿時忽略此次生成） */
    if (game_should_spawn_food(g)) {
        Entity *food = entity_pool_spawn(pool, ENTITY_FOOD,
                          (float)GetRandomValue(0, SCREEN_WIDTH - 8), 0.0f);
        if (food != NULL) {
            audio_play(SOUND_SPLASH);   /* 食物落水 → 水花音效 */
        }
    }

    /* 2.4 難度遞增：關內每 10 秒補一隻競爭魚（不超過上限） */
    ps->extraFishTimer += dt;
    if (ps->extraFishTimer >= EXTRA_FISH_INTERVAL) {
        ps->extraFishTimer -= EXTRA_FISH_INTERVAL;
        if (count_fish(pool, false) < OPPONENT_CAP) {
            spawn_opponent(pool, g->level);
        }
    }

    /* 3. 更新所有物件：玩家魚跟隨滑鼠（跳過 AI），其餘跑 AI */
    Entity *player = find_player_fish(pool);
    for (int i = 0; i < ENTITY_POOL_CAPACITY; i++) {
        if (!pool->items[i].active) continue;

        if (pool->items[i].type == ENTITY_FISH) {
            if (pool->items[i].isPlayer) {
                if (player != NULL) update_player_fish(player, dt);
            } else {
                entity_update_ai(&pool->items[i], pool->items, ENTITY_POOL_CAPACITY, dt);
            }
        }

        entity_update(&pool->items[i], dt);

        /* 邊界處理：魚左右撞牆反彈；上下為全視窗（玩家夾住、AI 反彈） */
        if (pool->items[i].type == ENTITY_FISH) {
            if (pool->items[i].x <= 0.0f ||
                pool->items[i].x + pool->items[i].width >= SCREEN_WIDTH) {
                pool->items[i].vx = -pool->items[i].vx;
            }
            if (pool->items[i].isPlayer) {
                /* 玩家魚：上下邊界直接夾住（滑鼠跟隨，不反彈） */
                if (pool->items[i].y <= 0.0f) {
                    pool->items[i].y = 0.0f;
                    if (pool->items[i].vy < 0.0f) pool->items[i].vy = 0.0f;
                }
                if (pool->items[i].y + pool->items[i].height >= SCREEN_HEIGHT) {
                    pool->items[i].y = SCREEN_HEIGHT - pool->items[i].height;
                    if (pool->items[i].vy > 0.0f) pool->items[i].vy = 0.0f;
                }
            } else {
                /* AI 魚（競爭魚／Boss）：上下撞視窗頂／底反彈 */
                if (pool->items[i].y <= 0.0f ||
                    pool->items[i].y + pool->items[i].height >= SCREEN_HEIGHT) {
                    pool->items[i].vy = -pool->items[i].vy;
                }
            }
        } else if (pool->items[i].type == ENTITY_FOOD) {
            /* 食物：沉到海底就回收 */
            if (pool->items[i].y + pool->items[i].height >= SCREEN_HEIGHT) {
                entity_pool_free(pool, i);
            }
        }
    }

    /* 4. 碰撞偵測：魚吃食物（只有玩家計分；競爭魚與 Boss 搶食物但不計分） */
    for (int i = 0; i < ENTITY_POOL_CAPACITY; i++) {
        if (!pool->items[i].active || pool->items[i].type != ENTITY_FISH) continue;

        for (int j = 0; j < ENTITY_POOL_CAPACITY; j++) {
            if (!pool->items[j].active || pool->items[j].type != ENTITY_FOOD) continue;

            if (entity_collides(&pool->items[i], &pool->items[j])) {
                entity_pool_free(pool, j);          /* 食物被吃掉 → 回收槽位 */
                if (pool->items[i].isPlayer) {
                    game_on_food_eaten(g);          /* 只有玩家計分（含即時最高分） */
                    audio_play(SOUND_EAT);          /* 吃食物音效 */
                }
                /* 競爭魚／Boss 吃到：食物消失但不計分、無音效（避免噪音洗版） */
                break;   /* 同一顆食物只被吃一次 */
            }
        }
    }
}

/* PLAYING 繪製：HUD（分數／關卡／目標／時間）＋關卡橫幅 */
static void draw_playing(const Game *g)
{
    /* 左上：分數、最高分 */
    renderer_draw_text(TextFormat("分數: %d", g->score), 10, 10, 24, 255, 255, 255);
    renderer_draw_text(TextFormat("最高分: %d", g->highScore), 10, 40, 18, 255, 220, 100);

    /* 右上：剩餘時間（最後 10 秒變紅＋提示，製造緊張感） */
    bool timeCritical = (g->timeLeft <= 10.0f);
    renderer_draw_text(TextFormat("時間: %.0f", g->timeLeft),
                       SCREEN_WIDTH - 130, 10, 24,
                       timeCritical ? 255 : 255,
                       timeCritical ? 80 : 255,
                       timeCritical ? 80 : 255);
    if (timeCritical) {
        renderer_draw_text("快時間到！", SCREEN_WIDTH - 130, 40, 18, 255, 80, 80);
    }

    /* 中上：關卡與目標進度 */
    const char *bossTag = game_is_boss_level(g->level)
                        ? (game_is_big_boss(g->level) ? "（大 Boss）" : "（小 Boss）")
                        : "";
    renderer_draw_text_centered(
        TextFormat("第 %d 關 / %d%s", g->level, GAME_MAX_LEVEL, bossTag),
        10, 22, 255, 255, 255);

    int earned = level_earned(g);
    Color progColor = earned >= g->targetScore ? (Color){ 120, 255, 120, 255 }
                                               : (Color){ 255, 255, 255, 255 };
    renderer_draw_text_centered(
        TextFormat("目標 %d 分（關內 %d）", g->targetScore, earned),
        38, 18, progColor.r, progColor.g, progColor.b);

    /* 關卡橫幅（如「第 3 關 通過！」，2 秒後消失） */
    if (g->bannerTimer > 0.0f && g->banner[0] != '\0') {
        renderer_draw_text_centered(g->banner, SCREEN_HEIGHT / 2 - 60, 36, 255, 215, 0);
    }

    /* 暫停提示：半透明遮罩＋文字（最後繪製，蓋在所有物件上） */
    if (g->paused) {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){ 0, 0, 0, 140 });
        renderer_draw_text_centered("已暫停", SCREEN_HEIGHT / 2 - 40, 42, 255, 255, 255);
        renderer_draw_text_centered("按 P 或 ESC 繼續", SCREEN_HEIGHT / 2 + 20, 22, 220, 220, 220);
    }
}

/* GAME_OVER：按 ENTER／SPACE 回選魚畫面（分數與關卡在開始新的一輪時重置） */
static void update_game_over(Game *g)
{
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        game_goto_select(g);
    }
}

/* GAME_OVER 繪製：結果＋新紀錄提示（保留最後遊戲畫面當背景） */
static void draw_game_over(const Game *g)
{
    if (g->allCleared) {
        renderer_draw_text_centered("恭喜！通過全部 20 關！",
                                    SCREEN_HEIGHT / 2 - 90, 36, 255, 215, 0);
    } else {
        renderer_draw_text_centered("時間到！", SCREEN_HEIGHT / 2 - 90, 42, 255, 255, 255);
    }

    renderer_draw_text_centered(TextFormat("分數: %d", g->score),
                                SCREEN_HEIGHT / 2 - 30, 28, 255, 255, 255);
    renderer_draw_text_centered(TextFormat("到達關卡: 第 %d 關", g->level),
                                SCREEN_HEIGHT / 2 + 5, 20, 200, 220, 255);

    if (game_is_new_high_score(g)) {
        renderer_draw_text_centered("★ 新紀錄！ ★", SCREEN_HEIGHT / 2 + 35, 24, 255, 220, 100);
    }
    renderer_draw_text_centered(TextFormat("最高分: %d", g->highScore),
                                SCREEN_HEIGHT / 2 + 70, 20, 255, 220, 100);
    renderer_draw_text_centered("按 ENTER 或 SPACE 回選魚畫面",
                                SCREEN_HEIGHT / 2 + 105, 22, 255, 255, 255);
}

/* 音量／靜音狀態提示（所有狀態都顯示於左下角） */
static void draw_audio_hint(void)
{
    if (audio_is_muted()) {
        renderer_draw_text("已靜音（按 M 取消）", 10, SCREEN_HEIGHT - 30, 18, 255, 100, 100);
    } else {
        renderer_draw_text(TextFormat("音量: %.0f%%（M 靜音、- / = 調整）",
                                      audio_get_volume() * 100.0f),
                           10, SCREEN_HEIGHT - 30, 18, 255, 255, 255);
    }
}

int main(void)
{
    renderer_init(SCREEN_WIDTH, SCREEN_HEIGHT, "2D 餵魚遊戲");
    SetExitKey(KEY_NULL);   /* ESC 不再直接關窗：遊戲中作為暫停鍵（見 update_pause） */
    audio_init();

    Game game;
    game_init(&game);

    /* 物件池：固定容量，free-index stack 讓 spawn／回收都是 O(1) */
    static EntityPool pool;
    entity_pool_init(&pool);

    /* 關卡內狀態（關卡切換／新的一輪時重置） */
    PlayState ps = { .prevLevel = 1, .extraFishTimer = 0.0f };

    /* ===== 主迴圈 ===== */
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        switch (game.state) {
        case GAME_STATE_MENU:
            update_menu(&game);
            break;

        case GAME_STATE_SELECT:
            update_select(&game);
            if (game.state == GAME_STATE_PLAYING) {
                /* 剛開始新的一輪：重置物件池與魚群、重置關卡內狀態 */
                start_run_fish(&pool, &game);
                ps.prevLevel = game.level;
                ps.extraFishTimer = 0.0f;
            }
            break;

        case GAME_STATE_PLAYING:
            update_playing(&game, &pool, dt, &ps);
            break;

        case GAME_STATE_GAME_OVER:
            update_game_over(&game);
            break;
        }

        /* 音訊控制：M 靜音切換、- / = 調整音量（任何狀態都可用） */
        if (IsKeyPressed(KEY_M)) audio_toggle_muted();
        if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) {
            audio_set_volume(audio_get_volume() - 0.1f);
        }
        if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) {
            audio_set_volume(audio_get_volume() + 0.1f);
        }

        /* 音訊更新：維持 BGM 循環（每幀一次） */
        audio_update();

        /* ===== 繪製 ===== */
        renderer_begin();

        switch (game.state) {
        case GAME_STATE_MENU:
            draw_menu(&game);
            break;

        case GAME_STATE_SELECT:
            draw_select(&game);
            break;

        case GAME_STATE_PLAYING:
            renderer_draw_background();
            for (int i = 0; i < ENTITY_POOL_CAPACITY; i++) {
                renderer_draw_entity(&pool.items[i]);
            }
            draw_playing(&game);
            break;

        case GAME_STATE_GAME_OVER:
            /* 保留最後遊戲畫面當背景 */
            renderer_draw_background();
            for (int i = 0; i < ENTITY_POOL_CAPACITY; i++) {
                renderer_draw_entity(&pool.items[i]);
            }
            draw_game_over(&game);
            break;
        }

        draw_audio_hint();
        renderer_end();
    }

    audio_shutdown();
    renderer_close();
    return 0;
}
