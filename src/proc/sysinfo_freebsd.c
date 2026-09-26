#include "proc/sysinfo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sysctl.h>
#include <sys/types.h>
#include <unistd.h>

static unsigned long long sysctl_u64(const char *name)
{
    uint64_t v = 0;
    size_t len = sizeof v;
    if (sysctlbyname(name, &v, &len, NULL, 0) != 0)
        return 0;
    if (len == sizeof(uint32_t))
        return *(uint32_t *)&v;
    return v;
}

int sysinfo_get(SysInfo *si)
{
    memset(si, 0, sizeof *si);

    getloadavg(si->loadavg, 3);

    unsigned long long physmem = sysctl_u64("hw.physmem");
    si->mem_total_kb = physmem / 1024;

    unsigned long long pagesize = (unsigned long long)sysconf(_SC_PAGESIZE);
    unsigned long long free_pages = sysctl_u64("vm.stats.vm.v_free_count");
    unsigned long long inactive_pages = sysctl_u64("vm.stats.vm.v_inactive_count");
    unsigned long long cache_pages = sysctl_u64("vm.stats.vm.v_cache_count");
    si->mem_avail_kb = (free_pages + inactive_pages + cache_pages) * pagesize / 1024;

    long n = sysconf(_SC_NPROCESSORS_ONLN);
    si->ncpu = n > 0 ? (int)n : 1;
    return 0;
}
