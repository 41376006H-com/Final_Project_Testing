/*
 * renderer.h - 繪圖抽象層（封裝 raylib）
 * 分支：feat/art（含像素風中文字型支援）
 *
 * 遊戲邏輯不直接呼叫 raylib，
 * 全部透過此層，方便之後替換素材或實作。
 *
 * 文字：使用像素風開源中文字型（Ark Pixel Font，OFL-1.1）以正確顯示
 *       中文 UI；字型檔缺失時自動退回 raylib 預設字型（僅含 ASCII）。
 */
#ifndef RENDERER_H
#define RENDERER_H

#include <stdbool.h>
#include "raylib.h"
#include "entity.h"

/* 初始化視窗與繪圖系統（含字型載入） */
void renderer_init(int width, int height, const char *title);

/* 一幀的開始與結束 */
void renderer_begin(void);
void renderer_end(void);

/* 繪製背景（水漸層、沙底、海藻、岩石、泡泡） */
void renderer_draw_background(void);

/* 繪製物件（Kenney Fish Pack 貼圖，素材缺失時退回色塊） */
void renderer_draw_entity(const Entity *e);

/*
 * 取得第 skinId 種魚的外觀顏色（0~4 對應五種 selectable 魚）。
 * 供選魚畫面預覽色塊使用，確保預覽色與實際魚色一致。
 * skinId 超出範圍時退回第 0 種。
 */
Color renderer_get_fish_color(int skinId);

/* 繪製文字（左上角定位） */
void renderer_draw_text(const char *text, int x, int y, int fontSize, int r, int g, int b);

/* 繪製置中文字（水平居中於螢幕，垂直以 y 為頂） */
void renderer_draw_text_centered(const char *text, int y, int fontSize, int r, int g, int b);

/* 關閉視窗與音訊裝置 */
void renderer_close(void);

#endif /* RENDERER_H */