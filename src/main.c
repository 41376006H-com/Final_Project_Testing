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
 *   1. game_update()       更新遊戲狀態（計時、Combo 倒數、關卡結算）
 *   2. 生成食物             依 game_should_spawn_food()（隨機深度＋特殊食物）
 *   3. 玩家魚跟隨滑鼠       update_player_fish()（跳過 AI；含朝向、減速）
 *   4. 競爭魚／Boss AI      entity_update_ai()（含修飾詞海流漂移）
 *   5. 碰撞偵測             嘴巴點偵測；只有玩家魚吃到食物才計分
 *   6. renderer 繪製        背景、物件、UI（含關卡／目標／Combo／橫幅）
 *
 * 魚的活動範圍為全視窗（v0.3 第二輪解禁）：玩家魚可游到任何位置，
 * AI 魚在視窗頂／底反彈，生成位置也是全視窗隨機。
 */
#include <stdio.h>
#include <math.h>
#include "raylib.h"
#include "game.h"
#include "entity.h"
#include "renderer.h"
#include "audio.h"

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600

/* 選魚畫面：五種魚的名稱（使用者於 2026-12 確認，feat/art 延伸更新） */
static const char *FISH_NAMES[GAME_FISH_COUNT] = {
    "藍波波", "圓橘", "翠玉", "粉圓", "紅龍",
};

/* ===== v0.3 玩法參數（組長確認值，2026-12） ===== */
#define FOOD_SPAWN_DEPTH    450.0f  /* 食物生成深度上限：y ∈ [0, 450]（3/4 畫面高） */
#define MOUTH_RADIUS        13.0f   /* 嘴巴碰撞偵測半徑（像素）：取代全身 AABB */
#define FACING_DEADZONE     5.0f    /* 玩家魚朝向死區：游標水平距離 <5px 不切換朝向 */
#define POISON_SLOW_TIME    1.2f    /* 毒餌減速持續時間（秒） */
#define POISON_SLOW_FACTOR  0.5f    /* 毒餌減速倍率（速度 ×0.5） */

/* 特殊食物機率（百分比；SPRINT_v0.3 參數表：金 8%／毒 10%／彩虹 4%） */
#define CHANCE_GOLD         8
#define CHANCE_POISON       10
#define CHANCE_RAINBOW      4

/* 特殊食物基礎分數（金食物；× Combo 倍數） */
#define GOLD_FOOD_POINTS    50
/* 彩虹飼料分數（v0.4：每顆固定 100 分，不乘 Combo） */
#define RAINBOW_FOOD_POINTS 100

/* 海流漂移（修飾詞）：水平漂移幅度與角速度 */
#define DRIFT_AMPER         40.0f   /* 海流最大水平位移（像素/秒） */
#define DRIFT_OMEGA         0.8f    /* 海流角速度（rad/s，週期約 7.9 秒） */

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

/* 生成一隻競爭魚（全視窗隨機位置，速度倍率依關卡＋修飾詞） */
static void spawn_opponent(EntityPool *pool, int level)
{
    Entity *f = entity_pool_spawn(pool, ENTITY_FISH,
                    (float)GetRandomValue(0, SCREEN_WIDTH - 40),
                    (float)GetRandomValue(0, SCREEN_HEIGHT - 60));
    if (f == NULL) return;   /* 池滿（理論上不會） */
    f->vx = (float)GetRandomValue(-80, 80);
    f->vy = (float)GetRandomValue(-20, 20);
    /* 速度倍率＝關卡基底＋修飾詞加成（對手加速 +30%） */
    f->speedMul = game_level_speed_mul(level)
                + game_modifier_speed_bonus(game_level_modifier(level));
}

