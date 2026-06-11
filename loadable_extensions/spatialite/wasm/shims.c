/* Link-level libc shim for the mod_spatialite extension.
 *
 * The extension is built WITHOUT shim/wasm-shim.h, so every libc name is
 * resolved at link time. This file:
 *   - forwards real C names to the host's rust_sqlite_wasm_* exports,
 *   - provides real implementations of libc functions the host doesn't export,
 *   - provides compiler-rt builtins (soft-float, 128-bit int, complex div),
 *   - and stubs out functionality wasm genuinely lacks (no filesystem, no real
 *     stdio, no KML/libxml2).
 */

#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <ctype.h>
#include <locale.h>

/* Imported from the JS host — throws a descriptive JS error and traps. */
__attribute__((import_module("env"), import_name("__ext_trap")))
void __ext_trap(int code);

/* ---- host rust_sqlite_wasm_* primitives ---- */
int rust_sqlite_wasm_strcmp(const char *, const char *);
char *rust_sqlite_wasm_strcpy(char *, const char *);
size_t rust_sqlite_wasm_strlen(const char *);
int rust_sqlite_wasm_strncmp(const char *, const char *, size_t);
char *rust_sqlite_wasm_strchr(const char *, int);
char *rust_sqlite_wasm_strcat(char *, const char *);
int rust_sqlite_wasm_atoi(const char *);
long rust_sqlite_wasm_strtol(const char *, char **, int);
void *rust_sqlite_wasm_malloc(size_t);
void rust_sqlite_wasm_free(void *);
void *rust_sqlite_wasm_realloc(void *, size_t);
void *rust_sqlite_wasm_calloc(size_t, size_t);
double rust_sqlite_wasm_strtod(const char *, char **);
void *rust_sqlite_wasm_bsearch(const void *, const void *, size_t, size_t, int(*)(const void*,const void*));
void rust_sqlite_wasm_qsort(void *, size_t, size_t, int(*)(const void*,const void*));
void *rust_sqlite_wasm_localtime(const long long *);
int *rust_sqlite_wasm_errno_location(void);
int rust_sqlite_wasm_getentropy(void *, size_t);

/* ---- forwarders to the host ---- */
int strcmp(const char *l, const char *r) { return rust_sqlite_wasm_strcmp(l, r); }
char *strcpy(char *d, const char *s) { return rust_sqlite_wasm_strcpy(d, s); }
size_t strlen(const char *s) { return rust_sqlite_wasm_strlen(s); }
int strncmp(const char *l, const char *r, size_t n) { return rust_sqlite_wasm_strncmp(l, r, n); }
char *strchr(const char *s, int c) { return rust_sqlite_wasm_strchr(s, c); }
char *strcat(char *d, const char *s) { return rust_sqlite_wasm_strcat(d, s); }
int atoi(const char *s) { return rust_sqlite_wasm_atoi(s); }
double strtod(const char *s, char **p) { return rust_sqlite_wasm_strtod(s, p); }
long strtol(const char *s, char **p, int b) { return rust_sqlite_wasm_strtol(s, p, b); }
void *malloc(size_t s) { return rust_sqlite_wasm_malloc(s); }
void free(void *p) { rust_sqlite_wasm_free(p); }
void *realloc(void *p, size_t s) { return rust_sqlite_wasm_realloc(p, s); }
void *calloc(size_t n, size_t s) { return rust_sqlite_wasm_calloc(n, s); }
void *bsearch(const void *k, const void *b, size_t n, size_t w, int(*c)(const void*,const void*)) { return rust_sqlite_wasm_bsearch(k, b, n, w, c); }
void qsort(void *b, size_t n, size_t w, int(*c)(const void*,const void*)) { rust_sqlite_wasm_qsort(b, n, w, c); }
int *__errno_location(void) { return rust_sqlite_wasm_errno_location(); }
struct tm *localtime(const time_t *t) { return (struct tm *)rust_sqlite_wasm_localtime((const long long *)t); }

