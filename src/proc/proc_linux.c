#include "proc/proc.h"
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <pwd.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Small uid -> name cache; /etc/passwd lookups are slow to repeat for every
 * process on every refresh. */
#define UCACHE_MAX 256
static struct {
    uid_t uid;
    char name[32];
} ucache[UCACHE_MAX];
static int ucache_n;

static void uid_name(uid_t uid, char *out, size_t n)
{
    for (int i = 0; i < ucache_n; i++)
        if (ucache[i].uid == uid) {
            snprintf(out, n, "%s", ucache[i].name);
            return;
        }
    struct passwd *pw = getpwuid(uid);
    if (pw && pw->pw_name[0])
        snprintf(out, n, "%s", pw->pw_name);
    else
        snprintf(out, n, "%u", (unsigned)uid);
    if (ucache_n < UCACHE_MAX) {
        ucache[ucache_n].uid = uid;
        snprintf(ucache[ucache_n].name, sizeof ucache[ucache_n].name, "%s", out);
        ucache_n++;
    }
}

static bool all_digits(const char *s)
{
    if (!*s)
        return false;
    for (; *s; s++)
        if (!isdigit((unsigned char)*s))
            return false;
    return true;
}

/* reads /proc/[pid]/cmdline (NUL-separated argv) into a single space-joined
 * string; returns false if empty (kernel thread or already gone). */
static bool read_cmdline(pid_t pid, char *out, size_t n)
{
    char path[64];
    snprintf(path, sizeof path, "/proc/%d/cmdline", (int)pid);
    FILE *f = fopen(path, "rb");
    if (!f)
        return false;
    size_t got = fread(out, 1, n - 1, f);
    fclose(f);
    if (!got)
        return false;
    out[got] = 0;
    for (size_t i = 0; i < got; i++)
        if (out[i] == 0)
            out[i] = (i + 1 < got) ? ' ' : 0;
    while (got > 0 && (out[got - 1] == ' ' || out[got - 1] == 0))
        out[--got] = 0;
    return got > 0;
}

static bool read_stat(pid_t pid, Proc *p, unsigned long long clk_tck)
{
    char path[64];
    snprintf(path, sizeof path, "/proc/%d/stat", (int)pid);
    FILE *f = fopen(path, "r");
    if (!f)
        return false;
    char buf[4096];
    size_t got = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    if (!got)
        return false;
    buf[got] = 0;

    char *lp = strchr(buf, '(');
    char *rp = strrchr(buf, ')');
    if (!lp || !rp || rp < lp)
        return false;
    size_t clen = (size_t)(rp - lp - 1);
    if (clen >= sizeof p->comm)
        clen = sizeof p->comm - 1;
    memcpy(p->comm, lp + 1, clen);
    p->comm[clen] = 0;

    char state;
    int ppid;
    long nice_v = 0, num_threads = 0;
    unsigned long utime = 0, stime = 0, vsize = 0;
    long rss_pages = 0;
    int matched = sscanf(rp + 2,
                          "%c %d %*d %*d %*d %*d %*u %*u %*u %*u %*u %lu %lu %*d %*d %*d %ld %ld %*d %*u %lu %ld",
                          &state, &ppid, &utime, &stime, &nice_v, &num_threads, &vsize, &rss_pages);
    if (matched < 8)
        return false;

    p->pid = pid;
    p->ppid = ppid;
    p->state = state;
    p->nice = (int)nice_v;
    p->nthreads = (int)num_threads;
    p->vsz_kb = vsize / 1024;
    long page_kb = sysconf(_SC_PAGESIZE) / 1024;
    if (page_kb < 1)
        page_kb = 4;
    p->rss_kb = (unsigned long)(rss_pages * page_kb);
    unsigned long long ticks = (unsigned long long)utime + stime;
    p->cpu_time_us = clk_tck ? ticks * 1000000ULL / clk_tck : 0;
    return true;
}

long proc_list(Proc **out, size_t *cap)
{
    DIR *d = opendir("/proc");
    if (!d)
        return -1;

    long clk_tck = sysconf(_SC_CLK_TCK);
    if (clk_tck < 1)
        clk_tck = 100;

    size_t n = 0;
    struct dirent *de;
    while ((de = readdir(d))) {
        if (!all_digits(de->d_name))
            continue;
        pid_t pid = (pid_t)atol(de->d_name);

        if (n >= *cap) {
            size_t ncap = *cap ? *cap * 2 : 256;
            Proc *nv = realloc(*out, ncap * sizeof **out);
            if (!nv)
                break;
            *out = nv;
            *cap = ncap;
        }
        Proc *p = &(*out)[n];
        memset(p, 0, sizeof *p);
        if (!read_stat(pid, p, (unsigned long long)clk_tck))
            continue;

        char path[64];
        struct stat st;
        snprintf(path, sizeof path, "/proc/%d", (int)pid);
        if (stat(path, &st) == 0) {
            p->uid = st.st_uid;
            uid_name(st.st_uid, p->user, sizeof p->user);
        } else {
            snprintf(p->user, sizeof p->user, "?");
        }

        char cmd[1024];
        if (read_cmdline(pid, cmd, sizeof cmd))
            snprintf(p->comm, sizeof p->comm, "%s", cmd);
        else {
            char tmp[280];
            snprintf(tmp, sizeof tmp, "[%s]", p->comm);
            snprintf(p->comm, sizeof p->comm, "%s", tmp);
        }
        n++;
    }
    closedir(d);
    return (long)n;
}
