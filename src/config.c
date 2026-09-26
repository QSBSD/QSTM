#include "config.h"
#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

Config cfg;

static char warns[1024];

void config_warn(const char *fmt, ...)
{
    char m[300];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(m, sizeof m, fmt, ap);
    va_end(ap);
    fprintf(stderr, "QSTM: %s\n", m);
    size_t n = strlen(warns);
    if (n + strlen(m) + 2 < sizeof warns)
        snprintf(warns + n, sizeof warns - n, "%s%s", n ? "\n" : "", m);
}

const char *config_warnings(void)
{
    return warns;
}

typedef enum { T_DOUBLE, T_INT, T_BOOL, T_STR, T_COLOR } OptType;

typedef struct {
    const char *key;
    OptType type;
    void *ptr;
    size_t size;
    double lo, hi;
    const char *doc;
} Opt;

static const Opt opts[] = {
    {"scale", T_DOUBLE, &cfg.scale, 0, 0.5, 10.0,
     "Масштаб интерфейса: 1.0 = 100%, 1.5 = 150%, 2.0 = 200%."},
    {"font", T_STR, cfg.font, sizeof cfg.font, 0, 0,
     "Шрифт: имя для fontconfig (список: fc-list :spacing=mono family style) или путь к файлу .ttf/.otf.\n"
     "Должен быть моноширинным."},
    {"font_size", T_INT, &cfg.font_size, 0, 6, 72, "Размер шрифта в пикселях при scale = 1.0."},
    {"window_width", T_INT, &cfg.window_width, 0, 300, 10000, "Ширина окна при запуске (до масштабирования)."},
    {"window_height", T_INT, &cfg.window_height, 0, 200, 10000, "Высота окна при запуске (до масштабирования)."},
    {"refresh_interval_ms", T_INT, &cfg.refresh_interval_ms, 0, 200, 60000,
     "Период обновления списка процессов, мс."},
    {"default_sort", T_INT, &cfg.default_sort, 0, 0, 8,
     "Столбец сортировки при запуске: 0 PID, 1 USER, 2 NI, 3 CPU%, 4 MEM%, 5 RSS, 6 S, 7 TIME, 8 COMMAND."},
    {"sort_desc", T_BOOL, &cfg.sort_desc, 0, 0, 0, "Сортировать по убыванию при запуске."},

    {"color_bg", T_COLOR, &cfg.c_bg, 0, 0, 0, "Цвета: #rrggbb. Фон таблицы процессов."},
    {"color_header", T_COLOR, &cfg.c_header, 0, 0, 0, "Фон заголовка таблицы и верхней панели."},
    {"color_text", T_COLOR, &cfg.c_text, 0, 0, 0, "Текст."},
    {"color_text_dim", T_COLOR, &cfg.c_text_dim, 0, 0, 0, "Неактивный текст, подсказки."},
    {"color_border", T_COLOR, &cfg.c_border, 0, 0, 0, "Линии и рамки."},
    {"color_selection", T_COLOR, &cfg.c_selection, 0, 0, 0, "Фон выделенной строки."},
    {"color_selection_text", T_COLOR, &cfg.c_selection_text, 0, 0, 0, "Текст на выделенной строке."},
    {"color_high_cpu", T_COLOR, &cfg.c_high_cpu, 0, 0, 0, "Текст CPU% при загрузке от 50%."},
    {"color_high_mem", T_COLOR, &cfg.c_high_mem, 0, 0, 0, "Текст MEM% при использовании от 50%."},
    {"color_status_bg", T_COLOR, &cfg.c_status_bg, 0, 0, 0, "Фон строки состояния."},
    {"color_confirm_bg", T_COLOR, &cfg.c_confirm_bg, 0, 0, 0, "Фон строки подтверждения завершения процесса."},
    {"color_confirm_text", T_COLOR, &cfg.c_confirm_text, 0, 0, 0, "Текст строки подтверждения."},
};

#define NOPTS (sizeof opts / sizeof *opts)

static void defaults(void)
{
    memset(&cfg, 0, sizeof cfg);
    cfg.scale = 1.0;
    snprintf(cfg.font, sizeof cfg.font, "%s", "monospace");
    cfg.font_size = 13;
    cfg.window_width = 900;
    cfg.window_height = 560;
    cfg.refresh_interval_ms = 1500;
    cfg.default_sort = 3; /* CPU% */
    cfg.sort_desc = true;

    cfg.c_bg = 0x101010;
    cfg.c_header = 0x1c1c1c;
    cfg.c_text = 0xe6e6e6;
    cfg.c_text_dim = 0x808080;
    cfg.c_border = 0x333333;
    cfg.c_selection = 0x2b5f8a;
    cfg.c_selection_text = 0xffffff;
    cfg.c_high_cpu = 0xff8040;
    cfg.c_high_mem = 0xff8040;
    cfg.c_status_bg = 0x1c1c1c;
    cfg.c_confirm_bg = 0x7a1f1f;
    cfg.c_confirm_text = 0xffffff;
}

static char *trim(char *s)
{
    while (isspace((unsigned char)*s))
        s++;
    size_t n = strlen(s);
    while (n && isspace((unsigned char)s[n - 1]))
        s[--n] = 0;
    return s;
}