/* 生成 Boss 魚（僅 Boss 關；v0.3 重設計：體型 ×2、speedMul 0.7 大而慢） */
static void spawn_boss(EntityPool *pool, int level)
{
    if (!game_is_boss_level(level)) return;

    float sizeMul = game_boss_size_mul(level);
    Entity *b = entity_pool_spawn(pool, ENTITY_FISH,
                    (float)GetRandomValue(0, SCREEN_WIDTH - 80),
                    (float)GetRandomValue(0, SCREEN_HEIGHT - 80));
    if (b == NULL) return;

    b->isBoss = true;
    /* Boss 貼圖編號（feat/art v0.4）：關卡 5→boss_1、10→boss_2、15→boss_3、20→boss_4。
     * 借用 skinId 欄位存編號（renderer 的 isBoss 分支優先處理，不與魚外觀衝突）；
     * 需知會 entities／game-logic 負責人 */
    b->skinId = level / 5 - 1;
    b->width  = 40.0f * sizeMul;   /* 一般魚 40×20，v0.3 一律 ×2（80×40） */
    b->height = 20.0f * sizeMul;
    b->speedMul = game_boss_speed_mul(level);   /* 0.7：比對手慢 */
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
 *   - 競爭魚補到本關數量（3 + 關卡/2）
 *   - Boss 關確保場上有一隻 Boss，並移除其他競爭魚（只留 Boss）
 */
static void sync_level_fish(EntityPool *pool, const Game *game)
{
    if (game_is_boss_level(game->level)) {
        /* Boss 關：移除所有非 Boss、非玩家的魚（只留 Boss 與玩家魚） */
        for (int i = 0; i < ENTITY_POOL_CAPACITY; i++) {
            Entity *e = &pool->items[i];
            if (!e->active || e->type != ENTITY_FISH) continue;
            if (e->isPlayer || e->isBoss) continue;
            entity_pool_free(pool, i);
        }
        bool hasBoss = false;
        for (int i = 0; i < ENTITY_POOL_CAPACITY; i++) {
            if (pool->items[i].active && pool->items[i].isBoss) {
                hasBoss = true;
                break;
            }
        }
        if (!hasBoss) spawn_boss(pool, game->level);
        return;
    }

    int need = game_level_opponents(game->level) - count_fish(pool, false);
    for (int i = 0; i < need; i++) spawn_opponent(pool, game->level);
}

/*
 * 玩家魚：跟隨滑鼠游動（follow-swim）。
 * 朝游標方向加速，指數平滑＋最大速度限制；接近游標時減速避免抖動。
 * v0.3 新增：
 *   - 朝向（facing）：游標在魚頭左／右側時朝該側，死區內不切換（防抖動）
 *   - 毒餌減速：slowTimer > 0 時最大速度 × POISON_SLOW_FACTOR
 */
static void update_player_fish(Entity *p, float dt)
{
    Vector2 m = GetMousePosition();
    float tx = m.x - p->width / 2.0f;
    float ty = m.y - p->height / 2.0f;
    float dx = tx - p->x;
    float dy = ty - p->y;
    float dist = sqrtf(dx * dx + dy * dy);

    /* --- 朝向：游標相對魚頭中心的水平位置（死區＋滯後防抖動） --- */
    float headDx = m.x - (p->x + p->width / 2.0f);
    if (headDx > FACING_DEADZONE) {
        p->facing = 1;    /* 游標在右側 → 朝右 */
    } else if (headDx < -FACING_DEADZONE) {
        p->facing = -1;   /* 游標在左側 → 朝左 */
    }
    /* 死區內（|headDx| ≤ 5px）：維持目前朝向，不切換 */

    /* --- 垂直朝向：游標相對魚頭中心的垂直位置（死區＋滯後防抖動） --- */
    float headDy = m.y - (p->y + p->height / 2.0f);
    if (headDy > FACING_DEADZONE) {
        p->facingY = 1;   /* 游標在下方 → 朝下 */
    } else if (headDy < -FACING_DEADZONE) {
        p->facingY = -1;  /* 游標在上方 → 朝上 */
    }
    /* 死區內（|headDy| ≤ 5px）：維持目前垂直朝向，不切換 */

    /* --- 速度：毒餌減速期間最大速度減半 --- */
    float maxSpeed = ENTITY_PLAYER_FISH_SPEED;
    if (p->slowTimer > 0.0f) {
        p->slowTimer -= dt;
        maxSpeed *= POISON_SLOW_FACTOR;
    }

    float desiredVx = 0.0f, desiredVy = 0.0f;
    if (dist > 2.0f) {
        float speed = maxSpeed;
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
        /* 暫停／恢復音效：依切換後的狀態播放（game.c 不依賴音訊層） */
        if (g->paused) audio_play(SOUND_PAUSE);
        else           audio_play(SOUND_RESUME);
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

    /* 五張預覽卡（程序化卡通魚＋游動擺動，feat/art 延伸更新） */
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

        /* 魚預覽：與遊戲內相同的程序化卡通魚＋游動擺動動畫
         * （feat/art 延伸更新 API） */
        renderer_draw_fish_preview(i, (float)(cx + cardW / 2), (float)(y + 50), 64.0f);

        /* 名稱：繪製在每張卡片正下方、以卡片中心水平置中
         * （feat/art 延伸更新：原本用全螢幕置中的 API，五個名稱全部
         *   重疊在畫面中央；改用 centered_at 以卡片中心為基準） */
        renderer_draw_text_centered_at(FISH_NAMES[i], cx + cardW / 2, y + cardH + 10, 16,
                                       255, sel ? 215 : 255, sel ? 0 : 255);
    }

    renderer_draw_text_centered("← → 選擇　ENTER 開始", 420, 20, 220, 220, 220);
    renderer_draw_text_centered(TextFormat("最高分：%d", g->highScore), 470, 18, 255, 215, 0);
}

/*
 * 關卡內狀態（由 main() 持有並重置）：
 *   prevLevel       上一幀的關卡（偵測關卡切換 → 同步魚群）
 *   driftTime       海流漂移修飾詞的相位計時（秒）
 *   countdownPlayed 本關是否已播倒數警示 sting（防重複）
 *   lastTickSec     最後播放倒數 tick 的秒數（-1＝尚未播）
 */
typedef struct {
    int   prevLevel;
    float driftTime;
    bool  countdownPlayed;
    float lastTickSec;
} PlayState;

/* 依關卡修飾詞決定食物種類（金 8%／毒 10%／彩虹 4%／其餘一般） */
static int roll_food_type(void)
{
    int roll = GetRandomValue(1, 100);
    if (roll <= CHANCE_GOLD)    return 1;   /* 金 */
    if (roll <= CHANCE_GOLD + CHANCE_POISON)   return 2;   /* 毒 */
    if (roll <= CHANCE_GOLD + CHANCE_POISON + CHANCE_RAINBOW) return 3;   /* 彩虹 */
    return 0;   /* 一般 */
}

/* 嘴巴碰撞偵測（v0.3 修正）：以「魚嘴位置＋半徑」取代全身 AABB。
 * 偵測區域＝從「魚頭中心」到「嘴部尖端」的線段，再向外掃出 MOUTH_RADIUS（13px）
 * 的圓（即膠囊形）：
 *   - 頭中心＝碰撞盒中心；嘴部尖端＝頭中心沿「游動方向」偏移 28px
 *     （貼圖 56px、碰撞盒 40px，嘴約在碰撞盒邊緣再往外）。
 *   - 游動方向＝魚的實際游動速度向量（二維），嘴巴真正指向魚游的方向，
 *     而非純水平。解決「AI 斜向追逐時嘴巴水平卻吃到斜向食物」與
 *     「玩家斜向游時嘴巴水平卻吃不到」，也修正「水平游時嘴巴被 facingY
 *     符號退回掰成斜向下」的幾何錯誤。
 *   - 用線段而非單點，可消除「食物在正上／正下方」的死角。
 * 回傳 true 表示該魚的嘴部碰到該食物。 */
static bool mouth_hits_food(const Entity *fish, const Entity *food)
{
    /* 食物中心 */
    float fx = food->x + food->width / 2.0f;
    float fy = food->y + food->height / 2.0f;

    /* 魚頭中心 */
    float cx = fish->x + fish->width / 2.0f;
    float cy = fish->y + fish->height / 2.0f;

    /* 游動方向（二維）：以「實際游動速度向量」為準，嘴巴指向魚游的方向。
     * 水平游→嘴巴水平、斜向游→嘴巴斜向；不會被 facingY 的符號退回在 vy≈0 時
     * 強制掰成 45°（修正「水平游時嘴巴卻斜向下、嘴尖離食物過遠」的幾何錯誤）。
     * 速度幾乎為零（靜止）時，退回 facing／facingY 的朝向。 */
    float fvx = fish->vx, fvy = fish->vy;
    float vlen = sqrtf(fvx * fvx + fvy * fvy);
    float ux, uy;
    if (vlen > 1.0f) {
        ux = fvx / vlen;
        uy = fvy / vlen;
    } else {
        int dirX = (fish->facing != 0) ? fish->facing : 1;
        int dirY = (fish->facingY != 0) ? fish->facingY : 0;
        float dlen = sqrtf((float)(dirX * dirX + dirY * dirY));
        if (dlen < 0.001f) { dirX = 1; dirY = 0; dlen = 1.0f; }
        ux = (float)dirX / dlen;
        uy = (float)dirY / dlen;
    }

    /* 嘴部尖端：頭中心沿游動方向偏移 28px（貼圖嘴部約在頭前） */
    float mx = cx + ux * 28.0f;
    float my = cy + uy * 28.0f;

    /* 膠囊形偵測：食物中心到「頭中心→嘴部尖端」線段的最短距離 ≤ MOUTH_RADIUS。
     * 線段任意方向，用標準投影參數 t 夾在 [0,1] 求最近點。 */
    float sx = mx - cx, sy = my - cy;             /* 線段方向向量 */
    float t = ((fx - cx) * sx + (fy - cy) * sy) / (sx * sx + sy * sy);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    float nx = cx + t * sx;                        /* 線段上最近點 */
    float ny = cy + t * sy;
    float dx = fx - nx;
    float dy = fy - ny;
    return (dx * dx + dy * dy) <= (MOUTH_RADIUS * MOUTH_RADIUS);
}

/*
 * 玩家吃到食物（v0.4）：依食物種類計分、套用 Combo 與特殊效果。
 *   一般：      SCORE_PER_FOOD × Combo 倍數，吃食物音高隨 Combo 升調
 *   金食物：    GOLD_FOOD_POINTS × Combo 倍數，清脆鈴聲
 *   彩虹飼料：  每顆固定 RAINBOW_FOOD_POINTS（100）分，不乘 Combo
 *   毒食物：    Combo 中斷 −20 分，低嗚音效，玩家魚減速 POISON_SLOW_TIME 秒
 * 飄字與泡泡在食物被吃的位置產生（計分回饋）。
 */
static void handle_player_eat(Game *g, Entity *p, int foodType, float fx, float fy)
{
    int points = 0;

    switch (foodType) {
    case 1:   /* 金食物：50 × Combo */
        points = GOLD_FOOD_POINTS * game_combo_tick(g);
        audio_play(SOUND_GOLD);
        renderer_spawn_float_text(TextFormat("+%d", points), fx, fy,
                                  (Color){ 255, 215, 0, 255 }, 22);
        break;

    case 2:   /* 毒食物：Combo 中斷、玩家魚減速 */
        points = game_combo_break(g);
        p->slowTimer = POISON_SLOW_TIME;
        audio_play(SOUND_POISON);
        renderer_spawn_float_text("-20", fx, fy, (Color){ 170, 90, 220, 255 }, 22);
        break;

    case 3:   /* 彩虹飼料：每顆固定 100 分（不乘 Combo，v0.4） */
        points = RAINBOW_FOOD_POINTS;
        audio_play_pitched(SOUND_EAT, audio_combo_pitch(g->combo));
        renderer_spawn_float_text(TextFormat("+%d", points), fx, fy,
                                  (Color){ 255, 100, 200, 255 }, 24);
        break;

    default:  /* 一般食物：基礎分 × Combo */
        points = SCORE_PER_FOOD * game_combo_tick(g);
        audio_play_pitched(SOUND_EAT, audio_combo_pitch(g->combo));
        renderer_spawn_float_text(TextFormat("+%d", points), fx, fy,
                                  (Color){ 255, 255, 255, 255 }, 20);
        break;
    }

    game_on_food_eaten(g, points);   /* 加減分（含即時最高分） */

    /* Combo ≥2：顯示倍數飄字（毒食物中斷 Combo，不顯示） */
    if (foodType != 2 && g->combo >= 2) {
        renderer_spawn_float_text(TextFormat("×%d", g->combo), fx, fy - 20.0f,
                                  (Color){ 255, 255, 120, 255 }, 18);
    }

    /* 泡泡粒子回饋（毒食物不產生泡泡） */
    if (foodType != 2) {
        renderer_spawn_bubbles(fx, fy, 5);
    }
}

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
        ps->driftTime = 0.0f;
        ps->countdownPlayed = false;
        ps->lastTickSec = -1.0f;
        sync_level_fish(pool, g);
    }

    /* 1.6 倒數警示（v0.3）：最後 10 秒開頭播 sting、每秒 tick */
    if (g->timeLeft <= 10.0f && g->timeLeft > 0.0f) {
        if (!ps->countdownPlayed) {
            ps->countdownPlayed = true;
            audio_play(SOUND_COUNTDOWN);
        }
        float sec = ceilf(g->timeLeft);
        if (sec != ps->lastTickSec) {
            ps->lastTickSec = sec;
            audio_play(SOUND_TICK);
        }
    }

    /* 1.7 海流漂移相位累加（只在 DRIFT 修飾詞關卡有意義） */
    ps->driftTime += dt;

    /* 2. 定時生成食物（池滿時忽略此次生成）。
     *    v0.3：隨機深度 y∈[0,450]（不再固定頂緣）、特殊食物種類、
     *          高速下沉修飾詞加快食物 vy */
    GameModifier mod = game_level_modifier(g->level);
    if (game_should_spawn_food(g)) {
        Entity *food = entity_pool_spawn(pool, ENTITY_FOOD,
                          (float)GetRandomValue(0, SCREEN_WIDTH - 8),
                          (float)GetRandomValue(0, (int)FOOD_SPAWN_DEPTH));
        if (food != NULL) {
            food->foodType   = roll_food_type();        /* 金／毒／彩虹／一般 */
            food->attractAll = (food->foodType == 3);   /* 彩虹：所有 AI 追逐 */
            food->vy *= game_modifier_sink_mul(mod);    /* 高速下沉 ×1.8 */
            audio_play(SOUND_SPLASH);   /* 食物落水 → 水花音效 */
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

        /* 海流漂移修飾詞（v0.3）：所有魚水平速度疊加正弦。
         * 以位移增量實作（等效 vx += 正弦 × dt），不破壞 AI 速度狀態；
         * 正弦淨位移為零，魚不會因此飄出視窗 */
        if (pool->items[i].type == ENTITY_FISH && mod == MODIFIER_DRIFT) {
            pool->items[i].x += sinf(ps->driftTime * DRIFT_OMEGA)
                              * DRIFT_AMPER * dt;
        }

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

    /* 4. 碰撞偵測：嘴巴點偵測（v0.3 取代全身 AABB）；
     *    只有玩家計分；競爭魚與 Boss 搶食物但不計分 */
    for (int i = 0; i < ENTITY_POOL_CAPACITY; i++) {
        if (!pool->items[i].active || pool->items[i].type != ENTITY_FISH) continue;

        for (int j = 0; j < ENTITY_POOL_CAPACITY; j++) {
            if (!pool->items[j].active || pool->items[j].type != ENTITY_FOOD) continue;

            if (mouth_hits_food(&pool->items[i], &pool->items[j])) {
                /* 記錄食物被吃瞬間的位置與種類（計分／飄字／泡泡用） */
                float fx = pool->items[j].x + pool->items[j].width  * 0.5f;
                float fy = pool->items[j].y + pool->items[j].height * 0.5f;
                int   ftype = pool->items[j].foodType;

                entity_pool_free(pool, j);          /* 食物被吃掉 → 回收槽位 */
                if (pool->items[i].isPlayer) {
                    handle_player_eat(g, &pool->items[i], ftype, fx, fy);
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

    /* Combo 顯示（v0.3）：倍數 ≥2 時顯示（2.0s 視窗內連續吃到） */
    if (g->combo >= 2) {
        renderer_draw_text(TextFormat("Combo ×%d", g->combo),
                           10, 66, 22, 255, 255, 120);
    }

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

    /* 關卡修飾詞（v0.3）：第 3 關起顯示（海流漂移／高速下沉／對手加速） */
    GameModifier mod = game_level_modifier(g->level);
    if (mod != MODIFIER_NONE) {
        renderer_draw_text_centered(
            TextFormat("修飾詞：%s", game_modifier_name(mod)),
            62, 16, 180, 230, 255);
    }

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
    PlayState ps = { .prevLevel = 1, .driftTime = 0.0f,
                     .countdownPlayed = false, .lastTickSec = -1.0f };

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
                ps.driftTime = 0.0f;
                ps.countdownPlayed = false;
                ps.lastTickSec = -1.0f;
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

        /* 飄字與泡泡粒子更新（v0.3）：PLAYING 期間每幀更新；
         * 暫停中仍持續（純視覺回饋，不影響遊戲狀態） */
        if (game.state == GAME_STATE_PLAYING) {
            renderer_update_float_texts(dt);
            renderer_update_bubble_particles(dt);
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
            /* 泡泡粒子與飄字（計分回饋）：物件之上、HUD 之下 */
            renderer_draw_bubble_particles();
            renderer_draw_float_texts();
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
