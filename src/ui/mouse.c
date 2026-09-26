#include "ui/mouse.h"
#include "app.h"
#include "ui/theme.h"
#include "ui/ti_view.h"
#include "ui/view.h"

void mouse_on_press(xcb_button_press_event_t *e)
{
    int x = e->event_x, y = e->event_y;
    g.dirty = true;

    if (g.confirm_active)
        return; /* confirmation is keyboard-only, on purpose */

    int sx = search_field_x();
    int sh = TB_H - 2 * PAD;
    bool in_field = x >= sx && x < sx + SEARCH_W && y >= PAD && y < PAD + sh;
    if (in_field) {
        g.searching = true;
        ti_click(&g.search, sx, x);
        return;
    }
    g.searching = false;

    if (y >= TB_H && y < TB_H + HDR_H) {
        if (e->detail == 1) {
            int col = col_at(x);
            if (col >= 0) {
                if (col == g.sort_col)
                    g.sort_desc = !g.sort_desc;
                else {
                    g.sort_col = col;
                    g.sort_desc = false;
                }
                app_sort_apply();
            }
        }
        return;
    }

    if (y >= TB_H + HDR_H) {
        if (e->detail == 4) { /* wheel up */
            g.top -= 3;
            if (g.top < 0)
                g.top = 0;
            return;
        }
        if (e->detail == 5) { /* wheel down */
            g.top += 3;
            return;
        }
        if (e->detail == 1) {
            int idx = row_at(y);
            if (idx >= 0) {
                g.sel = idx;
                g.sel_pid = g.v[idx].pid;
            }
        }
    }
}
