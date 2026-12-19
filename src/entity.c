/*
 * entity.c - 物件系統實作
 * 分支：feat/entities
 */
#include "entity.h"

#include <math.h>
#include <stdlib.h>
#include <time.h>

/* 隨機數種子初始化（只播種一次）。
 * entity.c 不依賴 raylib，用標準 C 的 rand()。
 * v0.3：senseRadius 在 entity_init() 就需要隨機值，
 * 種子不能像舊版一樣延遲到 AI 執行時才播，故抽成 helper。 */
static void entity_seed_random(void)
{
    static bool seeded = false;
    if (!seeded) {
        srand((unsigned int)time(NULL));
        seeded = true;
    }
}

/* 障礙物尺寸表（v0.4，尺寸的單一來源；參數經組長確認，
 * 見 docs/SPRINT_v0.4.md 第五節）。
 * entity_init() 與 entity_spawn_obstacles() 共用，確保尺寸一致。 */
static void entity_obstacle_size(int obstacleType, float *w, float *h)
{
    switch (obstacleType) {
    case 1:  *w = 40.0f; *h = 100.0f; break;  /* 海草：細高、錨定海底 */
    case 2:  *w = 30.0f; *h = 80.0f;  break;  /* 氣泡柱：細長 */
    default: *w = 60.0f; *h = 60.0f;  break;  /* 岩石：方形（預設） */
    }
}

void entity_init(Entity *e, EntityType type, float x, float y)
{
    entity_seed_random();   /* 播種一次即可（helper 內部只播一次） */

    e->type = type;
    e->x = x;
    e->y = y;
    e->vx = 0.0f;
    e->vy = 0.0f;
    e->active = true;
    e->aiTimer = 0.0f;

    /* feat/game-logic 新增欄位的預設值 */
    e->isPlayer = false;
    e->isBoss   = false;
    e->skinId   = -1;      /* -1 = 隨機外觀 */
    e->speedMul = 1.0f;
    e->facing   = 0;       /* 渲染朝向未設定：渲染器退回 vx 符號（行為不變） */
    e->facingY  = 0;       /* 垂直朝向未設定：嘴巴偵測退回 vy 符號（行為不變） */
    e->slowTimer = 0.0f;   /* 無減速（僅玩家魚使用，物件池重用槽位需重設） */

    /* feat/entities 新增欄位的預設值 */
    e->senseRadius = 0.0f;   /* 食物不使用；魚於下方 switch 內給隨機值 */
    e->foodType    = 0;      /* 預設一般食物 */
    e->attractAll  = false;  /* 預設不全域吸引 */
    e->reactTimer  = 0.0f;   /* 食物不使用；魚於下方 switch 內給初始遲疑值 */
    e->obstacleType      = 0;    /* 預設岩石（spawn 函數會依子類型重設尺寸） */
    e->obstacleSlowTimer = 0.0f; /* 無減速（物件池重用槽位需重設） */

    switch (type) {
    case ENTITY_FISH:
        e->width = 40.0f;
        e->height = 20.0f;
        e->vx = 60.0f;   /* 預設往右游 */
        e->vy = 0.0f;
        /* 隨機感知半徑（200～320px）：每條魚視野不同，
         * 避免整群魚對同一顆食物同時全速反應（v0.3） */
        e->senseRadius = ENTITY_AI_SENSE_MIN
                       + (float)(rand() % 1000) / 1000.0f
                         * (ENTITY_AI_SENSE_MAX - ENTITY_AI_SENSE_MIN);
        /* 初始即有遲疑倒數：第一次鎖定食物也要先反應 0.4 秒（v0.3.2） */
        e->reactTimer = ENTITY_FISH_REACT_TIME;
        break;

    case ENTITY_FOOD:
        e->width = 8.0f;
        e->height = 8.0f;
        e->vx = 0.0f;
        e->vy = 35.0f;   /* 緩慢下沉（v0.3：50→35，讓飼料有沉入水中被爭搶的過程） */
        /* 重用 aiTimer 當擺動初始相位（食物不使用 AI 計時器，零侵入）：
         * 隨機初始相位，避免多顆飼料的擺動同步 */
        e->aiTimer = (float)(rand() % 628) / 100.0f;   /* 0 ~ 2π */
        break;

    case ENTITY_OBSTACLE:
        /* 尺寸依 obstacleType（spawn 函數設完子類型後會再呼叫
         * entity_obstacle_size() 重設；未設時預設岩石尺寸） */
        entity_obstacle_size(e->obstacleType, &e->width, &e->height);
        e->vx = 0.0f;   /* 障礙物靜止，不隨時間增生 */
        e->vy = 0.0f;
        break;
    }
}

