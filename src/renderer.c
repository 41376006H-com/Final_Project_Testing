/*
 * renderer.c - 繪圖層實作（raylib 封裝）
 * 分支：feat/art
 *
 * 背景／Boss 使用 Kenney「Fish Pack」2.0 與原創貼圖（CC0，見 assets/sprites/LICENSE.txt）：
 *   - 背景：水漸層 + 沙底圖塊 + 岩石／海藻裝飾 + 上升泡泡
 *   - 小魚：程序化繪製的可愛卡通魚（圓身、大眼、柔和粉彩配色；feat/art 延伸更新），
 *           依朝向翻轉、游動時身體擺動＋搖尾巴
 *   - Boss：原創 128×128 貼圖（boss_1~4）
 *   - 食物：小顆粒（圓形）
 * 背景／Boss 素材載入失敗時自動退回佔位色塊，確保遊戲仍可執行。
 */
#include "renderer.h"
#include "raylib.h"
#include "font_codepoints.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FISH_SKIN_COUNT 7  /* 魚外觀變體數：前 5 種＝可選魚、後 2 種＝野生魚限定 */
#define BUBBLE_COUNT  3
#define SEAWEED_COUNT 8
#define ROCK_COUNT    2
#define SAND_COUNT    4
#define BOSS_COUNT    4    /* Boss 貼圖（feat/art v0.4）：關卡 5/10/15/20 → boss_1~4 */
#define BG_BUBBLES    12   /* 背景上升泡泡數量 */
#define SAND_TILE     64   /* 沙塊尺寸（正方形） */

#define FONT_FILE     "assets/fonts/fusion-pixel-12px-proportional-zh_tw.otf"
#define FONT_BASE_SIZE 16  /* 字型基底尺寸（DrawTextEx 再依需求縮放） */

/* ===== 貼圖控制代碼（小魚已改程序化繪製，不再使用魚貼圖） ===== */
static Texture2D texBubble[BUBBLE_COUNT];
static Texture2D texSeaweed[SEAWEED_COUNT];
static Texture2D texRock[ROCK_COUNT];
static Texture2D texSand[SAND_COUNT];
static Texture2D texBoss[BOSS_COUNT];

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
/* Boss 貼圖（原創繪製，各 128×128、朝右、透明背景）：
 * boss_1＝鯊魚(藍青)、boss_2＝鮟鱇(深紫)、boss_3＝鯊魚(灰)、boss_4＝鮟鱇(藍灰) */
static const char *BOSS_FILES[BOSS_COUNT] = {
    "boss_1.png", "boss_2.png", "boss_3.png", "boss_4.png",
};

/* 註：舊版背景海藻／岩石貼圖位置（SEAWEED_X、ROCK_X）已移除，
 *     改由程序化海底造景取代；texSeaweed／texRock 貼圖仍保留給
 *     gameplay 障礙物（renderer_draw_obstacle）使用。 */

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

/* 魚外觀索引：以物件池槽位雜湊，同一條魚固定不變色 */
static int fish_skin_index(const Entity *e)
{
    return (int)(((uintptr_t)e / sizeof(Entity)) % FISH_SKIN_COUNT);
}

/* ===== 可愛卡通魚外觀（feat/art 延伸更新：程序化繪製，取代 Kenney 魚貼圖） =====
 * 每種魚皮含四種顏色：body（身）／belly（肚皮）／fin（鰭・尾）／accent（條紋／斑點）。
 * 一皮＝一種魚（draw_cute_fish 依索引變化體型與花紋，見該函式）：
 * 前 5 種對應可選魚（與 GAME_FISH_COUNT、FISH_NAMES 一致），
 * 後 2 種為野生魚限定加色（亮黃、薰衣草紫），增加水下魚群視覺變化。 */
#define FISH_COLOR_COUNT 5   /* 可選魚數量（應與 GAME_FISH_COUNT 一致） */
typedef struct {
    Color body;    /* 身體主色 */
    Color belly;   /* 肚皮淺色 */
    Color fin;     /* 鰭／尾／背鰭（略深於身體） */
    Color accent;  /* 斑點色（spots=true 時使用） */
    bool  spots;   /* 身上是否有圓斑點 */
} FishSkin;
/* 注意：Color 初始值必須寫滿四個值（含 alpha=255）；
 * 只寫三個會使 a 被零初始化為 0 → 全透明、圖形完全invisible */
static const FishSkin FISH_SKINS[FISH_SKIN_COUNT] = {
    { {  92, 152, 236, 255 }, { 180, 212, 250, 255 }, {  60, 112, 198, 255 }, { 255, 255, 255, 255 }, false }, /* 0 藍波波（標準圓身） */
    { { 245, 150,  60, 255 }, { 252, 205, 140, 255 }, { 210, 110,  35, 255 }, { 255, 255, 255, 255 }, false }, /* 1 圓橘（天使魚） */
    { {  90, 196, 120, 255 }, { 185, 232, 190, 255 }, {  58, 150,  88, 255 }, { 255, 255, 255, 255 }, false }, /* 2 翠玉（小丑魚直紋） */
    { { 243, 140, 185, 255 }, { 252, 200, 222, 255 }, { 214,  95, 145, 255 }, { 255, 255, 255, 255 }, false }, /* 3 粉圓（圓盤魚） */
    { { 228,  84,  84, 255 }, { 248, 170, 160, 255 }, { 185,  55,  60, 255 }, { 255, 255, 255, 255 }, false }, /* 4 紅龍（獅子魚） */
    { { 250, 205,  95, 255 }, { 253, 232, 160, 255 }, { 222, 165,  50, 255 }, { 255, 255, 255, 255 }, true  }, /* 5 亮黃（刺Tail魚，野生限定） */
    { { 175, 140, 235, 255 }, { 215, 198, 250, 255 }, { 135, 100, 200, 255 }, { 255, 255, 255, 255 }, false }, /* 6 薰衣草（孔雀魚，野生限定） */
};

