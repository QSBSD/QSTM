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

static const char *col_label[9] = {"PID", "USER", "NI", "CPU%", "MEM%", "RSS", "S", "TIME", "COMMAND"};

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
    for (int i = 0; i < 9; i++)
        if (x >= met.col_x[i] && x < met.col_x[i] + met.col_w[i])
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
    for (int i = 0; i < 9; i++) {
        char lbl[32];
        if (i == g.sort_col)
            snprintf(lbl, sizeof lbl, "%s%s", col_label[i], g.sort_desc ? " v" : " ^");
        else
            snprintf(lbl, sizeof lbl, "%s", col_label[i]);
        uint32_t c = (i == g.sort_col) ? C_TEXT : C_DIM;
        if (i == 8 || i == 1) /* COMMAND, USER: left aligned */
            gfx_text(met.col_x[i], ty, lbl, c, C_HEADER, met.col_w[i]);
        else
            gfx_text_right(met.col_x[i] + met.col_w[i], ty, lbl, c, C_HEADER, met.col_w[i]);
    }
    gfx_fill(0, y + HDR_H - met.line, g.W, met.line, C_BORDER);
}

static void draw_cell(int col, int x, int y, int w, const char *s, uint32_t fg, uint32_t bg)
{
    if (col == 8 || col == 1)
        gfx_text(x, y, s, fg, bg, w);
    else
        gfx_text_right(x + w, y, s, fg, bg, w);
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
        draw_cell(0, met.col_x[0], ty, met.col_w[0], buf, fg, bg);
        draw_cell(1, met.col_x[1], ty, met.col_w[1], p->user, fg, bg);
        snprintf(buf, sizeof buf, "%d", p->nice);
        draw_cell(2, met.col_x[2], ty, met.col_w[2], buf, fg, bg);

        fmt_pct(p->cpu_pct, buf, sizeof buf);
        draw_cell(3, met.col_x[3], ty, met.col_w[3], buf, sel ? fg : (p->cpu_pct >= 50 ? C_HCPU : fg), bg);
        fmt_pct(p->mem_pct, buf, sizeof buf);
        draw_cell(4, met.col_x[4], ty, met.col_w[4], buf, sel ? fg : (p->mem_pct >= 50 ? C_HMEM : fg), bg);

        human_kib(p->rss_kb, buf, sizeof buf);
        draw_cell(5, met.col_x[5], ty, met.col_w[5], buf, fg, bg);
        buf[0] = p->state;
        buf[1] = 0;
        draw_cell(6, met.col_x[6], ty, met.col_w[6], buf, fg, bg);
        fmt_cpu_time(p->cpu_time_us, buf, sizeof buf);
        draw_cell(7, met.col_x[7], ty, met.col_w[7], buf, fg, bg);
        draw_cell(8, met.col_x[8], ty, met.col_w[8], p->comm, fg, bg);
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
    view_layout();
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