void entity_update(Entity *e, float dt)
{
    if (!e->active) return;

    /* 障礙物撞擊減速（v0.4）：obstacleSlowTimer > 0 時位移 ×0.4，
     * 玩家與 AI 魚皆適用（玩家感受到減速回饋、AI 撞擊後變慢）；
     * 與毒餌 slowTimer 獨立（毒餌由 game-logic 的 update_player_fish 套用） */
    float slowFactor = 1.0f;
    if (e->type == ENTITY_FISH && e->obstacleSlowTimer > 0.0f) {
        e->obstacleSlowTimer -= dt;
        if (e->obstacleSlowTimer < 0.0f) e->obstacleSlowTimer = 0.0f;
        slowFactor = ENTITY_OBSTACLE_SLOW_FACTOR;
    }

    e->x += e->vx * dt * slowFactor;
    e->y += e->vy * dt * slowFactor;

    /* 飼料水平擺動（v0.3.1）：下沉時正弦擺動，淨位移為零不會飄出視窗
     *（aiTimer 重用為相位累加器；食物不使用此欄位） */
    if (e->type == ENTITY_FOOD) {
        e->aiTimer += ENTITY_FOOD_SWAY_OMEGA * dt;
        e->x += cosf(e->aiTimer) * ENTITY_FOOD_SWAY_AMP * ENTITY_FOOD_SWAY_OMEGA * dt;
    }
}

/*
 * 障礙物閃避（v0.4）：魚接近障礙物時疊加一個「隨距離線性衰減」的
 * 排斥向量，讓魚自然繞弧而行、不會撞死在原地。
 * 由 entity_update_ai() 的追逐與游蕩分支尾端呼叫；疊加後夾回
 * 原速度上限（追逐速度 × speedMul），維持 AI 速度感。
 * all／count：整個物件陣列（用於掃描障礙物）。
 */
static void entity_ai_avoid_obstacles(Entity *e, const Entity *all, size_t count)
{
    float avoidX = 0.0f, avoidY = 0.0f;

    for (size_t i = 0; i < count; i++) {
        const Entity *o = &all[i];
        if (!o->active || o->type != ENTITY_OBSTACLE) continue;

        /* 障礙物中心 → 魚中心的向量 */
        float dx = (e->x + e->width  * 0.5f) - (o->x + o->width  * 0.5f);
        float dy = (e->y + e->height * 0.5f) - (o->y + o->height * 0.5f);
        float dist = sqrtf(dx * dx + dy * dy);

        /* 觸發距離＝障礙物半對角線＋邊距：更遠則不閃避 */
        float halfDiag = sqrtf(o->width * o->width + o->height * o->height) * 0.5f;
        if (dist >= halfDiag + ENTITY_OBSTACLE_AVOID_MARGIN) continue;

        /* 零距離備援：往固定方向推，避免除以零產生 NaN */
        if (dist < 0.001f) {
            dx = 1.0f;
            dy = 0.0f;
            dist = 1.0f;
        }

        /* 排斥強度隨距離線性衰減：貼上時最強、觸發邊界處為零 */
        float strength = 1.0f - (dist - halfDiag) / ENTITY_OBSTACLE_AVOID_MARGIN;
        if (strength < 0.0f) strength = 0.0f;
        avoidX += (dx / dist) * strength;
        avoidY += (dy / dist) * strength;
    }

    if (avoidX == 0.0f && avoidY == 0.0f) return;   /* 附近無障礙物，不改變速度 */

    /* 疊加排斥向量：以目前速度為尺度（幾乎靜止時退回游蕩速度） */
    float speed = sqrtf(e->vx * e->vx + e->vy * e->vy);
    if (speed < 0.001f) speed = ENTITY_FISH_WANDER_SPEED;
    e->vx += avoidX * speed;
    e->vy += avoidY * speed;

    /* 夾回原速度上限（追逐速度 × speedMul），避免疊加後超速 */
    float maxSpeed = ENTITY_FISH_CHASE_SPEED * e->speedMul;
    float newSpeed = sqrtf(e->vx * e->vx + e->vy * e->vy);
    if (newSpeed > maxSpeed && newSpeed > 0.001f) {
        e->vx = e->vx / newSpeed * maxSpeed;
        e->vy = e->vy / newSpeed * maxSpeed;
    }
}

