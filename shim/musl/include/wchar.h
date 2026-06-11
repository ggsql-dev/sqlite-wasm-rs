#ifndef _WCHAR_H
#define _WCHAR_H
#include <stddef.h>
#define __NEED_FILE
#define __NEED_struct__IO_FILE
#define __NEED_wint_t
#define __NEED_wchar_t
#define __NEED_mbstate_t
#include <bits/alltypes.h>
#include <time.h>

#undef WEOF
#define WEOF 0xffffffffU
#define WCHAR_MIN 0
#define WCHAR_MAX 0x7fffffff

size_t wcslen(const wchar_t *s);
int wmemcmp(const wchar_t *l, const wchar_t *r, size_t n);
wchar_t *wmemcpy(wchar_t *d, const wchar_t *s, size_t n);
wchar_t *wmemset(wchar_t *d, wchar_t c, size_t n);
wchar_t *wmemmove(wchar_t *d, const wchar_t *s, size_t n);
size_t mbrtowc(wchar_t *wc, const char *s, size_t n, mbstate_t *st);
size_t wcrtomb(char *s, wchar_t wc, mbstate_t *st);
int wcscmp(const wchar_t *l, const wchar_t *r);
size_t mbrlen(const char *s, size_t n, mbstate_t *st);
int mbtowc(wchar_t *__restrict, const char *__restrict, size_t);
int wctomb(char *, wchar_t);
size_t mbstowcs(wchar_t *__restrict, const char *__restrict, size_t);
size_t wcstombs(char *__restrict, const wchar_t *__restrict, size_t);
int mbsinit(const mbstate_t *st);
int wcwidth(wchar_t);
size_t wcsrtombs(char *__restrict, const wchar_t **__restrict, size_t, mbstate_t *__restrict);
size_t mbsrtowcs(wchar_t *__restrict, const char **__restrict, size_t, mbstate_t *__restrict);
int swprintf(wchar_t *__restrict, size_t, const wchar_t *__restrict, ...);
int vswprintf(wchar_t *__restrict, size_t, const wchar_t *__restrict, __builtin_va_list);
long wcstol(const wchar_t *__restrict, wchar_t **__restrict, int);
unsigned long wcstoul(const wchar_t *__restrict, wchar_t **__restrict, int);
double wcstod(const wchar_t *__restrict, wchar_t **__restrict);
float wcstof(const wchar_t *__restrict, wchar_t **__restrict);
long double wcstold(const wchar_t *__restrict, wchar_t **__restrict);
long long wcstoll(const wchar_t *__restrict, wchar_t **__restrict, int);
unsigned long long wcstoull(const wchar_t *__restrict, wchar_t **__restrict, int);

#endif
