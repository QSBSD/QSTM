#include "ui/gfx.h"
#include "app.h"
#include "ui/font.h"
#include "util/utf8.h"

static void gfx_setfg(uint32_t c)
{
    xcb_change_gc(g.c, g.gc, XCB_GC_FOREGROUND, &c);
}

void gfx_fill(int x, int y, int w, int h, uint32_t col)
{
    if (w <= 0 || h <= 0)
        return;
    xcb_rectangle_t r = {(int16_t)x, (int16_t)y, (uint16_t)w, (uint16_t)h};
    gfx_setfg(col);
    xcb_poly_fill_rectangle(g.c, g.dr, g.gc, 1, &r);
}

void gfx_frame(int x, int y, int w, int h, uint32_t col)
{
    xcb_rectangle_t r = {(int16_t)x, (int16_t)y, (uint16_t)(w - 1), (uint16_t)(h - 1)};
    gfx_setfg(col);
    xcb_poly_rectangle(g.c, g.dr, g.gc, 1, &r);
}

int gfx_u8_to_c2b(const char *s, xcb_char2b_t *out, int max)
{
    int n = 0, k;
    uint32_t cp;
    while (n < max && (k = u8_decode(s, &cp)) > 0) {
        if (cp > 0xFFFF || cp < 0x20 || (cp >= 0x7F && cp < 0xA0))
            cp = '?';
        out[n].byte1 = (uint8_t)(cp >> 8);
        out[n].byte2 = (uint8_t)(cp & 0xFF);
        n++;
        s += k;
    }
    return n;
}

/* y is the top of the text box */
void gfx_text(int x, int y, const char *s, uint32_t fg, uint32_t bg, int maxw)
{
    xcb_char2b_t buf[256];
    int n = gfx_u8_to_c2b(s, buf, 255);
    int maxc = maxw / g.cw;
    if (n > maxc) {
        n = maxc;
        if (n >= 3) {
            buf[n - 1].byte1 = 0;
            buf[n - 1].byte2 = '.';
            buf[n - 2] = buf[n - 1];
        }
    }
    font_draw(x, y, buf, n, fg, bg);
}

void gfx_text_right(int xr, int y, const char *s, uint32_t fg, uint32_t bg, int maxw)
{
    int n = u8_len(s);
    int maxc = maxw / g.cw;
    if (n > maxc)
        n = maxc;
    gfx_text(xr - n * g.cw, y, s, fg, bg, maxw);
}
