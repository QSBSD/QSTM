#include "proc/uid.h"
#include <pwd.h>
#include <stdio.h>

/* Small uid -> name cache; /etc/passwd lookups are slow to repeat for every
 * process on every refresh. */
#define UCACHE_MAX 256
static struct {
    uid_t uid;
    char name[32];
} ucache[UCACHE_MAX];
static int ucache_n;

void uid_name(uid_t uid, char *out, size_t n)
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
