/*
 * entity.c - 物件系統實作
 * 分支：feat/entities
 */
#include "entity.h"

void entity_init(Entity *e, EntityType type, float x, float y)
{
    e->type = type;
    e->x = x;
    e->y = y;
    e->vx = 0.0f;
    e->vy = 0.0f;
    e->active = true;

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
