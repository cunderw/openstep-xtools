/* nxcompat stdlib.h: NeXT stdlib.h plus C99/POSIX functions (implemented in nxcompat). */
#ifndef NXCOMPAT_STDLIB_H
#define NXCOMPAT_STDLIB_H
#include_next <stdlib.h>
long long strtoll(const char *, char **, int);
unsigned long long strtoull(const char *, char **, int);
long long atoll(const char *);
long long llabs(long long);
float strtof(const char *, char **);
int setenv(const char *, const char *, int);
int unsetenv(const char *);
char *realpath(const char *, char *);
int mkstemp(char *);
char *mkdtemp(char *);
void _Exit(int);
#define alloca __builtin_alloca
#endif