static bool parse_value(const Opt *o, const char *v)
{
    char *end;
    switch (o->type) {
    case T_DOUBLE: {
        double d = strtod(v, &end);
        if (end == v || *end || d < o->lo || d > o->hi)
            return false;
        *(double *)o->ptr = d;
        return true;
    }
    case T_INT: {
        long n = strtol(v, &end, 10);
        if (end == v || *end || n < (long)o->lo || n > (long)o->hi)
            return false;
        *(int *)o->ptr = (int)n;
        return true;
    }
    case T_BOOL:
        if (!strcasecmp(v, "true") || !strcasecmp(v, "yes") || !strcasecmp(v, "on") || !strcmp(v, "1"))
            *(bool *)o->ptr = true;
        else if (!strcasecmp(v, "false") || !strcasecmp(v, "no") || !strcasecmp(v, "off") || !strcmp(v, "0"))
            *(bool *)o->ptr = false;
        else
            return false;
        return true;
    case T_STR:
        if (!*v || strlen(v) >= o->size)
            return false;
        snprintf((char *)o->ptr, o->size, "%s", v);
        return true;
    case T_COLOR: {
        if (*v == '#')
            v++;
        else if (v[0] == '0' && (v[1] == 'x' || v[1] == 'X'))
            v += 2;
        if (strlen(v) != 6)
            return false;
        unsigned long c = strtoul(v, &end, 16);
        if (*end)
            return false;
        *(uint32_t *)o->ptr = (uint32_t)c;
        return true;
    }
    }
    return false;
}

static void write_default(const char *path)
{
    FILE *f = fopen(path, "w");
    if (!f)
        return;
    fprintf(f, "# QSTM: настройки. Формат: параметр = значение.\n"
               "# Комментарии — только на отдельной строке (начинаются с #).\n"
               "# Пропущенные параметры принимают значения по умолчанию.\n");
    for (size_t i = 0; i < NOPTS; i++) {
        const Opt *o = &opts[i];
        if (i == 0 || (o->type == T_COLOR && opts[i - 1].type != T_COLOR))
            fputc('\n', f);
        const char *d = o->doc;
        while (*d) {
            const char *nl = strchr(d, '\n');
            int len = nl ? (int)(nl - d) : (int)strlen(d);
            fprintf(f, "# %.*s\n", len, d);
            d += len + (nl ? 1 : 0);
        }
        fprintf(f, "%s = ", o->key);
        switch (o->type) {
        case T_DOUBLE: fprintf(f, "%.2f", *(double *)o->ptr); break;
        case T_INT: fprintf(f, "%d", *(int *)o->ptr); break;
        case T_BOOL: fprintf(f, "%s", *(bool *)o->ptr ? "true" : "false"); break;
        case T_STR: fprintf(f, "%s", (char *)o->ptr); break;
        case T_COLOR: fprintf(f, "#%06x", (unsigned)*(uint32_t *)o->ptr); break;
        }
        fputc('\n', f);
    }
    fclose(f);
}

static void ensure_dir(const char *p)
{
    if (mkdir(p, 0755) && errno != EEXIST)
        return;
}

void config_load(void)
{
    defaults();
    const char *xdg = getenv("XDG_CONFIG_HOME"), *home = getenv("HOME");
    char base[512], dir[600], path[700];
    if (xdg && xdg[0] == '/')
        snprintf(base, sizeof base, "%s", xdg);
    else if (home && *home)
        snprintf(base, sizeof base, "%s/.config", home);
    else
        return;
    snprintf(dir, sizeof dir, "%s/QSTM", base);
    snprintf(path, sizeof path, "%s/config.conf", dir);

    FILE *f = fopen(path, "r");
    if (!f) {
        if (errno == ENOENT) {
            ensure_dir(base);
            ensure_dir(dir);
            write_default(path);
        }
        return;
    }
    char line[1024];
    int ln = 0;
    while (fgets(line, sizeof line, f)) {
        ln++;
        char *s = trim(line);
        if (!*s || *s == '#' || *s == ';')
            continue;
        char *eq = strchr(s, '=');
        if (!eq) {
            config_warn("config.conf, строка %d: ожидается «параметр = значение».", ln);
            continue;
        }
        *eq = 0;
        char *k = trim(s), *v = trim(eq + 1);
        size_t i;
        for (i = 0; i < NOPTS; i++)
            if (!strcmp(k, opts[i].key))
                break;
        if (i == NOPTS)
            config_warn("config.conf, строка %d: неизвестный параметр «%s».", ln, k);
        else {
            if (opts[i].type != T_STR) { /* inline comment: " # ..." after the value */
                for (char *c = v + (*v == '#'); *c; c++)
                    if (*c == '#' && c > v && isspace((unsigned char)c[-1])) {
                        *c = 0;
                        v = trim(v);
                        break;
                    }
            }
            if (!parse_value(&opts[i], v))
                config_warn("config.conf, строка %d: недопустимое значение «%s» для «%s» (значение по умолчанию).",
                            ln, v, k);
        }
    }
    fclose(f);
}
