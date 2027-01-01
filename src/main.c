#include "app.h"
#include "config.h"
#include "x11.h"
#include "ui/ui.h"
#include "ui/view.h"
#include <locale.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

static int64_t now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

int main(void)
{
    signal(SIGPIPE, SIG_IGN);
    config_load();
    setlocale(LC_CTYPE, "");
    if (x11_init())
        return 1;
    g.dr = g.back;
    g.sel = -1;

    ui_init();
    if (config_warnings()[0])
        err_msg(config_warnings());

    xcb_map_window(g.c, g.win);

    struct pollfd pfd = {xcb_get_file_descriptor(g.c), POLLIN, 0};
    int64_t next = 0;
    while (!g.quit && !xcb_connection_has_error(g.c)) {
        if (now_ms() >= next) {
            refresh_now();
            next = now_ms() + cfg.refresh_interval_ms;
        }
        if (g.dirty) {
            redraw();
            g.dirty = false;
        }
        xcb_flush(g.c);
        xcb_generic_event_t *ev = xcb_poll_for_event(g.c);
        if (!ev) {
            int64_t wait = next - now_ms();
            poll(&pfd, 1, wait > 0 ? (int)wait : 0);
            continue;
        }
        do {
            ui_event(ev);
            free(ev);
        } while (!g.quit && (ev = xcb_poll_for_event(g.c)));
    }

    xcb_disconnect(g.c);
    return 0;
}
