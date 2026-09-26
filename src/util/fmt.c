#include "util/fmt.h"
#include <stdio.h>

void human_kib(unsigned long kib, char *out, size_t n)
{
    static const char *u[] = {"КБ", "МБ", "ГБ", "ТБ"};
    double v = (double)kib;
    int i = 0;
    while (v >= 1024.0 && i < 3) {
        v /= 1024.0;
        i++;
    }
    if (i == 0)
        snprintf(out, n, "%lu %s", kib, u[0]);
    else
        snprintf(out, n, "%.1f %s", v, u[i]);
}

void fmt_cpu_time(unsigned long long us, char *out, size_t n)
{
    unsigned long long secs = us / 1000000ULL;
    unsigned long long h = secs / 3600, m = (secs % 3600) / 60, s = secs % 60;
    if (h)
        snprintf(out, n, "%llu:%02llu:%02llu", h, m, s);
    else
        snprintf(out, n, "%llu:%02llu", m, s);
}

void fmt_pct(double v, char *out, size_t n)
{
    if (v < 0)
        v = 0;
    if (v > 999.9)
        v = 999.9;
    snprintf(out, n, "%.1f", v);
}
