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
#include "font_codepoints.h"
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

#define FONT_FILE     "assets/fonts/fusion-pixel-12px-proportional-zh_tw.otf"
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
 * v0.3（feat/art）：改用自動產生檔 include/font_codepoints.h，
 * 由 tools/gen_font_codepoints.py 於每次建置時掃描原始碼產生。
 * 此後新增中文 UI 字串不必手動補表。
 */
static int *build_font_codepoints(int *outCount)
{
    int total = FONT_CODEPOINT_COUNT;
    int *cps = (int *)RL_MALLOC(sizeof(int) * (size_t)total);
    if (cps == NULL) { *outCount = 0; return NULL; }

    memcpy(cps, font_codepoints, sizeof(int) * (size_t)total);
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

/* ===== 五種可選魚的外觀顏色（與貼圖色調一致；選魚預覽／色塊退回用） ===== */
#define FISH_COLOR_COUNT 5   /* 應與 GAME_FISH_COUNT 一致 */
static const Color FISH_COLORS[FISH_COLOR_COUNT] = {
    {  70, 130, 220, 255 },  /* 0 藍寶 */
    { 240, 140,  40, 255 },  /* 1 橘焰 */
    {  80, 190, 110, 255 },  /* 2 翠玉 */
    { 240, 130, 180, 255 },  /* 3 粉櫻 */
    { 220,  70,  70, 255 },  /* 4 紅龍 */
};

Color renderer_get_fish_color(int skinId)
{
    if (skinId < 0 || skinId >= FISH_COLOR_COUNT) skinId = 0;
    return FISH_COLORS[skinId];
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

/* 魚：貼圖 + 依 vx 翻轉 + 游動擺動；Boss 為深紅佔位色塊 */
static void draw_fish(const Entity *e)
{
    /* Boss：深紅色佔位色塊（等美術團隊貼圖） */
    if (e->isBoss) {
        DrawRectangle((int)e->x, (int)e->y, (int)e->width, (int)e->height,
                      (Color){ 130, 25, 25, 255 });
        DrawRectangleLines((int)e->x, (int)e->y, (int)e->width, (int)e->height,
                           (Color){ 60, 10, 10, 255 });
        return;
    }

    /* 貼圖索引：玩家魚用所選外觀（skinId），其他魚用槽位雜湊 */
    int idx;
    if (e->skinId >= 0 && e->skinId < FISH_COUNT) {
        idx = e->skinId;
    } else {
        idx = fish_texture_index(e);
    }

    if (texFish[idx].id == 0) {  /* 素材不足：退回色塊（用魚色） */
        Color c = renderer_get_fish_color(e->skinId >= 0 ? e->skinId
                                                         : idx % FISH_COLOR_COUNT);
        DrawRectangle((int)e->x, (int)e->y, (int)e->width, (int)e->height, c);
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
    /* 朝向翻轉：facing 已設定（≠0）時優先；否則退回 vx 符號（行為不變） */
    int dir = (e->facing != 0) ? e->facing : (e->vx < 0 ? -1 : 1);
    if (dir < 0) dst.width = -dst.width;  /* 朝左時水平翻轉 */

    /* 旋轉原點＝貼圖中心，擺動才不會偏移 */
    DrawTexturePro(texFish[idx], src, dst, (Vector2){ 32, 32 }, angle, WHITE);

    /* 玩家魚標記：頭頂上方的黃色向下三角形 */
    if (e->isPlayer) {
        DrawTriangle((Vector2){ cx, e->y - 22.0f },
                     (Vector2){ cx - 8.0f, e->y - 34.0f },
                     (Vector2){ cx + 8.0f, e->y - 34.0f },
                     (Color){ 255, 220, 80, 255 });
    }
}

/* 食物：依 foodType 繪製不同配色（feat/art v0.3）
 * 0＝一般（棕）、1＝金（金＋閃光）、2＝毒（暗紫）、3＝彩虹（循環色相） */
static void draw_food(const Entity *e)
{
    float cx = e->x + e->width / 2.0f;
    float cy = e->y + e->height / 2.0f;
    float t = (float)GetTime();

    switch (e->foodType) {
    case 1: { /* 金：金色圓形 + 白色閃光暈 */
        float pulse = 0.7f + 0.3f * sinf(t * 6.0f);
        DrawCircleV((Vector2){ cx, cy }, 6.0f, (Color){ 255, 215, 0, (unsigned char)(180 * pulse) });
        DrawCircleV((Vector2){ cx, cy }, 5.0f, (Color){ 255, 200, 0, 255 });
        DrawCircleV((Vector2){ cx - 1.5f, cy - 1.5f }, 1.5f, (Color){ 255, 255, 200, 255 });
        break;
    }
    case 2: { /* 毒：暗紫色 + 暗綠光暈 */
        float pulse = 0.6f + 0.4f * sinf(t * 4.0f);
        DrawCircleV((Vector2){ cx, cy }, 7.0f, (Color){ 40, 80, 40, (unsigned char)(100 * pulse) });
        DrawCircleV((Vector2){ cx, cy }, 5.0f, (Color){ 80, 30, 100, 255 });
        DrawCircleV((Vector2){ cx - 1.5f, cy - 1.5f }, 1.5f, (Color){ 160, 80, 180, 200 });
        break;
    }
    case 3: { /* 彩虹：色相循環閃色 */
        float hue = fmodf(t * 2.0f, 1.0f);
        Color rainbow = ColorFromHSV(hue * 360.0f, 0.9f, 1.0f);
        DrawCircleV((Vector2){ cx, cy }, 6.0f, (Color){ rainbow.r, rainbow.g, rainbow.b, 180 });
        DrawCircleV((Vector2){ cx, cy }, 5.0f, rainbow);
        DrawCircleV((Vector2){ cx - 1.5f, cy - 1.5f }, 1.5f, WHITE);
        break;
    }
    default: { /* 一般：棕褐色顆粒 */
        DrawCircleV((Vector2){ cx, cy }, 5.0f, (Color){ 140, 90, 40, 255 });
        DrawCircleV((Vector2){ cx - 1.5f, cy - 1.5f }, 1.5f, (Color){ 200, 150, 90, 255 });
        break;
    }
    }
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

/* ===== 飄字系統（feat/art v0.3）===== */
/* 上浮約 1 秒後淡出，供 +10／+50／−20／×N 等計分回饋使用 */

#define FLOAT_TEXT_MAX  32
#define FLOAT_TEXT_LIFE 1.0f   /* 存活秒數 */
#define FLOAT_TEXT_RISE 40.0f  /* 上浮距離（像素） */

typedef struct {
    char text[32];
    float x, y;
    float life;       /* 剩餘秒數，0 = 可用 */
    Color color;
    int   fontSize;
} FloatText;

static FloatText floatTexts[FLOAT_TEXT_MAX];

void renderer_spawn_float_text(const char *text, float x, float y, Color color, int fontSize)
{
    /* 找一個可用槽 */
    for (int i = 0; i < FLOAT_TEXT_MAX; i++) {
        if (floatTexts[i].life <= 0.0f) {
            FloatText *ft = &floatTexts[i];
            strncpy(ft->text, text, sizeof(ft->text) - 1);
            ft->text[sizeof(ft->text) - 1] = '\0';
            ft->x = x;
            ft->y = y;
            ft->life = FLOAT_TEXT_LIFE;
            ft->color = color;
            ft->fontSize = fontSize;
            return;
        }
    }
    /* 沒有空槽就忽略（不阻塞遊戲） */
}

void renderer_update_float_texts(float dt)
{
    for (int i = 0; i < FLOAT_TEXT_MAX; i++) {
        if (floatTexts[i].life > 0.0f) {
            floatTexts[i].life -= dt;
        }
    }
}

void renderer_draw_float_texts(void)
{
    for (int i = 0; i < FLOAT_TEXT_MAX; i++) {
        FloatText *ft = &floatTexts[i];
        if (ft->life <= 0.0f) continue;

        /* 進度 0→1（1 = 剛出生，0 = 消失） */
        float progress = ft->life / FLOAT_TEXT_LIFE;
        float yOffset = (1.0f - progress) * FLOAT_TEXT_RISE;  /* 上浮 */
        unsigned char alpha = (unsigned char)(progress * 255.0f); /* 淡出 */

        Color c = ft->color;
        c.a = alpha;

        if (uiFontReady) {
            DrawTextEx(uiFont, ft->text,
                       (Vector2){ ft->x, ft->y - yOffset },
                       (float)ft->fontSize, 1.0f, c);
        } else {
            DrawText(ft->text, (int)ft->x, (int)(ft->y - yOffset),
                     ft->fontSize, c);
        }
    }
}

/* ===== 泡泡粒子回饋（feat/art v0.3）===== */
/* 吃食物時產生少量泡泡上升淡出 */

#define BUBBLE_PARTICLE_MAX  64

typedef struct {
    float x, y;
    float vy;        /* 上升速度 */
    float size;
    float life;      /* 剩餘秒數，0 = 可用 */
    float maxLife;
} BubbleParticle;

static BubbleParticle bubbleParticles[BUBBLE_PARTICLE_MAX];

void renderer_spawn_bubbles(float x, float y, int count)
{
    for (int i = 0; i < count; i++) {
        /* 找可用槽 */
        for (int j = 0; j < BUBBLE_PARTICLE_MAX; j++) {
            if (bubbleParticles[j].life <= 0.0f) {
                BubbleParticle *bp = &bubbleParticles[j];
                bp->x = x + (float)(GetRandomValue(-8, 8));
                bp->y = y + (float)(GetRandomValue(-4, 4));
                bp->vy = -(float)GetRandomValue(30, 70);  /* 上升 */
                bp->size = (float)GetRandomValue(3, 7);
                bp->maxLife = (float)GetRandomValue(6, 12) / 10.0f;  /* 0.6~1.2 秒 */
                bp->life = bp->maxLife;
                break;
            }
        }
    }
}

void renderer_update_bubble_particles(float dt)
{
    for (int i = 0; i < BUBBLE_PARTICLE_MAX; i++) {
        BubbleParticle *bp = &bubbleParticles[i];
        if (bp->life <= 0.0f) continue;

        bp->life -= dt;
        bp->y += bp->vy * dt;
        bp->x += sinf(bp->y * 0.05f) * 0.5f;  /* 微微橫移 */
    }
}

void renderer_draw_bubble_particles(void)
{
    for (int i = 0; i < BUBBLE_PARTICLE_MAX; i++) {
        BubbleParticle *bp = &bubbleParticles[i];
        if (bp->life <= 0.0f) continue;

        float progress = bp->life / bp->maxLife;
        unsigned char alpha = (unsigned char)(progress * 180.0f);
        Color c = (Color){ 200, 230, 255, alpha };

        DrawCircleV((Vector2){ bp->x, bp->y }, bp->size, c);
        /* 高光 */
        DrawCircleV((Vector2){ bp->x - bp->size * 0.3f, bp->y - bp->size * 0.3f },
                    bp->size * 0.3f, (Color){ 255, 255, 255, (unsigned char)(alpha * 0.6f) });
    }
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