#include "app.h"
#include "config.h"
#include "util/utf8.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

App g;

void wake(void)
{
    xcb_client_message_event_t ev;
    memset(&ev, 0, sizeof ev);
    ev.response_type = XCB_CLIENT_MESSAGE;
    ev.format = 32;
    ev.window = g.win;
    ev.type = g.a_wake;
    xcb_send_event(g.c, 0, g.win, XCB_EVENT_MASK_NO_EVENT, (const char *)&ev);
    xcb_flush(g.c);
}

void err_msg(const char *m)
{
    snprintf(g.err, sizeof g.err, "%s", m);
    g.has_err = true;
}

void post_msg(const char *m)
{
    err_msg(m);
}

void post_errno(const char *ctx, int e)
{
    char m[512];
    snprintf(m, sizeof m, "%s: %s", ctx, strerror(e));
    err_msg(m);
}

/* comparator context: qsort() has no user-data parameter portably across
 * Linux and FreeBSD, so the active sort key is kept here for the duration
 * of a single app_sort_apply() call (single-threaded, main thread only). */
static int cmp_col;
static bool cmp_desc;

static int cmp_proc(const void *pa, const void *pb)
{
    const Proc *a = pa, *b = pb;
    int r = 0;
    switch (cmp_col) {
    case SORT_PID: r = (a->pid > b->pid) - (a->pid < b->pid); break;
    case SORT_USER: r = strcasecmp(a->user, b->user); break;
    case SORT_NICE: r = (a->nice > b->nice) - (a->nice < b->nice); break;
    case SORT_CPU: r = (a->cpu_pct > b->cpu_pct) - (a->cpu_pct < b->cpu_pct); break;
    case SORT_MEM: r = (a->mem_pct > b->mem_pct) - (a->mem_pct < b->mem_pct); break;
    case SORT_RSS: r = (a->rss_kb > b->rss_kb) - (a->rss_kb < b->rss_kb); break;
    case SORT_STATE: r = (a->state > b->state) - (a->state < b->state); break;
    case SORT_TIME: r = (a->cpu_time_us > b->cpu_time_us) - (a->cpu_time_us < b->cpu_time_us); break;
    case SORT_CMD: r = strcasecmp(a->comm, b->comm); break;
    }
    if (r == 0) /* stable-ish tiebreak so equal rows don't jump around */
        r = (a->pid > b->pid) - (a->pid < b->pid);
    return cmp_desc ? -r : r;
}

void app_sort_apply(void)
{
    if (g.cap < g.rawn) {
        size_t ncap = g.rawn + 32;
        Proc *nv = realloc(g.v, ncap * sizeof *g.v);
        if (!nv) {
            post_errno("malloc", ENOMEM);
            return;
        }
        g.v = nv;
        g.cap = ncap;
    }

    const char *q = g.search.buf;
    size_t n = 0;
    for (size_t i = 0; i < g.rawn; i++) {
        Proc *p = &g.raw[i];
        bool match = true;
        if (q[0]) {
            char pidstr[16];
            snprintf(pidstr, sizeof pidstr, "%d", (int)p->pid);
            match = u8_contains_ci(p->comm, q) || u8_contains_ci(p->user, q) || strstr(pidstr, q) != NULL;
        }
        if (match)
            g.v[n++] = *p;
    }
    g.n = n;

    cmp_col = g.sort_col;
    cmp_desc = g.sort_desc;
    if (n > 1)
        qsort(g.v, n, sizeof *g.v, cmp_proc);

    g.sel = -1;
    if (g.sel_pid) {
        for (size_t i = 0; i < n; i++)
            if (g.v[i].pid == g.sel_pid) {
                g.sel = (int)i;
                break;
            }
        if (g.sel < 0)
            g.sel_pid = 0; /* the process is gone */
    }
    g.dirty = true;
}

void refresh_now(void)
{
    long r = proc_list(&g.cur, &g.curcap);
    if (r < 0) {
        post_errno("proc_list", errno);
        return;
    }
    g.curn = (size_t)r;

    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    double elapsed_s = 0;
    if (g.have_raw) {
        elapsed_s = (double)(now.tv_sec - g.raw_ts.tv_sec) + (double)(now.tv_nsec - g.raw_ts.tv_nsec) / 1e9;
        if (elapsed_s <= 0)
            elapsed_s = 0;
    }

    sysinfo_get(&g.sys);

    for (size_t i = 0; i < g.curn; i++) {
        Proc *c = &g.cur[i];
        c->cpu_pct = 0;
        if (elapsed_s > 0) {
            for (size_t j = 0; j < g.rawn; j++) {
                if (g.raw[j].pid != c->pid)
                    continue;
                if (c->cpu_time_us > g.raw[j].cpu_time_us) {
                    double delta_us = (double)(c->cpu_time_us - g.raw[j].cpu_time_us);
                    c->cpu_pct = delta_us / (elapsed_s * 1e6) * 100.0;
                }
                break;
            }
        }
        c->mem_pct = g.sys.mem_total_kb ? (double)c->rss_kb / (double)g.sys.mem_total_kb * 100.0 : 0;
    }

    Proc *tp = g.raw;
    size_t tcap = g.rawcap;
    g.raw = g.cur;
    g.rawcap = g.curcap;
    g.rawn = g.curn;
    g.cur = tp;
    g.curcap = tcap;
    g.curn = 0;
    g.have_raw = true;
    g.raw_ts = now;

    app_sort_apply();
}