/* sqrt maps to the f64.sqrt instruction (not a libcall, so no recursion).
   atof is the no-endptr strtod. */
double sqrt(double x) { return __builtin_sqrt(x); }
double atof(const char *s) { return strtod(s, (char **)0); }

/* abort/__assert_fail trap into the JS host. */
void abort(void) { __ext_trap(1); __builtin_unreachable(); }
void __assert_fail(const char *e, const char *f, int l, const char *fn) {
    (void)e; (void)f; (void)l; (void)fn; __ext_trap(2); __builtin_unreachable();
}

/* ---- real (v)snprintf/sprintf via printf.c (float-capable, locale-independent) ---- */
int vsnprintf_(char *s, size_t n, const char *fmt, __builtin_va_list ap);
int snprintf(char *s, size_t n, const char *fmt, ...) {
    __builtin_va_list ap; __builtin_va_start(ap, fmt);
    int r = vsnprintf_(s, n, fmt, ap); __builtin_va_end(ap); return r;
}
int vsnprintf(char *s, size_t n, const char *fmt, __builtin_va_list ap) { return vsnprintf_(s, n, fmt, ap); }
int sprintf(char *s, const char *fmt, ...) {
    __builtin_va_list ap; __builtin_va_start(ap, fmt);
    int r = vsnprintf_(s, 0x7fffffff, fmt, ap); __builtin_va_end(ap); return r;
}

/* ---- numeric parsing (on the host-forwarding strtod/strtol above) ---- */
long long atoll(const char *s) {
    long long v = 0; int neg = 0;
    while (*s == ' ') s++;
    if (*s == '-') { neg = 1; s++; } else if (*s == '+') s++;
    while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); s++; }
    return neg ? -v : v;
}
float strtof(const char *s, char **p) { return (float)strtod(s, p); }
long double strtold(const char *s, char **p) { return (long double)strtod(s, p); }
double strtod_l(const char *s, char **p, void *l) { (void)l; return strtod(s, p); }
float strtof_l(const char *s, char **p, void *l) { (void)l; return (float)strtod(s, p); }
long double strtold_l(const char *s, char **p, void *l) { (void)l; return (long double)strtod(s, p); }
long long strtoll(const char *s, char **p, int b) { return (long long)strtol(s, p, b); }
unsigned long strtoul(const char *s, char **p, int b) { return (unsigned long)strtol(s, p, b); }
unsigned long long strtoull(const char *s, char **p, int b) { return (unsigned long long)strtol(s, p, b); }

/* ---- string ---- */
char *strstr(const char *h, const char *n) {
    if (!*n) return (char *)h;
    for (; *h; h++) { const char *a = h, *b = n; while (*a && *b && *a == *b) { a++; b++; } if (!*b) return (char *)h; }
    return (void *)0;
}
int strcasecmp(const char *l, const char *r) {
    for (; *l && *r; l++, r++) { int d = (*l | 32) - (*r | 32); if (d) return d; }
    return *(unsigned char *)l - *(unsigned char *)r;
}
int strncasecmp(const char *l, const char *r, size_t n) {
    for (; n && *l && *r; l++, r++, n--) { int d = (*l | 32) - (*r | 32); if (d) return d; }
    return n ? (*(unsigned char *)l - *(unsigned char *)r) : 0;
}
int memcmp(const void *vl, const void *vr, size_t n) {
    const unsigned char *l = vl, *r = vr;
    for (; n && *l == *r; n--, l++, r++); return n ? *l - *r : 0;
}
int strcoll_l(const char *l, const char *r, void *loc) { (void)loc; return strcasecmp(l, r); }
size_t strxfrm_l(char *d, const char *s, size_t n, void *loc) {
    (void)loc; size_t l = 0; while (s[l]) l++;
    if (d && n) { size_t c = l < n - 1 ? l : n - 1; for (size_t i = 0; i < c; i++) d[i] = s[i]; d[c] = 0; }
    return l;
}

