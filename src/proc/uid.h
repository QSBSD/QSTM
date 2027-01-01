#ifndef QSTM_UID_H
#define QSTM_UID_H

#include <stddef.h>
#include <sys/types.h>

/* user name for uid, or the number itself if unknown (cached) */
void uid_name(uid_t uid, char *out, size_t n);

#endif
