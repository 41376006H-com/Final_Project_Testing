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

/* 繪製物件（小魚＝程序化卡通魚；Boss／背景＝Kenney 貼圖，素材缺失時退回色塊） */
void renderer_draw_entity(const Entity *e);

/*
 * 取得第 skinId 種魚的身體主色（0~4 對應五種 selectable 魚）。
 * 供需要魚色的 UI 使用，確保預覽色與實際魚色一致。
 * skinId 超出範圍時退回第 0 種。
 */
Color renderer_get_fish_color(int skinId);

/*
 * 選魚畫面預覽（feat/art 延伸更新）：以 (cx, cy) 為中心繪製與遊戲內相同的
 * 卡通小魚（程序化繪製），附游動擺動動畫；size＝繪製全長（像素）。
 * skinId 超出範圍時視為 0。
 */
void renderer_draw_fish_preview(int skinId, float cx, float cy, float size);

/*
 * 障礙物繪製（feat/art v0.4）：type 0＝岩石、1＝海草、2＝氣泡柱；
 * (x, y, w, h) 為 bounding box（尺寸依 SPRINT 第五節：岩石 60×60、
 * 海草 40×100、氣泡柱 30×80）。重用背景層既有 Kenney 素材，
 * 素材缺失時退回佔位色塊。feat/entities 的 ENTITY_OBSTACLE 合併後
 * 由 renderer_draw_entity() 呼叫。
 */
void renderer_draw_obstacle(int type, float x, float y, float w, float h);

/* 繪製文字（左上角定位） */
void renderer_draw_text(const char *text, int x, int y, int fontSize, int r, int g, int b);

/* 繪製置中文字（水平居中於螢幕，垂直以 y 為頂） */
void renderer_draw_text_centered(const char *text, int y, int fontSize, int r, int g, int b);

/* 繪製置中文字（水平居中於指定的 centerX，垂直以 y 為頂）
 * feat/art 延伸更新：供選魚畫面在每張卡片下方顯示魚名 */
void renderer_draw_text_centered_at(const char *text, int centerX, int y, int fontSize, int r, int g, int b);

/* ===== 飄字系統（feat/art v0.3）===== */
/* 在指定位置產生上浮淡出的文字，供計分回饋（+10、×N 等）使用 */
void renderer_spawn_float_text(const char *text, float x, float y, Color color, int fontSize);
void renderer_update_float_texts(float dt);
void renderer_draw_float_texts(void);

/* ===== 泡泡粒子回饋（feat/art v0.3）===== */
/* 吃食物時產生少量泡泡上升淡出 */
void renderer_spawn_bubbles(float x, float y, int count);
void renderer_update_bubble_particles(float dt);
void renderer_draw_bubble_particles(void);

/* 關閉視窗與音訊裝置 */
void renderer_close(void);

#endif /* RENDERER_H */