void entity_update_ai(Entity *e, const Entity *all, size_t count, float dt)
{
    if (!e->active || e->type != ENTITY_FISH) return;
    if (e->isPlayer) return;   /* 玩家魚由滑鼠控制，跳過 AI（防衛性判斷） */

    /* Boss 魚固定較大的感知半徑；一般魚用 init 時給的隨機值 */
    float senseRadiusSq = 0.0f;
    if (e->isBoss) {
        senseRadiusSq = ENTITY_BOSS_SENSE * ENTITY_BOSS_SENSE;
    } else {
        senseRadiusSq = e->senseRadius * e->senseRadius;
    }

    /* 1. 找目標食物（用距離平方比較，避免開根號）。
     *    優先序：attractAll（彩虹飼料，忽略感知半徑）＞感知半徑內最近＞無目標游蕩。
     *    v0.3.3：中心 y ＜ ENTITY_AI_MIN_DEPTH（80px）的新鮮飼料一律跳過——
     *    頂緣是禁止搶食區，等飼料沉入水中段（約 2.3 秒）才開始被追 */
    const Entity *target = NULL;
    float bestDistSq = -1.0f;

    /* 1a. 先找 attractAll 食物：所有 AI 都追（彩虹飼料效果） */
    for (size_t i = 0; i < count; i++) {
        const Entity *f = &all[i];
        if (!f->active || f->type != ENTITY_FOOD || !f->attractAll) continue;
        if (f->y + f->height * 0.5f < ENTITY_AI_MIN_DEPTH) continue;  /* 頂緣看不見 */

        float dx = (f->x + f->width  * 0.5f) - (e->x + e->width  * 0.5f);
        float dy = (f->y + f->height * 0.5f) - (e->y + e->height * 0.5f);
        float distSq = dx * dx + dy * dy;

        if (bestDistSq < 0.0f || distSq < bestDistSq) {
            bestDistSq = distSq;
            target = f;
        }
    }

    /* 1b. 沒有 attractAll 食物：只追「自己感知半徑內」最近的一顆 */
    if (target == NULL) {
        bestDistSq = -1.0f;
        for (size_t i = 0; i < count; i++) {
            const Entity *f = &all[i];
            if (!f->active || f->type != ENTITY_FOOD) continue;
            if (f->y + f->height * 0.5f < ENTITY_AI_MIN_DEPTH) continue;  /* 頂緣看不見 */

            float dx = (f->x + f->width  * 0.5f) - (e->x + e->width  * 0.5f);
            float dy = (f->y + f->height * 0.5f) - (e->y + e->height * 0.5f);
            float distSq = dx * dx + dy * dy;

            if (distSq > senseRadiusSq) continue;   /* 半徑外看不見 */

            if (bestDistSq < 0.0f || distSq < bestDistSq) {
                bestDistSq = distSq;
                target = f;
            }
        }
    }

    /* 1c. 反應遲疑（v0.3.2）：鎖定新目標後 0.4 秒內視同沒看見（維持游蕩），
     *     倒數歸零才全速追逐——打散魚群同時撲上的時間差，給玩家反應窗口 */
    bool hesitating = (target != NULL && e->reactTimer > 0.0f);
    if (hesitating) {
        e->reactTimer -= dt;
    }

    if (target != NULL && !hesitating) {
        /* 2a. 追逐：朝食物中心全速游去（speedMul：Boss／高關卡加速） */
        float speed = ENTITY_FISH_CHASE_SPEED * e->speedMul;
        float dx = (target->x + target->width  * 0.5f) - (e->x + e->width  * 0.5f);
        float dy = (target->y + target->height * 0.5f) - (e->y + e->height * 0.5f);
        float len = sqrtf(dx * dx + dy * dy);

        if (len > 0.001f) {
            e->vx = dx / len * speed;
            e->vy = dy / len * speed;
        }
        e->aiTimer = 0.0f;   /* 追逐中不換向，重設計時器 */
    } else {
        /* 2b. 游蕩：半徑內沒有食物、場上完全沒食物、或遲疑期間都走這邊，
         *     每 2~4 秒換一個方向（v0.3.1：游得更遠，掃過更大範圍） */
        if (target == NULL) {
            /* 失去目標：重置遲疑倒數，下次鎖定新食物要重新反應 0.4 秒 */
            e->reactTimer = ENTITY_FISH_REACT_TIME;
        }
        e->aiTimer -= dt;
        if (e->aiTimer <= 0.0f) {
            e->aiTimer = ENTITY_FISH_WANDER_DIR_MIN
                       + (float)(rand() % 1000) / 1000.0f
                         * (ENTITY_FISH_WANDER_DIR_MAX - ENTITY_FISH_WANDER_DIR_MIN);

            /* 方向角 0 ~ 2π；垂直分量減半，游動看起來較自然 */
            float angle = (float)(rand() % 628) / 100.0f;
            e->vx = cosf(angle) * ENTITY_FISH_WANDER_SPEED * e->speedMul;
            e->vy = sinf(angle) * ENTITY_FISH_WANDER_SPEED * 0.5f * e->speedMul;
        }
    }

    /* v0.4：追逐與游蕩都疊加障礙物閃避向量（繞行而非撞死在原地） */
    entity_ai_avoid_obstacles(e, all, count);
}

