#ifndef _ICONV_H
#define _ICONV_H
#include <stddef.h>
typedef void *iconv_t;
static inline iconv_t iconv_open(const char *to, const char *from) { (void)to; (void)from; return (iconv_t)-1; }
static inline size_t iconv(iconv_t cd, char **inbuf, size_t *inleft, char **outbuf, size_t *outleft) { (void)cd; (void)inbuf; (void)inleft; (void)outbuf; (void)outleft; return (size_t)-1; }
static inline int iconv_close(iconv_t cd) { (void)cd; return 0; }
#endif
