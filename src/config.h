#ifndef QSTM_CONFIG_H
#define QSTM_CONFIG_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    double scale;
    char font[256];
    int font_size;
    int window_width, window_height;
    int refresh_interval_ms;
    int default_sort; /* SORT_* from app.h, kept as int to avoid a header cycle */
    bool sort_desc;

    uint32_t c_bg, c_header, c_text, c_text_dim, c_border;
    uint32_t c_selection, c_selection_text;
    uint32_t c_high_cpu, c_high_mem;
    uint32_t c_status_bg, c_confirm_bg, c_confirm_text;
} Config;

extern Config cfg;

void config_load(void);
/* collects problems found at startup; they are shown in the status bar and printed to stderr */
void config_warn(const char *fmt, ...);
const char *config_warnings(void);
#endif
