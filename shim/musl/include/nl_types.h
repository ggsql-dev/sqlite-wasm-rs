#ifndef _NL_TYPES_H
#define _NL_TYPES_H
typedef int nl_catd;
typedef int nl_item;
#define NL_SETD 1
#define NL_CAT_LOCALE 1
static inline nl_catd catopen(const char *n, int f) { (void)n; (void)f; return -1; }
static inline char *catgets(nl_catd c, int s, int m, const char *d) { (void)c; (void)s; (void)m; return (char*)d; }
static inline int catclose(nl_catd c) { (void)c; return 0; }
#endif
