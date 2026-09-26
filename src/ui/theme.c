#include "ui/theme.h"
#include "app.h"

Metrics met;

int sc(int v)
{
    return (int)(v * cfg.scale + (v >= 0 ? 0.5 : -0.5));
}

static int mx(int a, int b)
{
    return a > b ? a : b;
}

/* needs g.cw and g.fh */
void metrics_init(void)
{
    met.pad = sc(6);
    met.line = mx(1, sc(1));
    met.tb_h = mx(sc(30), g.fh + sc(14));
    met.hdr_h = mx(sc(22), g.fh + sc(8));
    met.row_h = mx(sc(20), g.fh + sc(6));
    met.st_h = mx(sc(22), g.fh + sc(6));
    met.search_w = mx(sc(220), 20 * g.cw + sc(8));
    met.scrl_w = sc(12);
}

/* column char widths; COMMAND (last) takes whatever is left */
static const int col_chars[9] = {7, 10, 4, 6, 6, 11, 3, 9, 0};

void view_layout(void)
{
    int x = met.pad;
    int fixed = 0;
    for (int i = 0; i < 8; i++)
        fixed += col_chars[i] * g.cw + met.pad;
    int cmd_w = g.W - met.pad - met.scrl_w - x - fixed;
    if (cmd_w < 10 * g.cw)
        cmd_w = 10 * g.cw;
    for (int i = 0; i < 9; i++) {
        met.col_x[i] = x;
        met.col_w[i] = (i < 8) ? col_chars[i] * g.cw : cmd_w;
        x += met.col_w[i] + met.pad;
    }
}
