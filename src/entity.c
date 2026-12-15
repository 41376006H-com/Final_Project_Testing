/*
 * entity.c - 物件系統實作
 * 分支：feat/entities
 */
#include "entity.h"

#include <math.h>
#include <stdlib.h>
#include <time.h>

void entity_init(Entity *e, EntityType type, float x, float y)
{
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

    switch (type) {
    case ENTITY_FISH:
        e->width = 40.0f;
        e->height = 20.0f;
        e->vx = 60.0f;   /* 預設往右游 */
        e->vy = 0.0f;
        break;

    case ENTITY_FOOD:
        e->width = 8.0f;
        e->height = 8.0f;
        e->vx = 0.0f;
        e->vy = 50.0f;   /* 緩慢下沉 */
        break;
    }
}

void entity_update(Entity *e, float dt)
{
    if (!e->active) return;

    e->x += e->vx * dt;
    e->y += e->vy * dt;
}

void entity_update_ai(Entity *e, const Entity *all, size_t count, float dt)
{
    if (!e->active || e->type != ENTITY_FISH) return;

    /* 延遲初始化隨機數種子（entity.c 不依賴 raylib，用標準 C 的 rand()） */
    static bool seeded = false;
    if (!seeded) {
        srand((unsigned int)time(NULL));
        seeded = true;
    }

    /* 1. 找最近的一顆 active 食物（用距離平方比較，避免開根號） */
    const Entity *target = NULL;
    float bestDistSq = -1.0f;
    for (size_t i = 0; i < count; i++) {
        const Entity *f = &all[i];
        if (!f->active || f->type != ENTITY_FOOD) continue;

        float dx = (f->x + f->width  * 0.5f) - (e->x + e->width  * 0.5f);
        float dy = (f->y + f->height * 0.5f) - (e->y + e->height * 0.5f);
        float distSq = dx * dx + dy * dy;

        if (bestDistSq < 0.0f || distSq < bestDistSq) {
            bestDistSq = distSq;
            target = f;
        }
    }

    if (target != NULL) {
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
        /* 2b. 沒有食物：隨機游動，每 1~2 秒換一個方向 */
        e->aiTimer -= dt;
        if (e->aiTimer <= 0.0f) {
            e->aiTimer = 1.0f + (float)(rand() % 1000) / 1000.0f;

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
