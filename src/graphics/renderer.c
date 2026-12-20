#include "renderer.h"
#include "font_data.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include <tamtypes.h>
#include <kernel.h>
#include <draw.h>
#include <graph.h>
#include <packet.h>
#include <dma.h>
#include <gs_psm.h>

#define RENDER_PACKET_QWORDS 32768
#define RENDER_PACKET_MARGIN 16
#define RENDER_MAX_TEXT 256

static framebuffer_t g_frame;
static zbuffer_t g_z;
static packet_t *g_packet;
static qword_t *g_q;
static int g_width = 640;
static int g_height = 448;
static int g_inited = 0;

static color_t make_color(uint32_t rgba32)
{
    color_t c;
    c.r = (uint8_t)((rgba32 >> 24) & 0xFFu);
    c.g = (uint8_t)((rgba32 >> 16) & 0xFFu);
    c.b = (uint8_t)((rgba32 >> 8) & 0xFFu);
    c.a = (uint8_t)(rgba32 & 0xFFu);
    c.q = 1.0f;
    return c;
}

static int packet_has_room(int qwords_needed)
{
    ptrdiff_t used;
    if (g_packet == NULL || g_q == NULL) {
        return 0;
    }
    used = g_q - g_packet->data;
    if (used < 0) {
        return 0;
    }
    return (used + qwords_needed + RENDER_PACKET_MARGIN) < RENDER_PACKET_QWORDS;
}

static void add_line(float x1, float y1, float x2, float y2, color_t c)
{
    line_t line;
    if (!packet_has_room(8)) {
        return;
    }
    line.v0.x = x1; line.v0.y = y1; line.v0.z = 0;
    line.v1.x = x2; line.v1.y = y2; line.v1.z = 0;
    line.color = c;
    g_q = draw_line(g_q, 0, &line);
}

static void add_filled_rect(float x, float y, float w, float h, color_t c)
{
    rect_t rect;
    if (!packet_has_room(8)) {
        return;
    }
    rect.v0.x = x;     rect.v0.y = y;     rect.v0.z = 0;
    rect.v1.x = x + w; rect.v1.y = y + h; rect.v1.z = 0;
    rect.color = c;
    g_q = draw_rect_filled(g_q, 0, &rect);
}

int renderer_init_default(void)
{
    return renderer_init(640, 448, GS_PSM_32, 0, GRAPH_MODE_NTSC);
}

int renderer_init(int width, int height, int psm, int zsm, int vmode)
{
    packet_t *setup;
    qword_t *q;

    (void)zsm;

    if (width < 320 || width > 640 || height < 200 || height > 512) {
        return -1;
    }

    dma_channel_initialize(DMA_CHANNEL_GIF, NULL, 0);
    dma_channel_fast_waits(DMA_CHANNEL_GIF);

    g_width = width;
    g_height = height;
    memset(&g_frame, 0, sizeof(g_frame));
    memset(&g_z, 0, sizeof(g_z));

    g_frame.width = width;
    g_frame.height = height;
    g_frame.mask = 0;
    g_frame.psm = psm;
    g_frame.address = graph_vram_allocate(width, height, psm, GRAPH_ALIGN_PAGE);
    if (g_frame.address < 0) {
        return -2;
    }

    g_z.enable = DRAW_DISABLE;
    g_z.mask = 0;
    g_z.method = ZTEST_METHOD_ALLPASS;
    g_z.zsm = GS_ZBUF_32;
    g_z.address = 0;

    graph_initialize(g_frame.address, width, height, psm, 0, 0);
    graph_set_mode(GRAPH_MODE_NONINTERLACED, vmode, GRAPH_MODE_FIELD, GRAPH_DISABLE);
    graph_set_bgcolor(0, 0, 0);
    graph_enable_output();

    setup = packet_init(32, PACKET_NORMAL);
    if (setup == NULL) {
        return -3;
    }
    q = setup->data;
    q = draw_setup_environment(q, 0, &g_frame, &g_z);
    q = draw_primitive_xyoffset(q, 0,
        (float)(2048 - (width / 2)), (float)(2048 - (height / 2)));
    q = draw_finish(q);
    dma_channel_send_normal(DMA_CHANNEL_GIF, setup->data, q - setup->data, 0, 0);
    dma_wait_fast();
    packet_free(setup);

    g_packet = packet_init(RENDER_PACKET_QWORDS, PACKET_NORMAL);
    if (g_packet == NULL) {
        g_inited = 0;
        return -4;
    }
    g_q = g_packet->data;
    g_inited = 1;
    return 0;
}

void renderer_begin_frame(void)
{
    if (!g_inited) {
        return;
    }
    g_q = g_packet->data;
    g_q = draw_disable_tests(g_q, 0, &g_z);
    g_q = draw_clear(g_q, 0,
        (float)(2048 - (g_width / 2)), (float)(2048 - (g_height / 2)),
        (float)g_width, (float)g_height, 0x08, 0x0B, 0x12);
    g_q = draw_enable_tests(g_q, 0, &g_z);
}

void renderer_end_frame(void)
{
    if (!g_inited) {
        return;
    }
    g_q = draw_finish(g_q);
    dma_wait_fast();
    dma_channel_send_normal(DMA_CHANNEL_GIF, g_packet->data,
        g_q - g_packet->data, 0, 0);
    draw_wait_finish();
    graph_wait_vsync();
}

void renderer_clear(uint32_t rgba32)
{
    color_t c;
    if (!g_inited) {
        return;
    }
    c = make_color(rgba32);
    add_filled_rect(0.0f, 0.0f, (float)g_width, (float)g_height, c);
}

