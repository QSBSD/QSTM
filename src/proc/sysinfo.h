#ifndef QSTM_SYSINFO_H
#define QSTM_SYSINFO_H

typedef struct {
    double loadavg[3];
    unsigned long long mem_total_kb, mem_avail_kb;
    int ncpu;
} SysInfo;

/* Returns 0 on success. Fields that cannot be determined are left at 0. */
int sysinfo_get(SysInfo *si);

#endif
