#ifndef QSTM_PROC_H
#define QSTM_PROC_H

#include <stdbool.h>
#include <sys/types.h>

typedef struct {
    pid_t pid, ppid;
    uid_t uid;
    char user[32];
    char comm[256]; /* command line, or "[name]" for kernel threads */
    char state;     /* R, S, D, Z, T, ... (one letter, platform-normalized) */
    int nice;
    int nthreads;

    unsigned long long cpu_time_us; /* cumulative user+system CPU time, microseconds */
    unsigned long rss_kb;
    unsigned long vsz_kb;

    /* filled by the app after comparing two samples; not set by proc_list() */
    double cpu_pct;
    double mem_pct;
} Proc;

/*
 * Fills *out (realloc'd as needed, *cap tracks allocated element count) with
 * every process currently visible to this user. Returns the number of
 * processes filled, or -1 on failure (errno set).
 */
long proc_list(Proc **out, size_t *cap);

#endif
