/*
 * entity.h - 物件系統（魚、食物等）
 * 分支：feat/entities
 *
 * 純 C 資料結構，不依賴 raylib，
 * 繪圖由 renderer 層負責（見 renderer.h）。
 */
#ifndef ENTITY_H
#define ENTITY_H

#include <stdbool.h>

/* 物件類型 */
typedef enum {
    ENTITY_FISH,  /* 魚 */
    ENTITY_FOOD,  /* 食物 */
} EntityType;

/* 通用物件結構 */
typedef struct Entity {
    EntityType type;   /* 物件類型 */
    float x, y;        /* 位置（左上角） */
    float vx, vy;      /* 速度（像素/秒） */
    float width;       /* 寬度 */
    float height;      /* 高度 */
    bool active;       /* 是否存活（false = 可被回收） */
} Entity;

/* 初始化物件（設定類型、位置、尺寸、初始速度） */
void entity_init(Entity *e, EntityType type, float x, float y);

/* 依 dt（秒）更新位置 */
void entity_update(Entity *e, float dt);

#endif /* ENTITY_H */
