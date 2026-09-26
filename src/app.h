#ifndef QSTM_APP_H
#define QSTM_APP_H

#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/types.h>
#include <time.h>
#include <xcb/xcb.h>
#include <xcb/xcb_keysyms.h>
#include "proc/proc.h"
#include "proc/sysinfo.h"
#include "util/textinput.h"

enum {
    SORT_PID,
    SORT_USER,
    SORT_NICE,
    SORT_CPU,
    SORT_MEM,
    SORT_RSS,
    SORT_STATE,
    SORT_TIME,
    SORT_CMD,
    SORT_COUNT
};

typedef struct {
    xcb_connection_t *c;
    xcb_screen_t *scr;
    xcb_window_t win;
    xcb_pixmap_t back;
    xcb_gcontext_t gc;
    xcb_drawable_t dr;
    xcb_cursor_t cursor;
    xcb_key_symbols_t *syms;
    uint8_t depth;
    int W, H, cw, fh, asc;
    xcb_atom_t a_protocols, a_delete, a_utf8, a_wake, a_netwmname;

    /* filtered + sorted snapshot shown in the table */
    Proc *v;
    size_t n, cap;
    /* most recent full sample (with cpu_pct/mem_pct filled in) */
    Proc *raw;
    size_t rawn, rawcap;
    struct timespec raw_ts;
    bool have_raw;
    /* scratch buffer used while building the next sample */
    Proc *cur;
    size_t curn, curcap;

    SysInfo sys;

    int top;      /* first visible row */
    int rows;     /* visible row count (computed at draw time) */
    int sel;      /* selected row index within g.v, -1 = none */
    pid_t sel_pid;

    int sort_col;
    bool sort_desc;

    TI search;
    bool searching;

    bool confirm_active;
    pid_t confirm_pid;
    int confirm_sig;
    char confirm_comm[256];

    atomic_bool refresh_due;
    atomic_bool quit_flag;
    pthread_t refresh_thread;
    bool refresh_thread_started;

    char err[512];
    bool has_err;

    bool quit, dirty;
} App;

extern App g;

void wake(void);
void err_msg(const char *m);
void post_msg(const char *m);
void post_errno(const char *ctx, int e);

void refresh_now(void);   /* resamples processes, recomputes CPU%/MEM%, re-filters and re-sorts; sets g.dirty */
void app_sort_apply(void); /* re-filters g.raw into g.v using current search text, then sorts */

#endif
