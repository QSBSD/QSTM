#include "ui/view.h"
#include "app.h"
#include "config.h"
#include "ui/font.h"
#include "ui/gfx.h"
#include "ui/theme.h"
#include "ui/ti_view.h"
#include "util/fmt.h"
#include <signal.h>
#include <stdio.h>
#include <string.h>

static const struct {
    const char *label;
    int chars; /* width in characters; 0 = takes the remaining width */
    bool left; /* text alignment */
} cols[SORT_COUNT] = {
    [SORT_PID] = {"PID", 7, false},    [SORT_USER] = {"USER", 10, true},  [SORT_NICE] = {"NI", 4, false},
    [SORT_CPU] = {"CPU%", 6, false},   [SORT_MEM] = {"MEM%", 6, false},   [SORT_RSS] = {"RSS", 11, false},
    [SORT_STATE] = {"S", 3, false},    [SORT_TIME] = {"TIME", 9, false},  [SORT_CMD] = {"COMMAND", 0, true},
};

/* column left edges and widths in pixels, recomputed each frame */
static int col_x[SORT_COUNT], col_w[SORT_COUNT];

/* the last column (COMMAND) takes whatever width is left */
static void layout_columns(void)
{
    int x = PAD;
    for (int i = 0; i < SORT_CMD; i++) {
        col_x[i] = x;
        col_w[i] = cols[i].chars * g.cw;
        x += col_w[i] + PAD;
    }
    int rest = g.W - PAD - SCRL_W - x;
    col_x[SORT_CMD] = x;
    col_w[SORT_CMD] = rest > 10 * g.cw ? rest : 10 * g.cw;
}

static void draw_cell(int col, int y, const char *s, uint32_t fg, uint32_t bg)
{
    if (cols[col].left)
        gfx_text(col_x[col], y, s, fg, bg, col_w[col]);
    else
        gfx_text_right(col_x[col] + col_w[col], y, s, fg, bg, col_w[col]);
}

int search_field_x(void)
{
    return g.W - PAD - SEARCH_W;
}

static int rows_top_y(void)
{
    return TB_H + HDR_H;
}

static int rows_area_h(void)
{
    int h = g.H - TB_H - HDR_H - ST_H;
    return h > 0 ? h : 0;
}

int row_at(int y)
{
    int top = rows_top_y();
    if (y < top)
        return -1;
    int idx = g.top + (y - top) / ROW_H;
    if (idx < 0 || idx >= (int)g.n)
        return -1;
    if ((y - top) >= g.rows * ROW_H)
        return -1;
    return idx;
}

int col_at(int x)
{
    for (int i = 0; i < SORT_COUNT; i++)
        if (x >= col_x[i] && x < col_x[i] + col_w[i])
            return i;
    return -1;
}

static void draw_toolbar(void)
{
    gfx_fill(0, 0, g.W, TB_H, C_HEADER);
    gfx_text(PAD, (TB_H - g.fh) / 2, "QSTM", C_TEXT, C_HEADER, 10 * g.cw);

    int sw = SEARCH_W;
    int sx = search_field_x();
    int sh = TB_H - 2 * PAD;
    int labelw = 8 * g.cw;
    gfx_text(sx - labelw - PAD, (TB_H - g.fh) / 2, "Фильтр:", C_DIM, C_HEADER, labelw);
    ti_draw(&g.search, sx, PAD, sw, sh, g.searching, "PID / имя / пользователь");
}

static void draw_header(void)
{
    int y = TB_H;
    gfx_fill(0, y, g.W, HDR_H, C_HEADER);
    int ty = y + (HDR_H - g.fh) / 2;
    for (int i = 0; i < SORT_COUNT; i++) {
        bool active = i == g.sort_col;
        char lbl[32];
        snprintf(lbl, sizeof lbl, "%s%s", cols[i].label, active ? (g.sort_desc ? " v" : " ^") : "");
        draw_cell(i, ty, lbl, active ? C_TEXT : C_DIM, C_HEADER);
    }
    gfx_fill(0, y + HDR_H - met.line, g.W, met.line, C_BORDER);
}