/* ===== 障礙物系統（v0.4） ===== */

int entity_spawn_obstacles(EntityPool *pool, int level, int screenW, int screenH)
{
    entity_seed_random();   /* 播種一次即可（helper 內部只播一次） */

    /* 數量＝基礎＋關卡數，上限 ENTITY_OBSTACLE_COUNT_MAX */
    int count = ENTITY_OBSTACLE_COUNT_BASE + level;
    if (count > ENTITY_OBSTACLE_COUNT_MAX) count = ENTITY_OBSTACLE_COUNT_MAX;

    int spawned = 0;
    for (int n = 0; n < count; n++) {
        int type = rand() % 3;   /* 0＝岩石、1＝海草、2＝氣泡柱 */
        float w, h;
        entity_obstacle_size(type, &w, &h);

        /* 可放置矩形：距視窗邊緣 ≥ SPAWN_MARGIN；
         * 岩石／氣泡柱頂界 ≥ ENTITY_AI_MIN_DEPTH（保留頂緣餵食區），
         * 海草錨定海底（y 固定、只有 x 隨機） */
        float minX = ENTITY_OBSTACLE_SPAWN_MARGIN;
        float maxX = (float)screenW - w - ENTITY_OBSTACLE_SPAWN_MARGIN;
        float minY, maxY;
        if (type == 1) {
            minY = (float)screenH - h - ENTITY_OBSTACLE_SPAWN_MARGIN;
            maxY = minY;   /* 海草 y 固定（海底），只有 x 隨機 */
        } else {
            minY = ENTITY_AI_MIN_DEPTH;
            maxY = (float)screenH - h - ENTITY_OBSTACLE_SPAWN_MARGIN;
        }
        if (maxX <= minX || maxY < minY) continue;   /* 無空間，跳過此顆 */

        /* 最多重試 30 次找不與既有障礙物／魚重疊的位置（防池擁擠時死迴圈） */
        bool placed = false;
        float x = 0.0f, y = 0.0f;
        for (int attempt = 0; attempt < 30; attempt++) {
            x = minX + (float)(rand() % 1000) / 1000.0f * (maxX - minX);
            y = (maxY > minY)
              ? minY + (float)(rand() % 1000) / 1000.0f * (maxY - minY)
              : minY;

            placed = true;
            for (size_t i = 0; i < ENTITY_POOL_CAPACITY; i++) {
                const Entity *o = &pool->items[i];
                if (!o->active) continue;
                if (o->type != ENTITY_OBSTACLE && o->type != ENTITY_FISH) continue;
                /* 矩形外擴 GAP 後檢查重疊（確保障礙物彼此與魚的最小間距） */
                if (x < o->x + o->width + ENTITY_OBSTACLE_GAP &&
                    x + w + ENTITY_OBSTACLE_GAP > o->x &&
                    y < o->y + o->height + ENTITY_OBSTACLE_GAP &&
                    y + h + ENTITY_OBSTACLE_GAP > o->y) {
                    placed = false;
                    break;
                }
            }
            if (placed) break;
        }
        if (!placed) continue;   /* 30 次仍找不到有效位置，跳過此顆 */

        Entity *ob = entity_pool_spawn(pool, ENTITY_OBSTACLE, x, y);
        if (ob == NULL) break;   /* 池滿，停止生成 */
        ob->obstacleType = type;
        entity_obstacle_size(type, &ob->width, &ob->height);   /* 尺寸單一來源 */
        spawned++;
    }
    return spawned;
}

