/*
 * renderer.c - 繪圖層實作（raylib 封裝）
 * 分支：feat/art
 *
 * 使用 Kenney「Fish Pack」2.0（CC0，見 assets/sprites/LICENSE.txt）：
 *   - 背景：水漸層 + 沙底圖塊 + 岩石／海藻裝飾 + 上升泡泡
 *   - 魚：七色魚貼圖，依 vx 正負翻轉朝向，游動時輕微擺動
 *   - 食物：小顆粒（圓形）
 * 若素材載入失敗，自動退回佔位色塊，確保遊戲仍可執行。
 */
#include "renderer.h"
#include "raylib.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#define FISH_COUNT    7
#define BUBBLE_COUNT  3
#define SEAWEED_COUNT 8
#define ROCK_COUNT    2
#define SAND_COUNT    4
#define BG_BUBBLES    12   /* 背景上升泡泡數量 */
#define SAND_TILE     64   /* 沙塊尺寸（正方形） */

/* ===== 貼圖控制代碼 ===== */
static Texture2D texFish[FISH_COUNT];
static Texture2D texBubble[BUBBLE_COUNT];
static Texture2D texSeaweed[SEAWEED_COUNT];
static Texture2D texRock[ROCK_COUNT];
static Texture2D texSand[SAND_COUNT];

static const char *FISH_FILES[FISH_COUNT] = {
    "fish_blue.png", "fish_orange.png", "fish_green.png",
    "fish_pink.png", "fish_red.png", "fish_brown.png", "fish_grey.png",
};
static const char *BUBBLE_FILES[BUBBLE_COUNT] = {
    "bubble_a.png", "bubble_b.png", "bubble_c.png",
};
static const char *SEAWEED_FILES[SEAWEED_COUNT] = {
    "background_seaweed_a.png", "background_seaweed_b.png",
    "background_seaweed_c.png", "background_seaweed_d.png",
    "background_seaweed_e.png", "background_seaweed_f.png",
    "background_seaweed_g.png", "background_seaweed_h.png",
};
static const char *ROCK_FILES[ROCK_COUNT] = {
    "background_rock_a.png", "background_rock_b.png",
};
static const char *SAND_FILES[SAND_COUNT] = {
    "terrain_sand_top_a.png", "terrain_sand_top_b.png",
    "terrain_sand_top_c.png", "terrain_sand_top_d.png",
};

/* 海藻／岩石的固定裝飾位置（x 座標） */
static const int SEAWEED_X[SEAWEED_COUNT] = {
    20, 110, 250, 370, 470, 560, 680, 760,
};
static const int ROCK_X[ROCK_COUNT] = { 180, 620 };

/* ===== 背景泡泡（ Renderer 內部狀態，不屬於遊戲邏輯） ===== */
typedef struct {
    float x, y;      /* 位置 */
    float speed;     /* 上升速度（像素/秒） */
    float size;      /* 繪製尺寸 */
    int   sprite;    /* 泡泡貼圖索引 */
} BgBubble;

static BgBubble bgBubbles[BG_BUBBLES];
static bool bubblesReady = false;

/* 載入單張貼圖；失敗時 id == 0，呼叫端可偵測 */
static void load_texture(const char *file, Texture2D *out)
{
    char path[128];
    snprintf(path, sizeof(path), "assets/sprites/%s", file);
    *out = LoadTexture(path);
    if (out->id == 0) {
        TraceLog(LOG_WARNING, "renderer: 無法載入素材 %s（退回色塊）", path);
    }
}

/* 魚的顏色索引：以物件池槽位雜湊，同一條魚固定不變色 */
static int fish_texture_index(const Entity *e)
{
    return (int)(((uintptr_t)e / sizeof(Entity)) % FISH_COUNT);
}

void renderer_init(int width, int height, const char *title)
{
    InitWindow(width, height, title);
    InitAudioDevice();
    SetTargetFPS(60);

    for (int i = 0; i < FISH_COUNT; i++)    load_texture(FISH_FILES[i], &texFish[i]);
    for (int i = 0; i < BUBBLE_COUNT; i++)  load_texture(BUBBLE_FILES[i], &texBubble[i]);
    for (int i = 0; i < SEAWEED_COUNT; i++) load_texture(SEAWEED_FILES[i], &texSeaweed[i]);
    for (int i = 0; i < ROCK_COUNT; i++)    load_texture(ROCK_FILES[i], &texRock[i]);
    for (int i = 0; i < SAND_COUNT; i++)    load_texture(SAND_FILES[i], &texSand[i]);

    /* 初始化背景泡泡 */
    for (int i = 0; i < BG_BUBBLES; i++) {
        bgBubbles[i].x      = (float)GetRandomValue(0, width - 1);
        bgBubbles[i].y      = (float)GetRandomValue(0, height - 1);
        bgBubbles[i].speed  = (float)GetRandomValue(20, 60);
        bgBubbles[i].size   = (float)GetRandomValue(10, 28);
        bgBubbles[i].sprite = GetRandomValue(0, BUBBLE_COUNT - 1);
    }
    bubblesReady = true;
}

void renderer_begin(void)
{
    BeginDrawing();
}

void renderer_end(void)
{
    EndDrawing();
}

