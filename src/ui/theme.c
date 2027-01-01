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
