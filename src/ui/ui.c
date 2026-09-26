#include "ui/ui.h"
#include "app.h"
#include "config.h"
#include "ui/keyboard.h"
#include "ui/mouse.h"
#include "ui/view.h"
#include <stdatomic.h>
#include <string.h>

void ui_init(void)
{
    g.sort_col = cfg.default_sort;
    g.sort_desc = cfg.sort_desc;
}

void ui_event(xcb_generic_event_t *ev)
{
    switch (ev->response_type & 0x7f) {
    case XCB_EXPOSE: {
        xcb_expose_event_t *e = (xcb_expose_event_t *)ev;
        if (e->window == g.win)
            g.dirty = true;
        break;
    }
    case XCB_CONFIGURE_NOTIFY: {
        xcb_configure_notify_event_t *e = (xcb_configure_notify_event_t *)ev;
        if (e->window == g.win && (e->width != g.W || e->height != g.H)) {
            g.W = e->width;
            g.H = e->height;
            xcb_free_pixmap(g.c, g.back);
            g.back = xcb_generate_id(g.c);
            xcb_create_pixmap(g.c, g.depth, g.back, g.win, (uint16_t)g.W, (uint16_t)g.H);
            g.dr = g.back;
            g.dirty = true;
        }
        break;
    }
    case XCB_KEY_PRESS:
        kb_on_key((xcb_key_press_event_t *)ev);
        break;
    case XCB_BUTTON_PRESS:
        mouse_on_press((xcb_button_press_event_t *)ev);
        break;
    case XCB_CLIENT_MESSAGE: {
        xcb_client_message_event_t *e = (xcb_client_message_event_t *)ev;
        if (e->type == g.a_protocols && e->data.data32[0] == g.a_delete)
            g.quit = true;
        else if (e->type == g.a_wake)
            atomic_store(&g.refresh_due, true);
        break;
    }
    }
}

/* called after each batch of events, main thread */
void ui_after(void)
{
    if (atomic_exchange(&g.refresh_due, false))
        refresh_now();
    if (g.dirty) {
        redraw();
        g.dirty = false;
    }
}