/* 背景：水漸層、沙底、岩石、海藻（搖曳）、上升泡泡 */
static void draw_water_background(int width, int height, float dt)
{
    /* 水：上淺下深的藍色漸層 */
    DrawRectangleGradientV(0, 0, width, height,
                           (Color){ 96, 180, 230, 255 },
                           (Color){ 12, 45, 95, 255 });

    if (texSand[0].id == 0) return;  /* 素材不足：只畫漸層 */

    /* 沙底：一排 64×64 沙塊鋪滿底部 */
    for (int x = 0; x < width; x += SAND_TILE) {
        int i = (x / SAND_TILE) % SAND_COUNT;
        Rectangle src = { 0, 0, 64, 64 };
        Rectangle dst = { (float)x, (float)(height - SAND_TILE),
                          (float)SAND_TILE, (float)SAND_TILE };
        DrawTexturePro(texSand[i], src, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
    }

    /* 岩石：坐在沙上 */
    for (int i = 0; i < ROCK_COUNT; i++) {
        if (texRock[i].id == 0) continue;
        Rectangle src = { 0, 0, 64, 64 };
        Rectangle dst = { (float)ROCK_X[i], (float)(height - SAND_TILE - 30), 64, 64 };
        DrawTexturePro(texRock[i], src, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
    }

    /* 海藻：以底部為軸心輕微搖曳 */
    float t = GetTime();
    for (int i = 0; i < SEAWEED_COUNT; i++) {
        if (texSeaweed[i].id == 0) continue;
        float angle = sinf(t * 1.5f + (float)i * 0.9f) * 4.0f * DEG2RAD;
        Rectangle src = { 0, 0, 64, 64 };
        Rectangle dst = { (float)SEAWEED_X[i], (float)(height - SAND_TILE - 40), 64, 64 };
        DrawTexturePro(texSeaweed[i], src, dst,
                       (Vector2){ 32, 60 }, angle, WHITE);
    }

    /* 泡泡：上升、到頂後回到底部循環 */
    if (bubblesReady) {
        for (int i = 0; i < BG_BUBBLES; i++) {
            BgBubble *b = &bgBubbles[i];
            b->y -= b->speed * dt;
            if (b->y + b->size < 0) {
                b->y = (float)height + b->size;
                b->x = (float)GetRandomValue(0, width - 1);
            }
            if (texBubble[b->sprite].id == 0) continue;
            Rectangle src = { 0, 0, 64, 64 };
            Rectangle dst = { b->x, b->y, b->size, b->size };
            DrawTexturePro(texBubble[b->sprite], src, dst,
                           (Vector2){ 0, 0 }, 0.0f, WHITE);
        }
    }
}

void renderer_draw_background(void)
{
    draw_water_background(GetScreenWidth(), GetScreenHeight(), GetFrameTime());
}

/* 魚：貼圖 + 依 vx 翻轉 + 游動擺動 */
static void draw_fish(const Entity *e)
{
    int idx = fish_texture_index(e);

    if (texFish[idx].id == 0) {  /* 素材不足：退回色塊 */
        DrawRectangle((int)e->x, (int)e->y, (int)e->width, (int)e->height, ORANGE);
        return;
    }

    float cx = e->x + e->width / 2.0f;
    float cy = e->y + e->height / 2.0f;
    float size = 56.0f;  /* 貼圖略大於碰撞盒，看起來較自然 */

    /* 游動動畫：繞中心輕微擺動，相位由槽位決定（每條魚不同步） */
    float phase = (float)(idx * 1.7f + ((uintptr_t)e / sizeof(Entity)) % 13);
    float angle = sinf(GetTime() * 5.0f + phase) * 5.0f * DEG2RAD;

    Rectangle src = { 0, 0, 64, 64 };
    Rectangle dst = { cx - size / 2.0f, cy - size / 2.0f, size, size };
    if (e->vx < 0) dst.width = -dst.width;  /* 向左游時水平翻轉 */

    /* 旋轉原點＝貼圖中心，擺動才不會偏移 */
    DrawTexturePro(texFish[idx], src, dst, (Vector2){ 32, 32 }, angle, WHITE);
}

/* 食物：小顆粒（圓形 + 高光），比色塊更像魚餌 */
static void draw_food(const Entity *e)
{
    float cx = e->x + e->width / 2.0f;
    float cy = e->y + e->height / 2.0f;
    DrawCircleV((Vector2){ cx, cy }, 5.0f, (Color){ 140, 90, 40, 255 });
    DrawCircleV((Vector2){ cx - 1.5f, cy - 1.5f }, 1.5f, (Color){ 200, 150, 90, 255 });
}

void renderer_draw_entity(const Entity *e)
{
    if (!e->active) return;

    switch (e->type) {
    case ENTITY_FISH: draw_fish(e); break;
    case ENTITY_FOOD: draw_food(e); break;
    }
}

void renderer_draw_text(const char *text, int x, int y, int fontSize, int r, int g, int b)
{
    DrawText(text, x, y, fontSize, (Color){ r, g, b, 255 });
}

void renderer_close(void)
{
    for (int i = 0; i < FISH_COUNT; i++)    if (texFish[i].id)    UnloadTexture(texFish[i]);
    for (int i = 0; i < BUBBLE_COUNT; i++)  if (texBubble[i].id)  UnloadTexture(texBubble[i]);
    for (int i = 0; i < SEAWEED_COUNT; i++) if (texSeaweed[i].id) UnloadTexture(texSeaweed[i]);
    for (int i = 0; i < ROCK_COUNT; i++)    if (texRock[i].id)    UnloadTexture(texRock[i]);
    for (int i = 0; i < SAND_COUNT; i++)    if (texSand[i].id)    UnloadTexture(texSand[i]);

    CloseAudioDevice();
    CloseWindow();
}