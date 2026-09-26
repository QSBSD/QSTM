#include "app.h"
#include "config.h"
#include "x11.h"
#include "ui/ui.h"
#include <locale.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static void *refresh_loop(void *arg)
{
    (void)arg;
    while (!atomic_load(&g.quit_flag)) {
        struct timespec ts;
        ts.tv_sec = cfg.refresh_interval_ms / 1000;
        ts.tv_nsec = (long)(cfg.refresh_interval_ms % 1000) * 1000000L;
        nanosleep(&ts, NULL);
        if (atomic_load(&g.quit_flag))
            break;
        wake();
    }
    return NULL;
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
    xcb_flush(g.c);

    refresh_now();
    g.dirty = true;

    if (pthread_create(&g.refresh_thread, NULL, refresh_loop, NULL) == 0)
        g.refresh_thread_started = true;
    else
        fprintf(stderr, "QSTM: не удалось запустить поток обновления, автообновление отключено\n");

    while (!g.quit) {
        xcb_generic_event_t *ev = xcb_wait_for_event(g.c);
        if (!ev)
            break;
        do {
            ui_event(ev);
            free(ev);
        } while (!g.quit && (ev = xcb_poll_for_event(g.c)));
        if (!g.quit)
            ui_after();
        xcb_flush(g.c);
    }

    atomic_store(&g.quit_flag, true);
    if (g.refresh_thread_started)
        pthread_join(g.refresh_thread, NULL);
    xcb_disconnect(g.c);
    return 0;
}
