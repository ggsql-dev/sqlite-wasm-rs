#ifndef _UNISTD_H
#define _UNISTD_H
#include <stddef.h>
#include <sys/types.h>

#define isatty(fd) 0
#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2

#define F_OK 0
#define R_OK 4
#define W_OK 2
#define X_OK 1

static inline int getpid(void) { return 1; }
static inline unsigned int sleep(unsigned int s) { (void)s; return 0; }
static inline int usleep(unsigned us) { (void)us; return 0; }
static inline int access(const char *p, int m) { (void)p; (void)m; return -1; }
static inline int unlink(const char *p) { (void)p; return -1; }
static inline int rmdir(const char *p) { (void)p; return -1; }
static inline int mkdir(const char *p, unsigned m) { (void)p; (void)m; return -1; }
static inline ssize_t read(int fd, void *buf, size_t n) { (void)fd; (void)buf; (void)n; return -1; }
static inline ssize_t write(int fd, const void *buf, size_t n) { (void)fd; (void)buf; (void)n; return (ssize_t)n; }
static inline int close(int fd) { (void)fd; return 0; }

#endif
