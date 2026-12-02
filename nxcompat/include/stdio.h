/* nxcompat stdio.h: NeXT stdio plus C99 printf family (stb_sprintf based, supports %lld). */
#ifndef NXCOMPAT_STDIO_H
#define NXCOMPAT_STDIO_H
#include <stdarg.h>
#include <stddef.h>
#include_next <stdio.h>
int nx_snprintf(char *, size_t, const char *, ...);
int nx_vsnprintf(char *, size_t, const char *, va_list);
int nx_sprintf(char *, const char *, ...);
int nx_vsprintf(char *, const char *, va_list);
int nx_printf(const char *, ...);
int nx_vprintf(const char *, va_list);
int nx_fprintf(FILE *, const char *, ...);
int nx_vfprintf(FILE *, const char *, va_list);
#define snprintf nx_snprintf
#define vsnprintf nx_vsnprintf
#define sprintf nx_sprintf
#define vsprintf nx_vsprintf
#define printf nx_printf
#define vprintf nx_vprintf
#define fprintf nx_fprintf
#define vfprintf nx_vfprintf
/* OPENSTEP remove() is unlink() only and fails on a directory. nx_remove() follows POSIX. */
int nx_remove(const char *);
#define remove nx_remove
#endif