static void draw_rows(void)
{
    int top = rows_top_y();
    int h = rows_area_h();
    g.rows = ROW_H > 0 ? h / ROW_H : 0;
    gfx_fill(0, top, g.W, h, C_BG);

    int maxtop = (int)g.n - g.rows;
    if (maxtop < 0)
        maxtop = 0;
    if (g.top > maxtop)
        g.top = maxtop;
    if (g.top < 0)
        g.top = 0;

    for (int r = 0; r < g.rows; r++) {
        size_t idx = (size_t)(g.top + r);
        if (idx >= g.n)
            break;
        Proc *p = &g.v[idx];
        int y = top + r * ROW_H;
        bool sel = (g.sel >= 0 && (size_t)g.sel == idx);
        uint32_t bg = sel ? C_SEL : C_BG;
        uint32_t fg = sel ? C_SEL_TEXT : C_TEXT;
        gfx_fill(0, y, g.W, ROW_H, bg);
        int ty = y + (ROW_H - g.fh) / 2;

        char buf[64];
        snprintf(buf, sizeof buf, "%d", (int)p->pid);
        draw_cell(SORT_PID, ty, buf, fg, bg);
        draw_cell(SORT_USER, ty, p->user, fg, bg);
        snprintf(buf, sizeof buf, "%d", p->nice);
        draw_cell(SORT_NICE, ty, buf, fg, bg);
        fmt_pct(p->cpu_pct, buf, sizeof buf);
        draw_cell(SORT_CPU, ty, buf, sel ? fg : (p->cpu_pct >= 50 ? C_HCPU : fg), bg);
        fmt_pct(p->mem_pct, buf, sizeof buf);
        draw_cell(SORT_MEM, ty, buf, sel ? fg : (p->mem_pct >= 50 ? C_HMEM : fg), bg);
        human_kib(p->rss_kb, buf, sizeof buf);
        draw_cell(SORT_RSS, ty, buf, fg, bg);
        snprintf(buf, sizeof buf, "%c", p->state);
        draw_cell(SORT_STATE, ty, buf, fg, bg);
        fmt_cpu_time(p->cpu_time_us, buf, sizeof buf);
        draw_cell(SORT_TIME, ty, buf, fg, bg);
        draw_cell(SORT_CMD, ty, p->comm, fg, bg);
    }

    /* scrollbar */
    int sx = g.W - PAD - SCRL_W;
    gfx_fill(sx, top, SCRL_W, h, C_HEADER);
    if ((int)g.n > g.rows && g.n > 0) {
        int th = h * g.rows / (int)g.n;
        if (th < sc(16))
            th = sc(16);
        if (th > h)
            th = h;
        int ty2 = maxtop > 0 ? top + (h - th) * g.top / maxtop : top;
        gfx_fill(sx + sc(2), ty2, SCRL_W - sc(4), th, C_DIM);
    }
}

static void draw_confirm(int y)
{
    gfx_fill(0, y, g.W, ST_H, C_CONFIRM_BG);
    char msg[400];
    const char *signame = (g.confirm_sig == SIGKILL) ? "SIGKILL" : "SIGTERM";
    snprintf(msg, sizeof msg, "Завершить процесс PID %d (%s) сигналом %s? Y — да, N/Esc — отмена.",
             (int)g.confirm_pid, g.confirm_comm, signame);
    gfx_text(PAD, y + (ST_H - g.fh) / 2, msg, C_CONFIRM_TEXT, C_CONFIRM_BG, g.W - 2 * PAD);
}

static void draw_status(int y)
{
    gfx_fill(0, y, g.W, ST_H, C_STATUS);
    char left[400];
    if (g.has_err) {
        snprintf(left, sizeof left, "Ошибка: %s", g.err);
        gfx_text(PAD, y + (ST_H - g.fh) / 2, left, C_HCPU, C_STATUS, g.W - 2 * PAD);
        return;
    }
    char mem[64];
    human_kib(g.sys.mem_total_kb ? (g.sys.mem_total_kb - g.sys.mem_avail_kb) : 0, mem, sizeof mem);
    char memtot[64];
    human_kib(g.sys.mem_total_kb, memtot, sizeof memtot);
    snprintf(left, sizeof left, "Процессов: %zu (показано %zu)   Нагрузка: %.2f %.2f %.2f   Память: %s / %s   ЦП: %d",
             g.rawn, g.n, g.sys.loadavg[0], g.sys.loadavg[1], g.sys.loadavg[2], mem, memtot, g.sys.ncpu);
    gfx_text(PAD, y + (ST_H - g.fh) / 2, left, C_DIM, C_STATUS, g.W * 2 / 3);

    const char *hint = "Del завершить  Shift+Del убить  / поиск  клик по заголовку — сортировка  F5 обновить  q выход";
    gfx_text_right(g.W - PAD, y + (ST_H - g.fh) / 2, hint, C_DIM, C_STATUS, g.W / 3);
}

void redraw(void)
{
    layout_columns();
    draw_toolbar();
    draw_header();
    draw_rows();
    int sy = g.H - ST_H;
    if (g.confirm_active)
        draw_confirm(sy);
    else
        draw_status(sy);

    xcb_copy_area(g.c, g.back, g.win, g.gc, 0, 0, 0, 0, (uint16_t)g.W, (uint16_t)g.H);
}
