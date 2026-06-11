#ifndef _SYS_TYPES_H
#define _SYS_TYPES_H
#include <stddef.h>
#include <stdint.h>
#define __NEED_ssize_t
#include <bits/alltypes.h>
typedef uint32_t uid_t;
typedef uint32_t gid_t;
typedef uint32_t mode_t;
typedef unsigned int nlink_t;
typedef unsigned int dev_t;
typedef unsigned int ino_t;
typedef int blksize_t;
typedef int blkcnt_t;
#ifndef __pid_t_defined
typedef int32_t pid_t;
#define __pid_t_defined
#endif
#endif