#undef isspace
int isspace(int c) { return c == ' ' || (unsigned)c - '\t' < 5; }
#undef isgraph
int isgraph(int c) { return (unsigned)c - 0x21 < 0x5e; }
#undef isalpha
int isalpha(int c) { return ((unsigned)c | 32) - 'a' < 26; }
#undef isdigit
int isdigit(int c) { return (unsigned)c - '0' < 10; }
#undef islower
int islower(int c) { return (unsigned)c - 'a' < 26; }
#undef isupper
int isupper(int c) { return (unsigned)c - 'A' < 26; }
#undef isprint
int isprint(int c) { return (unsigned)c - 0x20 < 0x5f; }
int isalnum(int c) { return isalpha(c) || isdigit(c); }
int isblank(int c) { return c == ' ' || c == '\t'; }
int iscntrl(int c) { return (unsigned)c < 0x20 || c == 0x7f; }
int ispunct(int c) { return isgraph(c) && !isalnum(c); }
int isxdigit(int c) { return isdigit(c) || ((unsigned)c | 32) - 'a' < 6; }
int tolower(int c) { return isupper(c) ? c | 0x20 : c; }
int toupper(int c) { return islower(c) ? c & 0x5f : c; }
int isalnum_l(int c, locale_t l) { (void)l; return isalnum(c); }
int isalpha_l(int c, locale_t l) { (void)l; return isalpha(c); }
int isblank_l(int c, locale_t l) { (void)l; return isblank(c); }
int iscntrl_l(int c, locale_t l) { (void)l; return iscntrl(c); }
int isdigit_l(int c, locale_t l) { (void)l; return isdigit(c); }
int isgraph_l(int c, locale_t l) { (void)l; return isgraph(c); }
int islower_l(int c, locale_t l) { (void)l; return islower(c); }
int isprint_l(int c, locale_t l) { (void)l; return isprint(c); }
int ispunct_l(int c, locale_t l) { (void)l; return ispunct(c); }
int isspace_l(int c, locale_t l) { (void)l; return isspace(c); }
int isupper_l(int c, locale_t l) { (void)l; return isupper(c); }
int isxdigit_l(int c, locale_t l) { (void)l; return isxdigit(c); }
int tolower_l(int c, locale_t l) { (void)l; return tolower(c); }
int toupper_l(int c, locale_t l) { (void)l; return toupper(c); }
#undef isascii
int isascii(int c) { return (unsigned)c < 128; }
#undef toascii
int toascii(int c) { return c & 0x7f; }

/* ---- math, on host libm primitives + wasm-instruction builtins ---- */
double sin(double); double cos(double); double tan(double); double asin(double);
double acos(double); double atan(double); double atan2(double, double);
double exp(double); double log(double); double pow(double, double); double fmod(double, double);
double sinh(double x) { double e = exp(x); return (e - 1.0/e) * 0.5; }
double cosh(double x) { double e = exp(x); return (e + 1.0/e) * 0.5; }
double cbrt(double x) { return x >= 0 ? pow(x, 1.0/3.0) : -pow(-x, 1.0/3.0); }
double hypot(double x, double y) { return __builtin_sqrt(x*x + y*y); }
double log10(double x) { return log(x) * 0.4342944819032518; }
double exp2(double x) { return pow(2.0, x); }
double fmin(double x, double y) { return x < y ? x : y; }
double fmax(double x, double y) { return x > y ? x : y; }
double remainder(double x, double y) { return x - __builtin_roundeven(x/y) * y; }
double remquo(double x, double y, int *q) { double r = remainder(x, y); if (q) *q = (int)(x/y); return r; }
double modf(double x, double *ip) { *ip = __builtin_trunc(x); return x - *ip; }
double frexp(double x, int *e) { if (x == 0) { *e = 0; return 0; } *e = (int)(__builtin_ceil(log(x < 0 ? -x : x) * 1.4426950408889634)) + 1; return x / pow(2.0, *e); }
double ldexp(double x, int e) { return x * pow(2.0, e); }
long long llround(double x) { return (long long)__builtin_round(x); }
int __fpclassify(double x) {
    union { double f; uint64_t i; } u = {x};
    int e = (u.i >> 52) & 0x7ff;
    if (!e) return u.i << 1 ? 3 : 2;
    if (e == 0x7ff) return (u.i << 12) ? 0 : 1;
    return 4;
}

