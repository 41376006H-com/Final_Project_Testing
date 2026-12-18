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
    }
}

void entity_update(Entity *e, float dt)
{
    if (!e->active) return;

    e->x += e->vx * dt;
    e->y += e->vy * dt;

    /* 飼料水平擺動（v0.3.1）：下沉時正弦擺動，淨位移為零不會飄出視窗
     *（aiTimer 重用為相位累加器；食物不使用此欄位） */
    if (e->type == ENTITY_FOOD) {
        e->aiTimer += ENTITY_FOOD_SWAY_OMEGA * dt;
        e->x += cosf(e->aiTimer) * ENTITY_FOOD_SWAY_AMP * ENTITY_FOOD_SWAY_OMEGA * dt;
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
