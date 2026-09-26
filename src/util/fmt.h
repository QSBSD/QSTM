#ifndef QSTM_FMT_H
#define QSTM_FMT_H

#include <stddef.h>

void human_kib(unsigned long kib, char *out, size_t n);   /* e.g. "12.3 МБ" */
void fmt_cpu_time(unsigned long long us, char *out, size_t n); /* "H:MM:SS" or "MM:SS" */
void fmt_pct(double v, char *out, size_t n);               /* "12.3" */
#endif
