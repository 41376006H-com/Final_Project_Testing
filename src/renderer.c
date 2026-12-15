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
#include <stdlib.h>
#include <string.h>

#define FISH_COUNT    7
#define BUBBLE_COUNT  3
#define SEAWEED_COUNT 8
#define ROCK_COUNT    2
#define SAND_COUNT    4
#define BG_BUBBLES    12   /* 背景上升泡泡數量 */
#define SAND_TILE     64   /* 沙塊尺寸（正方形） */

#define FONT_FILE     "assets/fonts/ark-pixel-10px-proportional-zh_hant.otf"
#define FONT_BASE_SIZE 16  /* 字型基底尺寸（DrawTextEx 再依需求縮放） */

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

/* ===== 字型（像素風中文字型，缺失時退回 raylib 預設字型） ===== */
static Font uiFont = { 0 };
static bool uiFontReady = false;

/*
 * 建立 LoadFontEx 所需的 codepoint 清單。
 * 涵蓋：ASCII 32~126（數字、英文、標點）＋ 本遊戲 UI 用到的中文字。
 * 中文字若不在字型內，raylib 會以 '?' 取代，不影響其他文字。
 */
static int *build_font_codepoints(int *outCount)
{
    /* ASCII 32~126 */
    static const int asciiCount = 95;
    /* 遊戲 UI 與訊息字串用到的中文字（去重，含全形標點） */
    static const int cjk[] = {
        0x4E2D, /* 中 */ 0x5165, /* 入 */ 0x5206, /* 分 */ 0x5230, /* 到 */
        0x53D6, /* 取 */ 0x53EF, /* 可 */ 0x56DE, /* 回 */ 0x578B, /* 型 */
        0x584A, /* 塊 */ 0x59CB, /* 始 */ 0x5B57, /* 字 */ 0x5DF2, /* 已 */
        0x6216, /* 或 */ 0x6232, /* 戲 */ 0x6309, /* 按 */ 0x6574, /* 整 */
        0x6578, /* 數 */ 0x6587, /* 文 */ 0x65B0, /* 新 */ 0x6642, /* 時 */
        0x6700, /* 最 */ 0x6750, /* 材 */ 0x6CD5, /* 法 */ 0x6D88, /* 消 */
        0x7121, /* 無 */ 0x793A, /* 示 */ 0x7D00, /* 紀 */ 0x7D20, /* 素 */
        0x80FD, /* 能 */ 0x8272, /* 色 */ 0x8A2D, /* 設 */ 0x8ABF, /* 調 */
        0x8F09, /* 載 */ 0x9000, /* 退 */ 0x904A, /* 遊 */ 0x91CD, /* 重 */
        0x91CF, /* 量 */ 0x9304, /* 錄 */ 0x958B, /* 開 */ 0x9593, /* 間 */
        0x975C, /* 靜 */ 0x97F3, /* 音 */ 0x9810, /* 預 */ 0x986F, /* 顯 */
        0x9935, /* 餵 */ 0x9AD8, /* 高 */ 0x9B5A, /* 魚 */
        0xFF01, /* ！ */ 0xFF08, /* （ */ 0xFF09, /* ） */ 0xFF0C, /* ， */
    };
    int cjkCount = (int)(sizeof(cjk) / sizeof(cjk[0]));

    int total = asciiCount + cjkCount;
    int *cps = (int *)RL_MALLOC(sizeof(int) * (size_t)total);
    if (cps == NULL) { *outCount = 0; return NULL; }

    int idx = 0;
    for (int c = 32; c <= 126; c++) cps[idx++] = c;
    for (int i = 0; i < cjkCount; i++) cps[idx++] = cjk[i];

    *outCount = total;
    return cps;
}

/* 載入像素風中文字型；失敗時保持 uiFontReady=false（退回預設字型） */
static void load_ui_font(void)
{
    int cpCount = 0;
    int *cps = build_font_codepoints(&cpCount);
    if (cps == NULL) return;

    uiFont = LoadFontEx(FONT_FILE, FONT_BASE_SIZE, cps, cpCount);
    RL_FREE(cps);

    if (uiFont.glyphs != NULL) {
        uiFontReady = true;
    } else {
        TraceLog(LOG_WARNING, "renderer: 無法載入字型 %s（退回預設字型，中文可能無法顯示）",
                 FONT_FILE);
    }
}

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

    load_ui_font();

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
    Color color = (Color){ r, g, b, 255 };
    if (uiFontReady) {
        DrawTextEx(uiFont, text, (Vector2){ (float)x, (float)y },
                   (float)fontSize, 1.0f, color);
    } else {
        DrawText(text, x, y, fontSize, color);
    }
}

void renderer_draw_text_centered(const char *text, int y, int fontSize, int r, int g, int b)
{
    Color color = (Color){ r, g, b, 255 };
    int textWidth;

    if (uiFontReady) {
        Vector2 spacing = { 1.0f, 1.0f };
        textWidth = (int)MeasureTextEx(uiFont, text, (float)fontSize, spacing.x).x;
    } else {
        textWidth = MeasureText(text, fontSize);
    }

    int x = (GetScreenWidth() - textWidth) / 2;
    renderer_draw_text(text, x, y, fontSize, r, g, b);
}

void renderer_close(void)
{
    for (int i = 0; i < FISH_COUNT; i++)    if (texFish[i].id)    UnloadTexture(texFish[i]);
    for (int i = 0; i < BUBBLE_COUNT; i++)  if (texBubble[i].id)  UnloadTexture(texBubble[i]);
    for (int i = 0; i < SEAWEED_COUNT; i++) if (texSeaweed[i].id) UnloadTexture(texSeaweed[i]);
    for (int i = 0; i < ROCK_COUNT; i++)    if (texRock[i].id)    UnloadTexture(texRock[i]);
    for (int i = 0; i < SAND_COUNT; i++)    if (texSand[i].id)    UnloadTexture(texSand[i]);

    if (uiFontReady) UnloadFont(uiFont);

    CloseAudioDevice();
    CloseWindow();
}