#include "proc/proc.h"
#include <errno.h>
#include <fcntl.h>
#include <kvm.h>
#include <limits.h>
#include <pwd.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/param.h>
#include <sys/proc.h>
#include <sys/sysctl.h>
#include <sys/types.h>
#include <sys/user.h>
#include <unistd.h>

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

static char state_letter(int stat)
{
    switch (stat) {
    case SIDL: return 'I';
    case SRUN: return 'R';
    case SSLEEP: return 'S';
    case SSTOP: return 'T';
    case SZOMB: return 'Z';
    case SWAIT: return 'W';
    case SLOCK: return 'L';
    default: return '?';
    }
}

long proc_list(Proc **out, size_t *cap)
{
    char errbuf[_POSIX2_LINE_MAX];
    kvm_t *kd = kvm_openfiles(NULL, "/dev/null", NULL, O_RDONLY, errbuf);
    if (!kd) {
        errno = EIO;
        return -1;
    }

    int cnt = 0;
    struct kinfo_proc *kp = kvm_getprocs(kd, KERN_PROC_PROC, 0, &cnt);
    if (!kp || cnt < 0) {
        kvm_close(kd);
        errno = EIO;
        return -1;
    }

    long page_kb = sysconf(_SC_PAGESIZE) / 1024;
    if (page_kb < 1)
        page_kb = 4;

    if ((size_t)cnt > *cap) {
        size_t ncap = (size_t)cnt + 64;
        Proc *nv = realloc(*out, ncap * sizeof **out);
        if (!nv) {
            kvm_close(kd);
            errno = ENOMEM;
            return -1;
        }
        *out = nv;
        *cap = ncap;
    }

    size_t n = 0;
    for (int i = 0; i < cnt; i++) {
        struct kinfo_proc *ki = &kp[i];
        Proc *p = &(*out)[n];
        memset(p, 0, sizeof *p);

        p->pid = ki->ki_pid;
        p->ppid = ki->ki_ppid;
        p->uid = ki->ki_uid;
        p->nice = ki->ki_nice;
        p->nthreads = ki->ki_numthreads;
        p->state = state_letter(ki->ki_stat);
        p->rss_kb = (unsigned long)ki->ki_rssize * (unsigned long)page_kb;
        p->vsz_kb = (unsigned long)(ki->ki_size / 1024);
        /* ki_runtime: accumulated CPU run time in microseconds */
        p->cpu_time_us = (unsigned long long)ki->ki_runtime;

        uid_name(p->uid, p->user, sizeof p->user);

        char **argv = kvm_getargv(kd, ki, 0);
        if (argv && argv[0]) {
            char buf[1024];
            buf[0] = 0;
            size_t len = 0;
            for (int a = 0; argv[a] && len + 2 < sizeof buf; a++) {
                int w = snprintf(buf + len, sizeof buf - len, "%s%s", a ? " " : "", argv[a]);
                if (w < 0)
                    break;
                len += (size_t)w;
            }
            snprintf(p->comm, sizeof p->comm, "%s", buf);
        } else {
            snprintf(p->comm, sizeof p->comm, "[%s]", ki->ki_comm);
        }
        n++;
    }
    kvm_close(kd);
    return (long)n;
}
