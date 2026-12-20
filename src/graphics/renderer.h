#ifndef PS2TEST_RENDERER_H
#define PS2TEST_RENDERER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Initialize PS2 graphics (draw/graph). Returns 0 on success, <0 on error. */
int renderer_init(int width, int height, int psm, int zsm, int vmode);
/* Default NTSC 640x448 initialization. */
int renderer_init_default(void);

void renderer_begin_frame(void);
void renderer_end_frame(void);
void renderer_clear(uint32_t rgba32);

void renderer_draw_line(int x1, int y1, int x2, int y2, uint32_t rgba32);
void renderer_draw_rect(int x, int y, int w, int h, uint32_t rgba32);
void renderer_fill_rect(int x, int y, int w, int h, uint32_t rgba32);
void renderer_draw_circle(int cx, int cy, int r, uint32_t rgba32);
void renderer_fill_circle(int cx, int cy, int r, uint32_t rgba32);

/* 8x8 embedded bitmap font. UTF-8 decoder supports Cyrillic and Latin accents. */
void renderer_draw_text_utf8(int x, int y, const char *text, uint32_t rgba32);
void renderer_draw_text_8x8(int x, int y, const char *text, uint32_t rgba32);
int renderer_text_width(const char *text);

#ifdef __cplusplus
}
#endif

#endif /* PS2TEST_RENDERER_H */