Color renderer_get_fish_color(int skinId)
{
    if (skinId < 0 || skinId >= FISH_COLOR_COUNT) skinId = 0;
    return FISH_SKINS[skinId].body;
}

void renderer_init(int width, int height, const char *title)
{
    InitWindow(width, height, title);
    InitAudioDevice();
    SetTargetFPS(60);

    for (int i = 0; i < BUBBLE_COUNT; i++)  load_texture(BUBBLE_FILES[i], &texBubble[i]);
    for (int i = 0; i < SEAWEED_COUNT; i++) load_texture(SEAWEED_FILES[i], &texSeaweed[i]);
    for (int i = 0; i < ROCK_COUNT; i++)    load_texture(ROCK_FILES[i], &texRock[i]);
    for (int i = 0; i < SAND_COUNT; i++)    load_texture(SAND_FILES[i], &texSand[i]);
    for (int i = 0; i < BOSS_COUNT; i++)    load_texture(BOSS_FILES[i], &texBoss[i]);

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

/* ===== 程序化卡通海底造景（feat/art 延伸更新） =====
 * 以簡單幾何（圓頭線段、圓角矩形、橢圓）繪製海草、枝狀珊瑚、管狀珊瑚與岩石，
 * 風格對齊 draw_cute_fish() 卡通魚：圓潤、柔和粉彩、帶陰影與高光。
 * 全部自給自足，只使用 raylib 5.5 既有的 DrawLineEx／DrawCircle／DrawEllipse／
 * DrawRectangleRounded，不依賴後方定義的 Helper。 */

/* 前向宣告：mix_color 定義於本檔案後方（卡通魚區段），此處先行宣告供珊瑚使用 */
static Color mix_color(Color a, Color b, float t);

/* 圓頭線段：兩端補圓circle，讓枝幹接合處圓滑（卡通感） */
static void coral_stroke(Vector2 a, Vector2 b, float thick, Color col)
{
    DrawLineEx(a, b, thick, col);
    float r = thick * 0.5f;
    DrawCircle((int)a.x, (int)a.y, r, col);
    DrawCircle((int)b.x, (int)b.y, r, col);
}

/* 枝狀珊瑚（紅色系）：主幹向上、隨機左右分岔，深度越深枝條越細、色越亮。
 * x/baseY＝基部、h＝總高、t＝時間（用於輕微搖曳）、seed＝穩定亂數種子 */
static void draw_branch_coral(float x, float baseY, float h, float t, float seed,
                              Color base, Color tip)
{
    /* 由基部往上遞迴分岔；角度以「垂直向上」為 0，正負為左右傾斜 */
    /* 用 seed 決定分岔方向與抖動，確保每叢固定不變（不逐幀跳動） */
    float sway = sinf(t * 1.2f + seed * 3.0f) * 0.06f;  /* 極輕搖曳 */

    /* 內部遞迴：以列疊實作避免可變參數 */
    typedef struct { float x, y, ang, len, thick; int depth; } Branch;
    Branch stack[64];
    int sp = 0;
    stack[sp++] = (Branch){ x, baseY, sway, h * 0.42f, h * 0.10f, 4 };

    while (sp > 0) {
        Branch b = stack[--sp];
        float ex = b.x + sinf(b.ang) * b.len;
        float ey = b.y - cosf(b.ang) * b.len;
        /* 深度對應顏色：深＝base、淺＝tip（以深度比例混合） */
        float mixT = 1.0f - (float)b.depth / 4.0f;
        Color col = mix_color(base, tip, mixT);
        coral_stroke((Vector2){ b.x, b.y }, (Vector2){ ex, ey }, b.thick, col);

        if (b.depth <= 0 || b.len < 5.0f) continue;
        /* 分岔：左、右兩枝，角度抖動由 seed＋depth 雜湊決定（穩定） */
        float spread = 0.55f + ((seed * 7.0f + b.depth) - (int)(seed * 7.0f + b.depth)) * 0.2f;
        float d1 = b.ang - spread, d2 = b.ang + spread;
        stack[sp++] = (Branch){ ex, ey, d1, b.len * 0.72f, b.thick * 0.72f, b.depth - 1 };
        stack[sp++] = (Branch){ ex, ey, d2, b.len * 0.68f, b.thick * 0.66f, b.depth - 1 };
        if (sp > 60) sp = 60;  /* 緩衝 protection */
    }
    /* 頂端小圓珠（珊瑚蟲口）：點綴幾顆亮色圓點 */
    DrawCircle((int)(x + sinf(sway) * h * 0.42f), (int)(baseY - cosf(sway) * h * 0.42f),
               h * 0.05f, tip);
}

/* 海草葉片：擺動的水平偏移 lets it sway; 由粗到細的圓頭線段串接 */
static void draw_seaweed_blade(float x, float baseY, float h, float t, float phase, Color col)
{
    int segs = 7;
    Vector2 prev = { x, baseY };
    for (int i = 1; i <= segs; i++) {
        float f  = (float)i / (float)segs;
        float yy = baseY - h * f;
        /* 偏移：隨高度增大、並隨時間搖曳 */
        float xx = x + sinf(f * 2.4f + phase + t * 1.6f) * (h * 0.10f * f);
        float thick = (h * 0.12f) * (1.0f - f * 0.7f) + 2.0f;
        coral_stroke(prev, (Vector2){ xx, yy }, thick, col);
        prev = (Vector2){ xx, yy };
    }
}

/* 岩石：數個重疊橢圓＋高光，呈石堆感 */
static void draw_rock_pile(float x, float baseY, float w, Color base, Color light)
{
    /* 主石 */
    DrawEllipse((int)x, (int)(baseY - w * 0.30f), (int)(w * 0.5f), (int)(w * 0.34f), base);
    /* 左側小石 */
    DrawEllipse((int)(x - w * 0.42f), (int)(baseY - w * 0.18f),
                (int)(w * 0.30f), (int)(w * 0.22f), base);
    /* 右側小石 */
    DrawEllipse((int)(x + w * 0.44f), (int)(baseY - w * 0.16f),
                (int)(w * 0.26f), (int)(w * 0.18f), base);
    /* 高光（左上方受光） */
    DrawEllipse((int)(x - w * 0.12f), (int)(baseY - w * 0.40f),
                (int)(w * 0.20f), (int)(w * 0.12f), light);
}

/* 小型多彩珊瑚（粉／紫／黃）：矮圓扇＋表面圓點，點綴於大珊瑚旁 */
static void draw_small_coral(float x, float baseY, float h, Color body, Color dot)
{
    /* 扇形本體：略扁的橢圓 */
    DrawEllipse((int)x, (int)(baseY - h * 0.5f), (int)(h * 0.5f), (int)(h * 0.55f), body);
    /* 表面點綴：3~4 顆小圓點 */
    DrawCircle((int)(x - h * 0.18f), (int)(baseY - h * 0.55f), h * 0.10f, dot);
    DrawCircle((int)(x + h * 0.16f), (int)(baseY - h * 0.40f), h * 0.09f, dot);
    DrawCircle((int)(x + h * 0.02f), (int)(baseY - h * 0.70f), h * 0.08f, dot);
}

/* 原創菠蘿風小屋：僅借用「水果小屋」的generic概念，門窗配置、紋理與葉冠
 * 均為原創安排，刻意與既有動畫住家的具體表達不同，以降低版權風險。
 * x＝中心x、baseY＝沙面基線。風格對齊卡通魚：圓潤、柔和粉彩。 */
static void draw_pineapple_house(float x, float baseY)
{
    const float bw = 84.0f;               /* 果身寬 */
    const float bh = 104.0f;              /* 果身高 */
    float cx = x;
    float rx = bw * 0.5f, ry = bh * 0.5f;
    float cy = baseY - bh * 0.5f + 6.0f;  /* 果身中心：底部略沒入沙 */

    Color body   = { 242, 146, 74, 255 };   /* 暖橙果身 */
    Color bodySh = { 210, 112, 54, 255 };   /* 暗橙：紋理與底部陰影 */
    Color bodyHi = { 252, 196, 138, 255 };  /* 亮橙：高光 */
    Color leafA  = { 74, 168, 96, 255 };
    Color leafB  = { 52, 138, 80, 255 };
    Color doorD  = { 66, 116, 168, 255 };   /* 深藍：門框／舷窗環 */
    Color doorC  = { 100, 160, 210, 255 };  /* 藍：門板 */
    Color glass  = { 196, 228, 246, 255 };  /* 淺藍：玻璃 */

    /* --- 頂部葉冠：5 片錐形圓葉扇形散開（圓點由粗到細串成） --- */
    {
        float lx = cx, ly = baseY - bh + 12.0f;  /* 葉基略藏於果身頂端內 */
        static const float ang[5] = { -0.85f, -0.42f, 0.0f, 0.42f, 0.85f };
        static const float len[5] = { 34.0f, 48.0f, 56.0f, 48.0f, 34.0f };
        for (int i = 0; i < 5; i++) {
            Color lc = (i % 2 == 0) ? leafA : leafB;
            float dx = sinf(ang[i]), dy = -cosf(ang[i]);  /* 向上為 0，正負左右傾 */
            int steps = 7;
            for (int s = 0; s <= steps; s++) {
                float f = (float)s / (float)steps;
                float r = 6.5f * (1.0f - f) + 1.5f;  /* 由粗到細 */
                DrawCircle((int)(lx + dx * len[i] * f),
                           (int)(ly + dy * len[i] * f - sinf(f * 3.14159f) * 4.0f),
                           (int)r, lc);
            }
        }
    }

    /* --- 果身：先畫暗色陰影橢圓再蓋亮色，底緣露出一圈深色 --- */
    DrawEllipse((int)cx, (int)(cy + 6.0f), (int)rx, (int)ry, bodySh);
    DrawEllipse((int)cx, (int)cy, (int)rx, (int)ry, body);

    /* --- 菱格紋理：交錯點陣上的小×-mark，限於果身內部 --- */
    for (int row = -3; row <= 3; row++) {
        float off = (row & 1) ? 9.0f : 0.0f;  /* 奇偶行交錯成菱格排列 */
        for (int col = -2; col <= 2; col++) {
            float px = cx + col * 18.0f + off - 4.5f;
            float py = cy + row * 15.0f;
            float nx = (px - cx) / rx, ny = (py - cy) / ry;
            if (nx * nx + ny * ny <= 0.68f) {
                float d = 4.5f;
                DrawLineEx((Vector2){ px - d, py - d }, (Vector2){ px + d, py + d }, 2.5f, bodySh);
                DrawLineEx((Vector2){ px - d, py + d }, (Vector2){ px + d, py - d }, 2.5f, bodySh);
            }
        }
    }

    /* --- 左上高光：小直橢圓模擬光澤 --- */
    DrawEllipse((int)(cx - rx * 0.45f), (int)(cy - ry * 0.40f), 7, 12, bodyHi);

    /* --- 側面圓舷窗（僅一個，位於果身左上） --- */
    {
        float wx = cx - 20.0f, wy = cy - 16.0f;
        DrawCircle((int)wx, (int)wy, 9, doorD);
        DrawCircle((int)wx, (int)wy, 6, glass);
        DrawCircle((int)(wx - 2), (int)(wy - 2), 2, WHITE);  /* 玻璃小反光 */
    }

    /* --- 門：圓角拱門板＋門上小圓窗＋門把 --- */
    {
        float dw = 26.0f, dh = 40.0f;
        float dx = cx - dw * 0.5f, dy = baseY - dh + 4.0f;  /* 底部略沒入沙 */
        DrawRectangleRounded((Rectangle){ dx - 2.5f, dy - 2.5f, dw + 5.0f, dh + 5.0f },
                             0.42f, 14, doorD);
        DrawRectangleRounded((Rectangle){ dx, dy, dw, dh }, 0.40f, 14, doorC);
        DrawCircle((int)cx, (int)(dy + 11.0f), 5.5f, doorD);   /* 門上小圓窗 */
        DrawCircle((int)cx, (int)(dy + 11.0f), 3.5f, glass);
        DrawCircle((int)(cx + 8.0f), (int)(dy + 26.0f), 2.5f,  /* 門把 */
                   (Color){ 250, 210, 90, 255 });
    }

    /* --- 門腳兩側小花：4 瓣小圓花點綴 --- */
    for (int side = -1; side <= 1; side += 2) {
        float fx = cx + side * 26.0f, fy = baseY - 3.0f;
        for (int p = 0; p < 4; p++) {
            float pa = (float)p * 1.5708f + 0.7854f;
            DrawCircle((int)(fx + cosf(pa) * 3.5f), (int)(fy + sinf(pa) * 3.5f), 3.2f,
                       (Color){ 236, 120, 160, 255 });
        }
        DrawCircle((int)fx, (int)fy, 2.4f, (Color){ 250, 210, 90, 255 });
    }
}

/* 組合海底造景：左側紅枝珊瑚＋小珊瑚、中側石堆＋菠蘿小屋、
 * 右側綠海草叢。baseY＝沙面（呼叫端傳入），t＝時間。 */
static void draw_seabed_decor(float width, float baseY, float t)
{
    (void)width;
    float sandH = 50.0f;  /* 裝飾基線略高於沙面，讓底部沒入沙中 */

    /* --- 左側：紅色枝狀珊瑚（兩叢，高低錯落）＋ 粉／紫小珊瑚 --- */
    draw_branch_coral(55.0f,  baseY, 150.0f, t, 0.37f,
                      (Color){ 178, 52, 60, 255 }, (Color){ 235, 110, 110, 255 });
    draw_branch_coral(120.0f, baseY, 100.0f, t, 0.71f,
                      (Color){ 160, 46, 70, 255 }, (Color){ 220, 96, 120, 255 });
    draw_small_coral(185.0f, baseY, 46.0f,
                     (Color){ 236, 120, 160, 255 }, (Color){ 255, 200, 220, 255 });
    draw_small_coral(150.0f, baseY, 34.0f,
                     (Color){ 150, 110, 210, 255 }, (Color){ 210, 180, 250, 255 });

    /* --- 中側：岩石堆（原橙色管狀珊瑚已移除） --- */
    draw_rock_pile(300.0f, baseY, 120.0f,
                   (Color){ 96, 88, 84, 255 }, (Color){ 150, 140, 130, 255 });
    draw_small_coral(470.0f, baseY, 30.0f,
                     (Color){ 250, 210, 90, 255 }, (Color){ 255, 245, 200, 255 });

    /* --- 中右側：原創菠蘿風小屋（海草叢左邊） --- */
    draw_pineapple_house(550.0f, baseY);

    /* --- 右側：綠色海草叢（5 葉，高低深淺不一）＋ 小紫珊瑚 --- */
    {
        Color gA = { 56, 150, 86, 255 };
        Color gB = { 84, 180, 104, 255 };
        Color gC = { 40, 120, 70, 255 };
        draw_seaweed_blade(640.0f, baseY, 170.0f, t, 0.0f, gA);
        draw_seaweed_blade(675.0f, baseY, 130.0f, t, 1.3f, gB);
        draw_seaweed_blade(705.0f, baseY, 190.0f, t, 2.6f, gC);
        draw_seaweed_blade(735.0f, baseY, 150.0f, t, 3.9f, gA);
        draw_seaweed_blade(765.0f, baseY, 110.0f, t, 5.2f, gB);
    }
    draw_small_coral(610.0f, baseY, 32.0f,
                     (Color){ 160, 110, 200, 255 }, (Color){ 215, 180, 250, 255 });

    /* --- 最上層：灰色岩石堆（壓在珊瑚／海草前面，基線再下沉沒入沙中） --- */
    draw_rock_pile(180.0f, baseY + 12.0f, 60.0f,
                   (Color){ 96, 88, 84, 255 }, (Color){ 150, 140, 130, 255 });
    draw_rock_pile(620.0f, baseY + 12.0f, 60.0f,
                   (Color){ 96, 88, 84, 255 }, (Color){ 150, 140, 130, 255 });

    (void)sandH;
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

    /* 程序化卡通海底造景：海草＋多色珊瑚＋岩石（基線略沒入沙面） */
    draw_seabed_decor((float)width, (float)(height - SAND_TILE + 6.0f), GetTime());

    /* 岩石：改由程序化 draw_rock_pile() 於 draw_seabed_decor() 繪製
     * （舊背景岩石貼圖迴圈已移除；texRock 僅保留給 gameplay 障礙物） */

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

/* ===== 可愛卡通魚：程序化繪製（feat/art 延伸更新，取代 Kenney 魚貼圖） =====
 * 風格：圓潤身體＋大眼＋柔和粉彩＋小鰭尾（參考可愛卡通魚插畫）。
 * 所有幾何以 size（繪製全長像素）等比縮放；魚預設朝右，
 * angle＝身體擺動旋轉（徑向，繞中心）、phase＝動畫相位（每隻魚不同步）。 */

/* 將偏移 (dx, dy) 繞 (ox, oy) 旋轉 ang 徑度後，傳回螢幕座標 */
static Vector2 rot_point(float ox, float oy, float ang, float dx, float dy)
{
    float ca = cosf(ang), sa = sinf(ang);
    return (Vector2){ ox + dx * ca - dy * sa, oy + dx * sa + dy * ca };
}

/* 繞向自動修正的 DrawTriangle：實證（Intel UHD／OpenGL 3.3）此環境預設
 * 啟用背面剔除，只有「視覺逆時針」（叉積 ≤ 0）的三角形會繪製；水平鏡射
 * （朝左）會翻轉繞向，故不寫死頂點順序，改為計算叉積、必要時交換 b/c */
static void draw_tri_fixed(Vector2 a, Vector2 b, Vector2 c, Color col)
{
    float cross = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
    if (cross > 0.0f) { Vector2 t = b; b = c; c = t; }
    DrawTriangle(a, b, c, col);
}

/* 旋轉橢圓填充（raylib 5.5 無 DrawEllipsePro，以三角扇自行實作）：
 * (cx, cy)＝中心、rx/ry＝水平/垂直半徑、ang＝旋轉角（徑度） */
static void draw_ellipse_rot(float cx, float cy, float rx, float ry,
                             float ang, Color c)
{
    const int seg = 24;
    Vector2 prev = rot_point(cx, cy, ang, rx, 0.0f);
    for (int i = 1; i <= seg; i++) {
        float a = 2.0f * PI * (float)i / (float)seg;
        Vector2 cur = rot_point(cx, cy, ang, rx * cosf(a), ry * sinf(a));
        draw_tri_fixed((Vector2){ cx, cy }, cur, prev, c);
        prev = cur;
    }
}

/* 顏色線性混合：t=0 全 a、t=1 全 b（raylib 無 Blend()，自實作；
 * 用於花紋：如獅子魚深色橫帶＝body 混黑） */
static Color mix_color(Color a, Color b, float t)
{
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    Color r;
    r.r = (unsigned char)(a.r + (b.r - a.r) * t + 0.5f);
    r.g = (unsigned char)(a.g + (b.g - a.g) * t + 0.5f);
    r.b = (unsigned char)(a.b + (b.b - a.b) * t + 0.5f);
    r.a = 255;
    return r;
}

/* 繪製一隻卡通魚：(cx, cy)＝身體中心、dir＝朝向（1 右／-1 左）、skin＝FISH_SKINS 索引。
 * 朝左的實作＝把朝右的幾何水平鏡射：偏移 dx×(-1)、旋轉角×(-1)
 * （因 M·R(θ)＝R(-θ)·M，M 為水平鏡射矩陣）。
 * 一皮＝一種魚（同一卡通風格、不同魚種體型與花紋）：
 * 0 藍波波＝標準圓身、1 圓橘＝天使魚（高身＋燕尾）、2 翠玉＝小丑魚（白直紋）、
 * 3 粉圓＝圓盤魚（高圓身＋大扇尾）、4 紅龍＝獅子魚（長身＋橫帶＋背棘＋底鬚）、
 * 5 亮黃＝刺Tail魚（圓身＋扇尾）、6 薰衣草＝孔雀魚（小身＋大扇尾＋彩斑）。 */
static void draw_cute_fish(float cx, float cy, float size,
                           float angle, int dir, float phase, int skin)
{
    const FishSkin *s = &FISH_SKINS[skin % FISH_SKIN_COUNT];
    int idx = skin % FISH_SKIN_COUNT;

    /* 魚種體型：一般魚皆為扁長型（rx > ry）；圓盤魚例外（高圓身） */
    float rx = size * 0.38f;   /* 身體水平半徑 */
    float ry = size * 0.27f;   /* 身體垂直半徑 */
    switch (idx) {
    case 1:  rx = size * 0.33f; ry = size * 0.31f; break;  /* 天使魚：高身 */
    case 2:  rx = size * 0.41f; ry = size * 0.24f; break;  /* 小丑魚：扁長身 */
    case 3:  rx = size * 0.33f; ry = size * 0.33f; break;  /* 圓盤魚：高圓身 */
    case 4:  rx = size * 0.43f; ry = size * 0.23f; break;  /* 獅子魚：長形身 */
    case 5:  rx = size * 0.37f; ry = size * 0.30f; break;  /* 刺Tail魚：圓身 */
    case 6:  rx = size * 0.31f; ry = size * 0.24f; break;  /* 孔雀魚：小身 */
    default: break;
    }

    float t  = (float)GetTime();
    float m  = (dir < 0) ? -1.0f : 1.0f;  /* 水平鏡射係數 */

    /* 身體局部偏移 → 螢幕座標（繞中心旋轉；朝左時一併鏡射） */
#define FP(dx, dy) rot_point(cx, cy, angle * m, (dx) * m, (dy))

    /* 尾：自尾柄向後展開的三角，繞尾柄擺動（搖尾巴）。
     * 長度／展開以「身體自身的 rx、ry」為基準（尾長約 0.8～1.15 倍體長半徑、
     * 展開約 0.68～0.95 倍身體半徑），確保尾巴與身體比例協調、不致過大。
     * 圓盤魚／孔雀魚＝扇尾（稍大）；天使魚＝燕尾（中央分岔） */
    float wag = sinf(t * 7.0f + phase) * 0.25f;
    float tailLen, tailSpread;
    switch (idx) {
    case 1:  tailLen = rx * 1.15f; tailSpread = ry * 0.75f; break;  /* 天使魚：燕尾 */
    case 2:  tailLen = rx * 0.80f; tailSpread = ry * 0.68f; break;  /* 小丑魚：扁身小尾 */
    case 3:  tailLen = rx * 1.15f; tailSpread = ry * 0.95f; break;  /* 圓盤魚：扇尾 */
    case 4:  tailLen = rx * 0.80f; tailSpread = ry * 0.70f; break;  /* 獅子魚 */
    case 6:  tailLen = rx * 1.10f; tailSpread = ry * 0.95f; break;  /* 孔雀魚：扇尾 */
    default: tailLen = rx * 0.90f; tailSpread = ry * 0.75f; break;  /* 標準圓身／刺Tail魚 */
    }
    Vector2 tailBase = FP(-rx * 0.62f, 0.0f);
    if (idx == 1) {
        /* 天使魚燕尾：兩片三角形，尾緣中央向內凹 */
        Vector2 mid = rot_point(tailBase.x, tailBase.y, (angle + wag) * m,
                                -tailLen * 0.45f * m, 0.0f);
        Vector2 top = rot_point(tailBase.x, tailBase.y, (angle + wag) * m,
                                -tailLen * m, -tailSpread * 1.15f);
        Vector2 bot = rot_point(tailBase.x, tailBase.y, (angle + wag) * m,
                                -tailLen * m,  tailSpread * 1.15f);
        draw_tri_fixed(tailBase, top, mid, s->fin);
        draw_tri_fixed(tailBase, mid, bot, s->fin);
    } else {
        Vector2 tailTop = rot_point(tailBase.x, tailBase.y, (angle + wag) * m,
                                    -tailLen * m, -tailSpread);
        Vector2 tailBot = rot_point(tailBase.x, tailBase.y, (angle + wag) * m,
                                    -tailLen * m,  tailSpread);
        draw_tri_fixed(tailBase, tailTop, tailBot, s->fin);
    }

    /* 背鰭：頭頂後方小三角（先畫，被身體蓋住根部）。
     * 天使魚＝中高背鰭；圓盤魚＝矮寬背鰭；刺Tail魚＝高背鰭；獅子魚＝背棘 */
    if (idx == 1) {
        draw_tri_fixed(FP(rx * 0.15f, -ry * 0.75f),
                       FP(-rx * 0.40f, -ry * 0.75f),
                       FP(-rx * 0.12f, -ry * 1.50f), s->fin);
    } else if (idx == 3) {
        draw_tri_fixed(FP(rx * 0.20f, -ry * 0.85f),
                       FP(-rx * 0.45f, -ry * 0.85f),
                       FP(-rx * 0.10f, -ry * 1.35f), s->fin);
    } else if (idx == 5) {
        draw_tri_fixed(FP(rx * 0.15f, -ry * 0.80f),
                       FP(-rx * 0.40f, -ry * 0.80f),
                       FP(-rx * 0.05f, -ry * 1.90f), s->fin);
    } else if (idx == 4) {
        /* 獅子魚：三根背棘（細長三角） */
        for (int i = 0; i < 3; i++) {
            float bx = rx * (0.15f - 0.22f * i);
            draw_tri_fixed(FP(bx, -ry * 0.75f),
                           FP(bx - rx * 0.16f, -ry * 0.75f),
                           FP(bx - rx * 0.06f, -ry * 1.75f), s->fin);
        }
    } else {
        draw_tri_fixed(FP(rx * 0.08f, -ry * 0.80f),
                       FP(-rx * 0.32f, -ry * 1.45f),
                       FP(-rx * 0.38f, -ry * 0.70f),
                       s->fin);
    }

    /* 身體：圓潤橢圓 */
    draw_ellipse_rot(cx, cy, rx, ry, angle * m, s->body);

    /* 肚皮：下半部淺色橢圓（完全包在身體內） */
    Vector2 bellyC = FP(rx * 0.06f, ry * 0.30f);
    draw_ellipse_rot(bellyC.x, bellyC.y, rx * 0.72f, ry * 0.60f,
                     angle * m, s->belly);

    /* 花紋（依魚種；同一卡通風格下的魚種辨識特徵） */
    if (idx == 2) {
        /* 小丑魚：三道白色直紋（小丑魚特徵） */
        for (int i = -1; i <= 1; i++) {
            Vector2 sp = FP(rx * 0.38f * i, 0.0f);
            draw_ellipse_rot(sp.x, sp.y, size * 0.050f, ry * 0.85f,
                             angle * m, WHITE);
        }
    } else if (idx == 4) {
        /* 獅子魚：深色橫帶紋（三條） */
        for (int i = 0; i < 3; i++) {
            Vector2 sp = FP(rx * (-0.30f + 0.30f * i), 0.0f);
            draw_ellipse_rot(sp.x, sp.y, size * 0.040f, ry * 0.80f,
                             angle * m, mix_color(s->body, BLACK, 0.30f));
        }
    } else if (idx == 6) {
        /* 孔雀魚：身側彩色斑點（三色交替） */
        Color spots[3] = { s->accent, s->belly, s->fin };
        for (int i = 0; i < 3; i++) {
            DrawCircleV(FP(rx * (-0.30f + 0.32f * i),
                           ry * (-0.20f + 0.30f * (i % 2))),
                        size * 0.050f, spots[i]);
        }
    } else if (idx == 0) {
        /* 藍波波：背部兩顆圓斑（標準圓身魚的簡單花紋） */
        DrawCircleV(FP(-rx * 0.15f, -ry * 0.35f), size * 0.045f,
                    mix_color(s->body, WHITE, 0.55f));
        DrawCircleV(FP(-rx * 0.42f, -ry * 0.05f), size * 0.040f,
                    mix_color(s->body, WHITE, 0.55f));
    } else if (s->spots) {
        /* 刺Tail魚（idx 5）：背部三顆小圓斑 */
        DrawCircleV(FP(-rx * 0.22f, -ry * 0.38f), size * 0.045f, s->accent);
        DrawCircleV(FP(-rx * 0.02f, -ry * 0.52f), size * 0.038f, s->accent);
        DrawCircleV(FP(-rx * 0.40f, -ry * 0.08f), size * 0.040f, s->accent);
    }

    /* 胸鰭：身體側下方小橢圓，輕輕拍動（角度擺動）。
     * 孔雀魚＝較大胸鰭；獅子魚無側邊胸鰭（保持流線造型） */
    if (idx != 4) {
        float finFlap = sinf(t * 7.0f + phase + 1.0f) * 0.35f;
        float pecRx = size * 0.105f, pecRy = size * 0.065f;
        if (idx == 6) { pecRx *= 1.4f; pecRy *= 1.2f; }   /* 孔雀魚 */
        Vector2 finC = FP(rx * 0.02f, ry * 0.34f);
        draw_ellipse_rot(finC.x, finC.y, pecRx, pecRy,
                         (angle + 0.6f + finFlap) * m, s->fin);
    }

    /* 底鬚（獅子魚特有）：下巴垂下兩條細線 */
    if (idx == 4) {
        for (int i = -1; i <= 1; i += 2) {
            DrawLineEx(FP(rx * 0.55f, ry * 0.45f),
                       FP(rx * (0.55f + i * 0.10f), ry * 1.15f),
                       size * 0.025f, s->fin);
        }
    }

    /* 大眼睛：眼白＋瞳孔＋高光（卡通風關鍵） */
    Vector2 eyeC  = FP(rx * 0.52f, -ry * 0.28f);
    Vector2 pupil = FP(rx * 0.58f, -ry * 0.22f);
    DrawCircleV(eyeC, size * 0.115f, WHITE);
    DrawCircleV(pupil, size * 0.062f, (Color){ 40, 40, 55, 255 });
    DrawCircleV(FP(rx * 0.50f, -ry * 0.38f), size * 0.026f, WHITE);

    /* 微笑：兩段短線組成的弧（不用貼圖也能畫出曲線感） */
    Color mouthC = (Color){ 60, 50, 55, 255 };
    DrawLineEx(FP(rx * 0.76f, ry * 0.04f), FP(rx * 0.83f, ry * 0.13f), 2.0f, mouthC);
    DrawLineEx(FP(rx * 0.83f, ry * 0.13f), FP(rx * 0.90f, ry * 0.03f), 2.0f, mouthC);

    /* 腮紅：半透明粉紅小圓（可愛感） */
    DrawCircleV(FP(rx * 0.60f, ry * 0.20f), size * 0.050f,
                (Color){ 255, 140, 150, 110 });

#undef FP
}

/* 魚：程序化卡通繪製（小魚）＋ Boss 專用貼圖；
 * Boss：skinId 存 Boss 編號（由 spawn_boss 設定），貼圖缺失時退回深紅佔位色塊 */
static void draw_fish(const Entity *e)
{
    /* Boss：專用貼圖（feat/art v0.4）。skinId＝Boss 編號：
     * 關卡 5→boss_1、10→boss_2、15→boss_3、20→boss_4（由 main.c spawn_boss 設定） */
    if (e->isBoss) {
        int bidx = e->skinId;
        if (bidx >= 0 && bidx < BOSS_COUNT && texBoss[bidx].id != 0) {
            float cx = e->x + e->width / 2.0f;
            float cy = e->y + e->height / 2.0f;
            /* 體型 ×2：一般魚繪製 56px → Boss 約 112px（碰撞盒 80×40；
             * 繪製略大於碰撞盒，與一般魚相同慣例） */
            float size = 112.0f;
            /* 游動擺動：Boss 大而笨重，擺動較慢、幅度較小 */
            float angle = sinf(GetTime() * 3.0f + (float)bidx * 2.3f) * 4.0f * DEG2RAD;
            Rectangle src = { 0, 0, 128, 128 };
            /* DrawTexturePro 語義（raylib 5.5 原始碼）：origin 點被放置在 (dst.x, dst.y)，
             * 且 origin 不隨 dest/source 比例縮放 → dst={cx,cy}＋origin={size/2,size/2}
             * 才能把貼圖中心置於 (cx,cy)，旋轉軸也落在視覺中心 */
            Rectangle dst = { cx, cy, size, size };
            /* 朝向翻轉：facing 已設定（≠0）時優先；否則退回 vx 符號。
             * 注意：負 dest.width 不會翻轉（raylib 會正規化為正值），只有負 source.width 會 */
            int dir = (e->facing != 0) ? e->facing : (e->vx < 0 ? -1 : 1);
            if (dir < 0) src.width = -src.width;  /* 朝左時水平翻轉 */
            DrawTexturePro(texBoss[bidx], src, dst, (Vector2){ size / 2.0f, size / 2.0f }, angle, WHITE);
            return;
        }
        /* 貼圖缺失退回：深紅佔位色塊 */
        DrawRectangle((int)e->x, (int)e->y, (int)e->width, (int)e->height,
                      (Color){ 130, 25, 25, 255 });
        DrawRectangleLines((int)e->x, (int)e->y, (int)e->width, (int)e->height,
                           (Color){ 60, 10, 10, 255 });
        return;
    }

    /* 外觀索引：玩家魚用所選魚皮（skinId 0~4），
     * 野生魚用槽位雜湊挑 7 種魚皮變體（同一條魚固定不變色） */
    int idx;
    if (e->skinId >= 0 && e->skinId < FISH_COLOR_COUNT) {
        idx = e->skinId;
    } else {
        idx = fish_skin_index(e);
    }

    float cx = e->x + e->width / 2.0f;
    float cy = e->y + e->height / 2.0f;
    /* 體型 56→66（×1.18）：卡通風圓潤飽滿，略大於舊貼圖、更大於碰撞盒 40×20 */
    float size = 66.0f;

    /* 游動動畫：繞中心輕微擺動，相位由魚皮＋槽位決定（每條魚不同步） */
    float phase = (float)(idx * 1.7f + ((uintptr_t)e / sizeof(Entity)) % 13);
    float angle = sinf(GetTime() * 5.0f + phase) * 5.0f * DEG2RAD;

    /* 朝向：facing 已設定（≠0）時優先；否則退回 vx 符號。
     * 翻轉由 draw_cute_fish 內部鏡射幾何達成（見該函式註解） */
    int dir = (e->facing != 0) ? e->facing : (e->vx < 0 ? -1 : 1);
    draw_cute_fish(cx, cy, size, angle, dir, phase, idx);

    /* 玩家魚標記：頭頂上方的黃色向下三角形 */
    if (e->isPlayer) {
        draw_tri_fixed((Vector2){ cx, e->y - 22.0f },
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

/*
 * 選魚畫面預覽（feat/art 延伸更新）：繪製與遊戲內相同的小魚（程序化卡通魚）。
 * (cx, cy)＝預覽中心、size＝繪製全長；擺動相位依 skinId 而異，
 * 五張預覽卡不同步。skinId 超出範圍時視為 0。
 */
void renderer_draw_fish_preview(int skinId, float cx, float cy, float size)
{
    if (skinId < 0 || skinId >= FISH_COLOR_COUNT) skinId = 0;

    /* 游動擺動：繞中心輕微旋轉，相位每隻魚不同（預覽恆朝右） */
    float phase = (float)skinId * 1.3f;
    float angle = sinf(GetTime() * 4.0f + phase) * 6.0f * DEG2RAD;
    draw_cute_fish(cx, cy, size, angle, 1, phase, skinId);
}

/*
 * 障礙物繪製（feat/art v0.4）：type 0＝岩石、1＝海草、2＝氣泡柱；
 * (x, y, w, h) 為障礙物 bounding box，尺寸依 SPRINT 第五節表格：
 * 岩石 60×60、海草 40×100、氣泡柱 30×80。
 * 重用背景層既有 Kenney 素材；貼圖選擇以位置雜湊（同一障礙物外觀固定）。
 * 注意：ENTITY_OBSTACLE 型別由 feat/entities 提供；該分支合併後由
 * renderer_draw_entity() 接 ENTITY_OBSTACLE 呼叫本函式（見 docs/SPRINT_v0.4.md）。
 * 素材缺失時退回佔位色塊（灰＝岩石、綠＝海草、淡藍＝氣泡柱）。
 */
void renderer_draw_obstacle(int type, float x, float y, float w, float h)
{
    Rectangle src = { 0, 0, 64, 64 };
    int pick = (int)(x * 7.0f + y * 13.0f);  /* 位置雜湊：外觀固定不閃爍 */

    switch (type) {
    case 0: { /* 岩石：直接繪製於 bounding box */
        int i = (pick % ROCK_COUNT + ROCK_COUNT) % ROCK_COUNT;
        if (texRock[i].id == 0) {
            DrawRectangle((int)x, (int)y, (int)w, (int)h, (Color){ 120, 120, 125, 255 });
            return;
        }
        Rectangle dst = { x, y, w, h };
        DrawTexturePro(texRock[i], src, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
        break;
    }
    case 1: { /* 海草：以底部為軸心搖曳 */
        int i = (pick % SEAWEED_COUNT + SEAWEED_COUNT) % SEAWEED_COUNT;
        if (texSeaweed[i].id == 0) {
            DrawRectangle((int)x, (int)y, (int)w, (int)h, (Color){ 60, 150, 80, 255 });
            return;
        }
        /* 以底部中心為軸搖曳：origin 被放置在 (dst.x, dst.y) 且不隨比例縮放 →
         * dst={x+w/2, y+h}（底部中心）、origin={w/2, h}（視覺底部中心） */
        float angle = sinf(GetTime() * 1.5f + x * 0.02f) * 5.0f * DEG2RAD;
        Rectangle dst = { x + w / 2.0f, y + h, w, h };
        DrawTexturePro(texSeaweed[i], src, dst, (Vector2){ w / 2.0f, h }, angle, WHITE);
        break;
    }
    case 2: { /* 氣泡柱：上下兩段泡泡貼圖堆疊 */
        int i = (pick % BUBBLE_COUNT + BUBBLE_COUNT) % BUBBLE_COUNT;
        if (texBubble[i].id == 0) {
            DrawRectangle((int)x, (int)y, (int)w, (int)h, (Color){ 160, 210, 240, 180 });
            return;
        }
        Rectangle dstBot = { x, y + h / 2.0f, w, h / 2.0f };
        Rectangle dstTop = { x, y, w, h / 2.0f };
        DrawTexturePro(texBubble[i], src, dstBot, (Vector2){ 0, 0 }, 0.0f, WHITE);
        DrawTexturePro(texBubble[i], src, dstTop, (Vector2){ 0, 0 }, 0.0f, WHITE);
        break;
    }
    default: break;  /* 未知型別：不繪製 */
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

void renderer_draw_text_centered_at(const char *text, int centerX, int y, int fontSize, int r, int g, int b)
{
    int textWidth;

    if (uiFontReady) {
        Vector2 spacing = { 1.0f, 1.0f };
        textWidth = (int)MeasureTextEx(uiFont, text, (float)fontSize, spacing.x).x;
    } else {
        textWidth = MeasureText(text, fontSize);
    }

    int x = centerX - textWidth / 2;
    renderer_draw_text(text, x, y, fontSize, r, g, b);
}

void renderer_draw_text_centered(const char *text, int y, int fontSize, int r, int g, int b)
{
    renderer_draw_text_centered_at(text, GetScreenWidth() / 2, y, fontSize, r, g, b);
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
    for (int i = 0; i < BUBBLE_COUNT; i++)  if (texBubble[i].id)  UnloadTexture(texBubble[i]);
    for (int i = 0; i < SEAWEED_COUNT; i++) if (texSeaweed[i].id) UnloadTexture(texSeaweed[i]);
    for (int i = 0; i < ROCK_COUNT; i++)    if (texRock[i].id)    UnloadTexture(texRock[i]);
    for (int i = 0; i < SAND_COUNT; i++)    if (texSand[i].id)    UnloadTexture(texSand[i]);
    for (int i = 0; i < BOSS_COUNT; i++)    if (texBoss[i].id)    UnloadTexture(texBoss[i]);

    if (uiFontReady) UnloadFont(uiFont);

    CloseAudioDevice();
    CloseWindow();
}