void entity_obstacle_response(Entity *e, const Entity *all, size_t count)
{
    if (!e->active || e->type != ENTITY_FISH) return;   /* 只有魚撞障礙物（食物穿過） */

    for (size_t i = 0; i < count; i++) {
        const Entity *o = &all[i];
        if (!o->active || o->type != ENTITY_OBSTACLE) continue;

        /* AABB 重疊檢查（無重疊則跳過） */
        if (e->x >= o->x + o->width  || e->x + e->width  <= o->x ||
            e->y >= o->y + o->height || e->y + e->height <= o->y) {
            continue;
        }

        /* 沿最小穿透軸推出（保證不穿牆、不卡死）：
         * 計算四個方向各自的穿透深度，取最小者推出 */
        float overlapLeft   = (o->x + o->width)  - e->x;   /* 往右推 */
        float overlapRight  = (e->x + e->width)  - o->x;   /* 往左推 */
        float overlapTop    = (o->y + o->height) - e->y;   /* 往下推 */
        float overlapBottom = (e->y + e->height) - o->y;   /* 往上推 */

        float minOverlap = overlapLeft;
        int axis = 0;   /* 0＝往右推、1＝往左推、2＝往下推、3＝往上推 */
        if (overlapRight  < minOverlap) { minOverlap = overlapRight;  axis = 1; }
        if (overlapTop    < minOverlap) { minOverlap = overlapTop;    axis = 2; }
        if (overlapBottom < minOverlap) { minOverlap = overlapBottom; axis = 3; }

        switch (axis) {
        case 0: e->x = o->x + o->width;  break;
        case 1: e->x = o->x - e->width;  break;
        case 2: e->y = o->y + o->height; break;
        case 3: e->y = o->y - e->height; break;
        }

        /* 反彈：僅當速度分量朝障礙物時才反向 ×0.5
         * （避免魚已背離障礙物時反向造成震盪） */
        if (axis == 0 || axis == 1) {
            bool toward = (axis == 0) ? (e->vx > 0.0f) : (e->vx < 0.0f);
            if (toward) e->vx = -e->vx * ENTITY_OBSTACLE_BOUNCE_FACTOR;
        } else {
            bool toward = (axis == 2) ? (e->vy > 0.0f) : (e->vy < 0.0f);
            if (toward) e->vy = -e->vy * ENTITY_OBSTACLE_BOUNCE_FACTOR;
        }

        /* 啟動減速（0.8 秒 ×0.4，由 entity_update 套用）；
         * 撞擊回饋與反彈分開：即使速度未朝障礙物也啟動減速 */
        e->obstacleSlowTimer = ENTITY_OBSTACLE_SLOW_TIME;
        break;   /* 每影格只回應重疊的第一顆障礙物，避免多顆碰撞疊加 */
    }
}

/* ===== 物件池 ===== */

void entity_pool_init(EntityPool *pool)
{
    /* 所有槽列為可用：堆疊依序放入 0..CAPACITY-1 */
    for (int i = 0; i < ENTITY_POOL_CAPACITY; i++) {
        pool->items[i].active = false;
        pool->freeStack[i] = i;
    }
    pool->freeTop = ENTITY_POOL_CAPACITY;
}

Entity *entity_pool_spawn(EntityPool *pool, EntityType type, float x, float y)
{
    if (pool->freeTop <= 0) {
        return NULL;   /* 池已滿，無可用槽 */
    }

    int index = pool->freeStack[--pool->freeTop];   /* 彈出一個空槽（O(1)） */
    entity_init(&pool->items[index], type, x, y);
    return &pool->items[index];
}

void entity_pool_free(EntityPool *pool, int index)
{
    if (index < 0 || index >= ENTITY_POOL_CAPACITY) return;
    if (!pool->items[index].active) return;          /* 避免重複回收 */

    pool->items[index].active = false;
    pool->freeStack[pool->freeTop++] = index;        /* 索引推回堆疊（O(1)） */
}
