#ifndef _SYS_STAT_H
#define _SYS_STAT_H
#include <stdint.h>
struct stat { int64_t st_size; uint32_t st_mode; };
#define S_ISREG(m) (((m) & 0170000) == 0100000)
static inline int stat(const char *p, struct stat *b) { (void)p; (void)b; return -1; }
static inline int fstat(int fd, struct stat *b) { (void)fd; (void)b; return -1; }
#endif
