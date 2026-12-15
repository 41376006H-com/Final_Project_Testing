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
#include <stddef.h>

/* 魚 AI 參數 */
#define ENTITY_FISH_CHASE_SPEED   100.0f  /* 追逐食物時的速度（像素/秒） */
#define ENTITY_FISH_WANDER_SPEED   50.0f  /* 隨機游動的速度（像素/秒） */

/* 玩家魚參數（feat/game-logic：滑鼠／觸控板操控） */
#define ENTITY_PLAYER_FISH_SPEED  140.0f  /* 玩家魚最大速度（像素/秒） */
#define ENTITY_PLAYER_ACCEL        6.0f   /* 玩家魚加速平滑係數（越大越跟手） */

/* 物件池容量 */
#define ENTITY_POOL_CAPACITY  128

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
    float aiTimer;     /* AI 計時器：隨機游動換向倒數（僅魚使用） */

    /* --- feat/game-logic 新增（2026-12，需知會物件系統負責人） --- */
    bool  isPlayer;    /* 玩家操控的魚：跳過 AI，由滑鼠控制，吃到食物才計分 */
    bool  isBoss;      /* Boss 魚：體型大、速度快，吃到食物不計分 */
    int   skinId;      /* 魚外觀 ID（0~4 對應五種 selectable 貼圖；-1 = 隨機） */
    float speedMul;    /* AI 追逐速度倍率（Boss／高關卡用；1.0 = 原速） */
} Entity;

/* 初始化物件（設定類型、位置、尺寸、初始速度） */
void entity_init(Entity *e, EntityType type, float x, float y);

/* 依 dt（秒）更新位置 */
void entity_update(Entity *e, float dt);

/*
 * 魚的 AI 更新（僅對 ENTITY_FISH 生效，其他類型直接返回）。
 * 行為：
 *   - 場景中有 active 食物 → 追逐「最近」的一顆食物
 *   - 沒有食物 → 隨機游動（random wander），每 1~2 秒換一個方向
 * 只修改速度（vx/vy），位置積分仍由 entity_update() 負責。
 *
 * all / count：整個物件陣列（用於搜尋食物）
 * dt：本影格秒數
 */
void entity_update_ai(Entity *e, const Entity *all, size_t count, float dt);

/*
 * 物件池（object pool）
 *
 * 目的：避免「線性掃描 active 旗標找空位」與「頻繁配置記憶體」。
 * 做法：預先配置固定大小的 Entity 陣列，用一個「可用索引堆疊」
 *       記錄哪些槽是空的。spawn 直接彈出一個空槽（O(1)），
 *       free 把索引推回堆疊（O(1)），完全不需掃描。
 */
typedef struct EntityPool {
    Entity items[ENTITY_POOL_CAPACITY];  /* 固定大小的物件儲存區 */
    int  freeStack[ENTITY_POOL_CAPACITY]; /* 可用槽索引堆疊 */
    int  freeTop;                        /* 堆疊頂（= 目前空槽數量） */
} EntityPool;

/* 初始化物件池：所有槽列為可用 */
void entity_pool_init(EntityPool *pool);

/*
 * 從池中取用一個槽並初始化為 active 物件。
 * 回傳該物件指標；若池已滿（無空槽）則回傳 NULL。
 */
Entity *entity_pool_spawn(EntityPool *pool, EntityType type, float x, float y);

/*
 * 回收指定索引的物件：標記 active=false 並把索引推回可用堆疊。
 * index 必須是先前 spawn 取得的合法索引。
 */
void entity_pool_free(EntityPool *pool, int index);

#endif /* ENTITY_H */
