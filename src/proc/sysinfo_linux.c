#include "proc/sysinfo.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static unsigned long long meminfo_field(FILE *f, const char *key)
{
    char line[256];
    rewind(f);
    size_t klen = strlen(key);
    while (fgets(line, sizeof line, f))
        if (!strncmp(line, key, klen)) {
            unsigned long long v = 0;
            sscanf(line + klen, "%llu", &v);
            return v;
        }
    return 0;
}

int sysinfo_get(SysInfo *si)
{
    memset(si, 0, sizeof *si);

    FILE *f = fopen("/proc/loadavg", "r");
    if (f) {
        if (fscanf(f, "%lf %lf %lf", &si->loadavg[0], &si->loadavg[1], &si->loadavg[2]) != 3)
            memset(si->loadavg, 0, sizeof si->loadavg);
        fclose(f);
    }

    f = fopen("/proc/meminfo", "r");
    if (f) {
        si->mem_total_kb = meminfo_field(f, "MemTotal:");
        si->mem_avail_kb = meminfo_field(f, "MemAvailable:");
        fclose(f);
    }

    long n = sysconf(_SC_NPROCESSORS_ONLN);
    si->ncpu = n > 0 ? (int)n : 1;
    return 0;
}
