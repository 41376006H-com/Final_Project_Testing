/*
 * renderer.c - 繪圖層實作（raylib 封裝）
 * 分支：feat/art
 *
 * TODO(feat/art)：
 *   - 載入 assets/sprites/ 的圖片取代佔位色塊
 *   - 加入背景圖、動畫
 */
#include "renderer.h"
#include "raylib.h"

void renderer_init(int width, int height, const char *title)
{
    InitWindow(width, height, title);
    InitAudioDevice();
    SetTargetFPS(60);
}

void renderer_begin(void)
{
    BeginDrawing();
}

void renderer_end(void)
{
    EndDrawing();
}

void renderer_draw_background(void)
{
    /* 水藍色背景（佔位） */
    ClearBackground((Color){ 40, 120, 200, 255 });
}

void renderer_draw_entity(const Entity *e)
{
    if (!e->active) return;

    /* TODO(feat/art)：換成 DrawTexturePro + sprite */
    Color color = GRAY;
    switch (e->type) {
    case ENTITY_FISH: color = ORANGE; break;  /* 魚 = 橘色 */
    case ENTITY_FOOD: color = YELLOW; break;  /* 食物 = 黃色 */
    }

    DrawRectangle((int)e->x, (int)e->y,
                  (int)e->width, (int)e->height, color);
}

void renderer_draw_text(const char *text, int x, int y, int fontSize, int r, int g, int b)
{
    DrawText(text, x, y, fontSize, (Color){ r, g, b, 255 });
}

void renderer_close(void)
{
    CloseAudioDevice();
    CloseWindow();
}
