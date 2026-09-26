#ifndef QSTM_THEME_H
#define QSTM_THEME_H

#include "config.h"

typedef struct {
    int pad, line;
    int tb_h;      /* top toolbar height (title + search field) */
    int hdr_h;     /* column header row height */
    int row_h;     /* table row height */
    int st_h;      /* status bar height */
    int search_w;
    int scrl_w;

    /* column x offsets (left edge) and widths, in pixels, computed each frame
     * by view_layout() because COMMAND absorbs the remaining width */
    int col_x[9], col_w[9];
} Metrics;

extern Metrics met;

int sc(int v);
void metrics_init(void);
void view_layout(void); /* recomputes met.col_x/col_w for the current window width */

#define TB_H met.tb_h
#define HDR_H met.hdr_h
#define ROW_H met.row_h
#define ST_H met.st_h
#define PAD met.pad
#define SEARCH_W met.search_w
#define SCRL_W met.scrl_w

#define C_BG cfg.c_bg
#define C_HEADER cfg.c_header
#define C_TEXT cfg.c_text
#define C_DIM cfg.c_text_dim
#define C_BORDER cfg.c_border
#define C_SEL cfg.c_selection
#define C_SEL_TEXT cfg.c_selection_text
#define C_HCPU cfg.c_high_cpu
#define C_HMEM cfg.c_high_mem
#define C_STATUS cfg.c_status_bg
#define C_CONFIRM_BG cfg.c_confirm_bg
#define C_CONFIRM_TEXT cfg.c_confirm_text
#endif