/* ---- 128-bit float (long double) soft-float compiler-rt builtins ---- */
long double __extenddftf2(double a) { return (long double)a; }
double __trunctfdf2(long double a) { return (double)a; }
int __eqtf2(long double a, long double b) { return a != b; }
int __lttf2(long double a, long double b) { return a < b ? -1 : a > b ? 1 : 0; }
int __gttf2(long double a, long double b) { return a > b ? 1 : a == b ? 0 : -1; }
int __netf2(long double a, long double b) { return a != b; }
long double __addtf3(long double a, long double b) { return a + b; }
long double __subtf3(long double a, long double b) { return a - b; }
long double __multf3(long double a, long double b) { return a * b; }

/* 128-bit integer builtins (used by ryu d2s in GEOS and libc++).
 *
 * These MUST use the native __int128 calling convention so their wasm
 * signatures match the calls clang emits from __int128 code.
 *
 * All arithmetic is on 64-bit halves via a union (no 128-bit mul/shift, so no
 * recursion back into these builtins). */
typedef unsigned long long u64;
typedef union { unsigned __int128 v; struct { u64 lo, hi; } s; } u128u;

unsigned __int128 __multi3(unsigned __int128 a, unsigned __int128 b) {
    u128u ua, ub, ur;
    ua.v = a;
    ub.v = b;
    u64 al = (unsigned)(ua.s.lo), ah = ua.s.lo >> 32;
    u64 bl = (unsigned)(ub.s.lo), bh = ub.s.lo >> 32;
    u64 lo, hi, t;
    t = al * bl;
    lo = (unsigned)t;
    t = ah * bl + (t >> 32);
    lo |= (t & 0xFFFFFFFF) << 32;
    hi = t >> 32;
    t = al * bh + (unsigned)(lo >> 32);
    lo = (lo & 0xFFFFFFFF) | (t << 32);
    hi += (t >> 32) + ah * bh;
    hi += ua.s.lo * ub.s.hi + ua.s.hi * ub.s.lo;
    ur.s.lo = lo;
    ur.s.hi = hi;
    return ur.v;
}
unsigned __int128 __lshrti3(unsigned __int128 a, int b) {
    u128u ua, ur;
    ua.v = a;
    if (b == 0) return a;
    if (b >= 128) { ur.s.lo = 0; ur.s.hi = 0; }
    else if (b >= 64) { ur.s.lo = ua.s.hi >> (b - 64); ur.s.hi = 0; }
    else { ur.s.lo = (ua.s.lo >> b) | (ua.s.hi << (64 - b)); ur.s.hi = ua.s.hi >> b; }
    return ur.v;
}

/* complex double division */
typedef struct { double real, imag; } cdouble;
cdouble __divdc3(double a, double b, double c, double d) {
    double denom = c*c + d*d;
    cdouble r = { (a*c + b*d) / denom, (b*c - a*d) / denom };
    return r;
}

/* std::random_device (C++ mangled names) */
void *_ZNSt3__113random_deviceC2ERKNS_12basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEEE(void *t, void *s) { (void)s; return t; }
void *_ZNSt3__113random_deviceD1Ev(void *t) { return t; }
unsigned _ZNSt3__113random_deviceclEv(void *t) {
    unsigned v; (void)t;
    rust_sqlite_wasm_getentropy(&v, sizeof(v));
    return v;
}

