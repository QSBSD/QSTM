#include "ui/keyboard.h"
#include "app.h"
#include "config.h"
#include "util/keysym.h"
#include "util/textinput.h"
#include "util/utf8.h"
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/resource.h>

static void key_syms(xcb_key_press_event_t *e, uint32_t *ks, uint32_t *cp, uint32_t *base)
{
    int shift = (e->state & XCB_MOD_MASK_SHIFT) ? 1 : 0;
    int grp = (e->state >> 13) & 3;
    uint32_t k0 = xcb_key_symbols_get_keysym(g.syms, e->detail, grp * 2);
    uint32_t k1 = xcb_key_symbols_get_keysym(g.syms, e->detail, grp * 2 + 1);
    if (!k0 && grp) {
        k0 = xcb_key_symbols_get_keysym(g.syms, e->detail, 0);
        k1 = xcb_key_symbols_get_keysym(g.syms, e->detail, 1);
    }
    if (!k1)
        k1 = k0;
    if (e->state & XCB_MOD_MASK_LOCK) {
        uint32_t c0 = ks_to_cp(k0), c1 = ks_to_cp(k1);
        if (cp_fold(c0) != c0 || cp_fold(c1) != c1)
            shift ^= 1;
    }
    if (k0 >= 0xff80 && k0 <= 0xffbd && (e->state & XCB_MOD_MASK_2))
        shift ^= 1;
    *ks = shift ? k1 : k0;
    *cp = ks_to_cp(*ks);
    *base = xcb_key_symbols_get_keysym(g.syms, e->detail, 0);
}

static void move_sel(int newidx)
{
    if (g.n == 0)
        return;
    if (newidx < 0)
        newidx = 0;
    if (newidx >= (int)g.n)
        newidx = (int)g.n - 1;
    g.sel = newidx;
    g.sel_pid = g.v[g.sel].pid;
    if (g.sel < g.top)
        g.top = g.sel;
    else if (g.rows > 0 && g.sel >= g.top + g.rows)
        g.top = g.sel - g.rows + 1;
}

static void request_kill(int sig)
{
    if (g.sel < 0 || g.sel >= (int)g.n)
        return;
    g.confirm_active = true;
    g.confirm_pid = g.v[g.sel].pid;
    g.confirm_sig = sig;
    snprintf(g.confirm_comm, sizeof g.confirm_comm, "%s", g.v[g.sel].comm);
}

static void renice_selected(int delta)
{
    if (g.sel < 0 || g.sel >= (int)g.n)
        return;
    pid_t pid = g.v[g.sel].pid;
    int cur = g.v[g.sel].nice;
    int want = cur + delta;
    if (want < -20)
        want = -20;
    if (want > 19)
        want = 19;
    errno = 0;
    if (setpriority(PRIO_PROCESS, (id_t)pid, want) != 0 && errno)
        post_errno("setpriority", errno);
    else
        refresh_now();
}

static void cycle_sort(int dir)
{
    g.sort_col += dir;
    if (g.sort_col < 0)
        g.sort_col = SORT_COUNT - 1;
    if (g.sort_col >= SORT_COUNT)
        g.sort_col = 0;
    app_sort_apply();
}

void kb_on_key(xcb_key_press_event_t *e)
{
    uint32_t ks, cp, base;
    key_syms(e, &ks, &cp, &base);
    if (ks >= 0x6a0 && ks <= 0x6ff) /* Cyrillic layout: hotkeys follow the first (Latin) layout */
        ks = base;
    if (ks == 0xff8d) /* KP_Enter */
        ks = 0xff0d;
    bool shift = (e->state & XCB_MOD_MASK_SHIFT) != 0;
    bool ctrl = (e->state & XCB_MOD_MASK_CONTROL) != 0;
    if (ctrl)
        cp = 0;

    g.dirty = true;
    g.has_err = false; /* the next key press dismisses the error */

    if (g.confirm_active) {
        if (ks == 'y' || ks == 'Y') {
            if (kill(g.confirm_pid, g.confirm_sig) != 0)
                post_errno("kill", errno);
            g.confirm_active = false;
            refresh_now();
        } else if (ks == 'n' || ks == 'N' || ks == 0xff1b) {
            g.confirm_active = false;
        }
        return;
    }

    if (g.searching) {
        if (ks == 0xff0d) {
            g.searching = false;
        } else if (ks == 0xff1b) {
            g.searching = false;
            ti_set(&g.search, "");
            app_sort_apply();
        } else if (ti_key(&g.search, ks, cp)) {
            app_sort_apply();
        }
        return;
    }

    if (ctrl)
        return;

    switch (ks) {
    case '/':
        g.searching = true;
        g.search.cur = g.search.len;
        return;
    case 'q':
    case 'Q':
        g.quit = true;
        return;
    case 0xff52: /* Up */
        move_sel(g.sel < 0 ? 0 : g.sel - 1);
        return;
    case 0xff54: /* Down */
        move_sel(g.sel < 0 ? 0 : g.sel + 1);
        return;
    case 0xff55: /* Prior / PageUp */
        move_sel((g.sel < 0 ? 0 : g.sel) - (g.rows > 0 ? g.rows : 10));
        return;
    case 0xff56: /* Next / PageDown */
        move_sel((g.sel < 0 ? 0 : g.sel) + (g.rows > 0 ? g.rows : 10));
        return;
    case 0xff50: /* Home */
        move_sel(0);
        return;
    case 0xff57: /* End */
        move_sel((int)g.n - 1);
        return;
    case 0xffff: /* Delete */
        request_kill(shift ? SIGKILL : SIGTERM);
        return;
    case 0xffc2: /* F5 */
        refresh_now();
        return;
    case '+':
    case '=':
        renice_selected(-1);
        return;
    case '-':
    case '_':
        renice_selected(1);
        return;
    case ']':
        cycle_sort(1);
        return;
    case '[':
        cycle_sort(-1);
        return;
    case 'r':
    case 'R':
        g.sort_desc = !g.sort_desc;
        app_sort_apply();
        return;
    default:
        break;
    }
}
