/*
 * physics.h - 物理／碰撞偵測
 * 分支：feat/entities（與物件系統共用）
 */
#ifndef PHYSICS_H
#define PHYSICS_H

#include <stdbool.h>
#include "entity.h"

/* 矩形重疊偵測（AABB） */
bool rect_overlap(float ax, float ay, float aw, float ah,
                  float bx, float by, float bw, float bh);

/* 兩個物件是否碰撞 */
bool entity_collides(const Entity *a, const Entity *b);

#endif /* PHYSICS_H */
