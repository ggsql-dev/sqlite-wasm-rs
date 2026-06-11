#ifndef _WCTYPE_H
#define _WCTYPE_H
#define __NEED_wint_t
#include <bits/alltypes.h>
typedef unsigned long wctype_t;
typedef unsigned long wctrans_t;
#undef WEOF
#define WEOF 0xffffffffU
static inline int iswalpha(wint_t c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
static inline int iswdigit(wint_t c) { return c >= '0' && c <= '9'; }
static inline int iswspace(wint_t c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
static inline int iswupper(wint_t c) { return c >= 'A' && c <= 'Z'; }
static inline int iswlower(wint_t c) { return c >= 'a' && c <= 'z'; }
static inline int iswprint(wint_t c) { return c >= 0x20 && c < 0x7f; }
static inline wint_t towlower(wint_t c) { return iswupper(c) ? c | 0x20 : c; }
static inline wint_t towupper(wint_t c) { return iswlower(c) ? c & ~0x20 : c; }
static inline int iswcntrl(wint_t c) { return c < 0x20 || c == 0x7f; }
static inline int iswblank(wint_t c) { return c == ' ' || c == '\t'; }
static inline int iswpunct(wint_t c) { return iswprint(c) && !iswalpha(c) && !iswdigit(c) && !iswspace(c); }
static inline int iswxdigit(wint_t c) { return iswdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
static inline wctype_t wctype(const char *s) { (void)s; return 0; }
static inline int iswctype(wint_t c, wctype_t t) { (void)c; (void)t; return 0; }
static inline wctrans_t wctrans(const char *s) { (void)s; return 0; }
static inline wint_t towctrans(wint_t c, wctrans_t t) { (void)t; return c; }
#endif
