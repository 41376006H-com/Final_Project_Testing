/*
 * physics.c - 碰撞偵測實作
 * 分支：feat/entities
 */
#include "physics.h"

bool rect_overlap(float ax, float ay, float aw, float ah,
                  float bx, float by, float bw, float bh)
{
    return (ax < bx + bw) && (ax + aw > bx) &&
           (ay < by + bh) && (ay + ah > by);
}

bool entity_collides(const Entity *a, const Entity *b)
{
    if (!a->active || !b->active) return false;

    return rect_overlap(a->x, a->y, a->width, a->height,
                        b->x, b->y, b->width, b->height);
}