void renderer_draw_line(int x1, int y1, int x2, int y2, uint32_t rgba32)
{
    if (!g_inited) {
        return;
    }
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 < 0) x2 = 0;
    if (y2 < 0) y2 = 0;
    if (x1 >= g_width) x1 = g_width - 1;
    if (x2 >= g_width) x2 = g_width - 1;
    if (y1 >= g_height) y1 = g_height - 1;
    if (y2 >= g_height) y2 = g_height - 1;
    add_line((float)x1, (float)y1, (float)x2, (float)y2, make_color(rgba32));
}

void renderer_draw_rect(int x, int y, int w, int h, uint32_t rgba32)
{
    if (!g_inited || w <= 0 || h <= 0) {
        return;
    }
    renderer_draw_line(x, y, x + w - 1, y, rgba32);
    renderer_draw_line(x + w - 1, y, x + w - 1, y + h - 1, rgba32);
    renderer_draw_line(x + w - 1, y + h - 1, x, y + h - 1, rgba32);
    renderer_draw_line(x, y + h - 1, x, y, rgba32);
}

void renderer_fill_rect(int x, int y, int w, int h, uint32_t rgba32)
{
    if (!g_inited || w <= 0 || h <= 0) {
        return;
    }
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x >= g_width || y >= g_height || w <= 0 || h <= 0) {
        return;
    }
    if (x + w > g_width) w = g_width - x;
    if (y + h > g_height) h = g_height - y;
    add_filled_rect((float)x, (float)y, (float)w, (float)h, make_color(rgba32));
}

void renderer_draw_circle(int cx, int cy, int r, uint32_t rgba32)
{
    int i;
    int segments;
    float px, py, nx, ny;
    color_t c;
    if (!g_inited || r < 1) {
        return;
    }
    segments = r * 4;
    if (segments < 24) segments = 24;
    if (segments > 128) segments = 128;
    c = make_color(rgba32);
    px = (float)(cx + r);
    py = (float)cy;
    for (i = 1; i <= segments; ++i) {
        float a = (float)(i * 2) * 3.14159265f / (float)segments;
        nx = (float)cx + ((float)r * cosf(a));
        ny = (float)cy + ((float)r * sinf(a));
        add_line(px, py, nx, ny, c);
        px = nx;
        py = ny;
    }
}

void renderer_fill_circle(int cx, int cy, int r, uint32_t rgba32)
{
    int y;
    if (!g_inited || r < 1) {
        return;
    }
    for (y = -r; y <= r; ++y) {
        int span = (int)(sqrtf((float)(r * r - y * y)));
        renderer_fill_rect(cx - span, cy + y, span * 2 + 1, 1, rgba32);
    }
}

static uint32_t utf8_next(const char **p)
{
    const unsigned char *s = (const unsigned char *)*p;
    uint32_t cp;
    if (s[0] < 0x80u) { *p += 1; return s[0]; }
    if ((s[0] & 0xE0u) == 0xC0u && (s[1] & 0xC0u) == 0x80u) {
        cp = ((uint32_t)(s[0] & 0x1Fu) << 6) | (uint32_t)(s[1] & 0x3Fu);
        *p += 2;
        return cp;
    }
    if ((s[0] & 0xF0u) == 0xE0u && (s[1] & 0xC0u) == 0x80u && (s[2] & 0xC0u) == 0x80u) {
        cp = ((uint32_t)(s[0] & 0x0Fu) << 12) |
             ((uint32_t)(s[1] & 0x3Fu) << 6) | (uint32_t)(s[2] & 0x3Fu);
        *p += 3;
        return cp;
    }
    *p += 1;
    return (uint32_t)'?';
}

static const GfxGlyph8 *find_glyph(uint32_t cp)
{
    size_t i;
    for (i = 0; i < GFX_GLYPH8_COUNT; ++i) {
        if ((uint32_t)g_gfx_glyphs8[i].codepoint == cp) {
            return &g_gfx_glyphs8[i];
        }
    }
    return NULL;
}

void renderer_draw_text_utf8(int x, int y, const char *text, uint32_t rgba32)
{
    const char *p;
    int cx = x;
    color_t c;
    if (!g_inited || text == NULL) {
        return;
    }
    c = make_color(rgba32);
    p = text;
    while (*p != '\0') {
        uint32_t cp = utf8_next(&p);
        const GfxGlyph8 *glyph;
        int row, col;
        if (cp == '\n') {
            cx = x;
            y += 8;
            continue;
        }
        glyph = find_glyph(cp);
        if (glyph == NULL) {
            glyph = find_glyph((uint32_t)'?');
        }
        if (glyph != NULL) {
            for (row = 0; row < 8; ++row) {
                uint8_t bits = glyph->rows[row];
                for (col = 0; col < 8; ++col) {
                    if (bits & (0x80u >> col)) {
                        add_filled_rect((float)(cx + col), (float)(y + row),
                                        1.0f, 1.0f, c);
                    }
                }
            }
        }
        cx += 8;
    }
}

void renderer_draw_text_8x8(int x, int y, const char *text, uint32_t rgba32)
{
    renderer_draw_text_utf8(x, y, text, rgba32);
}

int renderer_text_width(const char *text)
{
    int count = 0;
    const char *p;
    if (text == NULL) {
        return 0;
    }
    p = text;
    while (*p != '\0') {
        (void)utf8_next(&p);
        count++;
    }
    return count * 8;
}