/* ===================================================================
 * Stubs: functionality we lack. These deliberately do no real work.
 * =================================================================== */

/* stdio: no file I/O */
typedef struct FILE FILE;
static char _stderr_buf, _stdout_buf, _stdin_buf;
FILE *stderr = (FILE *)&_stderr_buf;
FILE *stdout = (FILE *)&_stdout_buf;
FILE *stdin = (FILE *)&_stdin_buf;
int printf(const char *fmt, ...) { (void)fmt; return 0; }
int fprintf(FILE *f, const char *fmt, ...) { (void)f; (void)fmt; return 0; }
int vfprintf(FILE *f, const char *fmt, __builtin_va_list ap) { (void)f; (void)fmt; (void)ap; return 0; }
int fputc(int c, FILE *f) { (void)c; (void)f; return c; }
int fputs(const char *s, FILE *f) { (void)s; (void)f; return 0; }
int putchar(int c) { (void)c; return c; }
int puts(const char *s) { (void)s; return 0; }
FILE *fopen(const char *path, const char *mode) { (void)path; (void)mode; return (void *)0; }
int fclose(FILE *f) { (void)f; return 0; }
size_t fread(void *p, size_t s, size_t n, FILE *f) { (void)p; (void)s; (void)n; (void)f; return 0; }
size_t fwrite(const void *p, size_t s, size_t n, FILE *f) { (void)p; (void)s; (void)n; (void)f; return n; }
int fseek(FILE *f, long off, int w) { (void)f; (void)off; (void)w; return -1; }
long ftell(FILE *f) { (void)f; return -1; }
int fflush(FILE *f) { (void)f; return 0; }
int ferror(FILE *f) { (void)f; return 0; }
void clearerr(FILE *f) { (void)f; }
int getc(FILE *f) { (void)f; return -1; }
int ungetc(int c, FILE *f) { (void)c; (void)f; return -1; }
void rewind(FILE *f) { (void)f; }
int vasprintf(char **s, const char *fmt, __builtin_va_list ap) { (void)fmt; (void)ap; if (s) *s = (void *)0; return -1; }
int vsscanf(const char *s, const char *fmt, __builtin_va_list ap) { (void)s; (void)fmt; (void)ap; return 0; }
int sscanf(const char *str, const char *fmt, ...) { (void)str; (void)fmt; return 0; }

/* stdlib */
char *getenv(const char *name) { (void)name; return (void *)0; }
void exit(int status) { __ext_trap(100 + status); __builtin_unreachable(); }
int rename(const char *o, const char *n) { (void)o; (void)n; return -1; }
void *aligned_alloc(size_t a, size_t s) { (void)a; return malloc(s); }

/* C++ runtime */
int __cxa_atexit(void (*func)(void *), void *arg, void *dso) { (void)func; (void)arg; (void)dso; return 0; }
char *__cxa_demangle(const char *m, char *b, size_t *n, int *s) { (void)m; (void)b; (void)n; if (s) *s = -2; return (void *)0; }

/* filesystem / locale */
int mkdir(const char *p, unsigned m) { (void)p; (void)m; return -1; }
size_t strftime_l(char *s, size_t n, const char *fmt, const struct tm *tm, locale_t loc) {
    (void)fmt; (void)tm; (void)loc; if (s && n) s[0] = 0; return 0;
}

/* time */
time_t time(time_t *t) { if (t) *t = 0; return 0; }
clock_t clock(void) { return 0; }

/* degenerate libc */
char *strerror(int e) { (void)e; return (char *)"unknown error"; }
double nextafter(double x, double y) { (void)y; return x; }

/* KML parsing (needs libxml2) */
void *gaiaParseKml(const unsigned char *kml) { (void)kml; return (void *)0; }
