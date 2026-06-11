#ifndef _DIRENT_H
#define _DIRENT_H
struct dirent { char d_name[256]; };
typedef struct { int __fd; } DIR;
static inline DIR *opendir(const char *n) { (void)n; return (DIR*)0; }
static inline struct dirent *readdir(DIR *d) { (void)d; return (struct dirent*)0; }
static inline int closedir(DIR *d) { (void)d; return 0; }
#endif
