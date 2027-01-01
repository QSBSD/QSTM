#include "x11.h"
#include "app.h"
#include "config.h"
#include "ui/font.h"
#include "ui/theme.h"
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <xcb/xcb_cursor.h>

static xcb_atom_t atom(const char *name)
{
    xcb_intern_atom_reply_t *r = xcb_intern_atom_reply(g.c, xcb_intern_atom(g.c, 0, (uint16_t)strlen(name), name), NULL);
    xcb_atom_t a = r ? r->atom : XCB_ATOM_NONE;
    free(r);
    return a;
}

int x11_init(void)
{
    int sn = 0;
    g.c = xcb_connect(NULL, &sn);
    if (xcb_connection_has_error(g.c)) {
        fprintf(stderr, "QSTM: cannot connect to X server\n");
        return 1;
    }
    fcntl(xcb_get_file_descriptor(g.c), F_SETFD, FD_CLOEXEC);
    xcb_screen_iterator_t it = xcb_setup_roots_iterator(xcb_get_setup(g.c));
    for (int i = 0; i < sn; i++)
        xcb_screen_next(&it);
    g.scr = it.data;
    g.depth = g.scr->root_depth;

    /* font_draw() sends raw 32-bit pixels to the server */
    const xcb_setup_t *setup = xcb_get_setup(g.c);
    int bpp = 0;
    for (xcb_format_iterator_t f = xcb_setup_pixmap_formats_iterator(setup); f.rem; xcb_format_next(&f))
        if (f.data->depth == g.depth)
            bpp = f.data->bits_per_pixel;
    int host_order = __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__ ? XCB_IMAGE_ORDER_LSB_FIRST : XCB_IMAGE_ORDER_MSB_FIRST;
    if (bpp != 32 || setup->image_byte_order != host_order) {
        fprintf(stderr, "QSTM: unsupported X pixel format (need 32 bpp in host byte order)\n");
        return 1;
    }

    g.a_protocols = atom("WM_PROTOCOLS");
    g.a_delete = atom("WM_DELETE_WINDOW");
    g.a_utf8 = atom("UTF8_STRING");
    g.a_netwmname = atom("_NET_WM_NAME");

    if (!font_init()) {
        fprintf(stderr, "QSTM: no usable font: %s\n", config_warnings());
        return 1;
    }

    xcb_cursor_context_t *cc = NULL;
    if (xcb_cursor_context_new(g.c, g.scr, &cc) == 0) {
        g.cursor = xcb_cursor_load_cursor(cc, "left_ptr");
        xcb_cursor_context_free(cc);
    }

    metrics_init();
    g.W = sc(cfg.window_width);
    g.H = sc(cfg.window_height);
    if (g.W > g.scr->width_in_pixels)
        g.W = g.scr->width_in_pixels;
    if (g.H > g.scr->height_in_pixels)
        g.H = g.scr->height_in_pixels;
    g.win = xcb_generate_id(g.c);
    uint32_t wv[3] = {XCB_BACK_PIXMAP_NONE,
                      XCB_EVENT_MASK_EXPOSURE | XCB_EVENT_MASK_KEY_PRESS | XCB_EVENT_MASK_BUTTON_PRESS |
                          XCB_EVENT_MASK_BUTTON_RELEASE | XCB_EVENT_MASK_BUTTON_1_MOTION |
                          XCB_EVENT_MASK_STRUCTURE_NOTIFY,
                      g.cursor};
    uint32_t wm = XCB_CW_BACK_PIXMAP | XCB_CW_EVENT_MASK | (g.cursor ? XCB_CW_CURSOR : 0);
    xcb_create_window(g.c, XCB_COPY_FROM_PARENT, g.win, g.scr->root, 0, 0, (uint16_t)g.W, (uint16_t)g.H, 0,
                      XCB_WINDOW_CLASS_INPUT_OUTPUT, g.scr->root_visual, wm, wv);
    const char *title = "QSTM";
    xcb_change_property(g.c, XCB_PROP_MODE_REPLACE, g.win, XCB_ATOM_WM_NAME, XCB_ATOM_STRING, 8, 4, "QSTM");
    xcb_change_property(g.c, XCB_PROP_MODE_REPLACE, g.win, g.a_netwmname, g.a_utf8, 8, (uint32_t)strlen(title), title);
    xcb_change_property(g.c, XCB_PROP_MODE_REPLACE, g.win, XCB_ATOM_WM_CLASS, XCB_ATOM_STRING, 8, 10, "QSTM\0QSTM");
    xcb_change_property(g.c, XCB_PROP_MODE_REPLACE, g.win, g.a_protocols, XCB_ATOM_ATOM, 32, 1, &g.a_delete);
    uint32_t pid = (uint32_t)getpid();
    xcb_change_property(g.c, XCB_PROP_MODE_REPLACE, g.win, atom("_NET_WM_PID"), XCB_ATOM_CARDINAL, 32, 1, &pid);
    char host[256] = {0};
    if (gethostname(host, sizeof host - 1) == 0)
        xcb_change_property(g.c, XCB_PROP_MODE_REPLACE, g.win, XCB_ATOM_WM_CLIENT_MACHINE, XCB_ATOM_STRING, 8,
                            (uint32_t)strlen(host), host);

    uint32_t gv[3] = {cfg.c_text, cfg.c_bg, 0};
    g.gc = xcb_generate_id(g.c);
    xcb_create_gc(g.c, g.gc, g.win,
                  XCB_GC_FOREGROUND | XCB_GC_BACKGROUND | XCB_GC_GRAPHICS_EXPOSURES, gv);
    g.back = xcb_generate_id(g.c);
    xcb_create_pixmap(g.c, g.depth, g.back, g.win, (uint16_t)g.W, (uint16_t)g.H);
    g.syms = xcb_key_symbols_alloc(g.c);
    return 0;
}
