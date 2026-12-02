/* nxcompat.c: C99/POSIX functions that the OPENSTEP 4.2 System framework does not supply. */
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <poll.h>
#include <dlfcn.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/ioctl.h>
#include <sys/termios.h>
#include <sys/resource.h>
#include <dirent.h>

#undef snprintf
#undef vsnprintf
#undef sprintf
#undef vsprintf
#undef printf
#undef vprintf
#undef fprintf
#undef vfprintf

#define STB_SPRINTF_IMPLEMENTATION
#define STB_SPRINTF_NOUNALIGNED
#include "../../third_party/stb/deprecated/stb_sprintf.h"

/* ---- printf family ---- */

int nx_vsnprintf(char *buf, size_t n, const char *fmt, va_list ap)
{
    return stbsp_vsnprintf(buf, (int)(n > 0x7fffffff ? 0x7fffffff : n), fmt, ap);
}

int nx_snprintf(char *buf, size_t n, const char *fmt, ...)
{
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = nx_vsnprintf(buf, n, fmt, ap);
    va_end(ap);
    return r;
}

int nx_vsprintf(char *buf, const char *fmt, va_list ap)
{
    return stbsp_vsprintf(buf, fmt, ap);
}

int nx_sprintf(char *buf, const char *fmt, ...)
{
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = stbsp_vsprintf(buf, fmt, ap);
    va_end(ap);
    return r;
}

int nx_vfprintf(FILE *f, const char *fmt, va_list ap)
{
    char small[512], *p = small;
    va_list cp;
    int n;
    va_copy(cp, ap);
    n = stbsp_vsnprintf(small, sizeof small, fmt, ap);
    if (n >= (int)sizeof small) {
        p = malloc(n + 1);
        if (!p) { va_end(cp); return -1; }
        stbsp_vsnprintf(p, n + 1, fmt, cp);
    }
    va_end(cp);
    if (n > 0 && fwrite(p, 1, n, f) != (size_t)n)
        n = -1;
    if (p != small)
        free(p);
    return n;
}

int nx_fprintf(FILE *f, const char *fmt, ...)
{
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = nx_vfprintf(f, fmt, ap);
    va_end(ap);
    return r;
}

int nx_vprintf(const char *fmt, va_list ap)
{
    return nx_vfprintf(stdout, fmt, ap);
}

int nx_printf(const char *fmt, ...)
{
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = nx_vfprintf(stdout, fmt, ap);
    va_end(ap);
    return r;
}

/* The memory helpers that clang calls on Darwin targets (__bzero, memset_pattern16) are in nxrt.c. */

/* ---- time ---- */

int clock_gettime(clockid_t id, struct timespec *ts)
{
    struct timeval tv;
    (void)id;
    if (gettimeofday(&tv, NULL) < 0)
        return -1;
    ts->tv_sec = tv.tv_sec;
    ts->tv_nsec = tv.tv_usec * 1000;
    return 0;
}

int nanosleep(const struct timespec *req, struct timespec *rem)
{
    struct timeval tv;
    tv.tv_sec = req->tv_sec;
    tv.tv_usec = req->tv_nsec / 1000;
    if (rem) { rem->tv_sec = 0; rem->tv_nsec = 0; }
    return select(0, NULL, NULL, NULL, &tv);
}

struct tm *localtime_r(const time_t *t, struct tm *out)
{
    struct tm *r = localtime(t);
    if (!r) return NULL;
    *out = *r;
    return out;
}

struct tm *gmtime_r(const time_t *t, struct tm *out)
{
    struct tm *r = gmtime(t);
    if (!r) return NULL;
    *out = *r;
    return out;
}

/* ---- poll on top of select ---- */

int poll(struct pollfd *fds, nfds_t n, int timeout)
{
    fd_set r, w, e;
    struct timeval tv, *tp = NULL;
    int maxfd = -1, i, cnt;
    FD_ZERO(&r); FD_ZERO(&w); FD_ZERO(&e);
    for (i = 0; i < (int)n; i++) {
        int fd = fds[i].fd;
        fds[i].revents = 0;
        if (fd < 0) continue;
        if (fds[i].events & (POLLIN | POLLPRI)) FD_SET(fd, &r);
        if (fds[i].events & POLLOUT) FD_SET(fd, &w);
        FD_SET(fd, &e);
        if (fd > maxfd) maxfd = fd;
    }
    if (timeout >= 0) {
        tv.tv_sec = timeout / 1000;
        tv.tv_usec = (timeout % 1000) * 1000;
        tp = &tv;
    }
    cnt = select(maxfd + 1, &r, &w, &e, tp);
    if (cnt <= 0)
        return cnt;
    cnt = 0;
    for (i = 0; i < (int)n; i++) {
        int fd = fds[i].fd;
        if (fd < 0) continue;
        if (FD_ISSET(fd, &r)) fds[i].revents |= POLLIN;
        if (FD_ISSET(fd, &w)) fds[i].revents |= POLLOUT;
        if (FD_ISSET(fd, &e)) fds[i].revents |= POLLERR;
        if (fds[i].revents) cnt++;
    }
    return cnt;
}

/* ---- dynamic loading: not supported ---- */

void *dlopen(const char *p, int f) { (void)p; (void)f; return NULL; }
void *dlsym(void *h, const char *s) { (void)h; (void)s; return NULL; }
int dlclose(void *h) { (void)h; return 0; }
char *dlerror(void) { return "dynamic loading is not supported on OPENSTEP"; }

/* ---- files and processes ---- */

extern char *getwd(char *);

char *getcwd(char *buf, size_t size)
{
    char tmp[1024];
    if (!getwd(tmp)) { errno = ENOENT; return NULL; }
    if (!buf) {
        buf = malloc(size ? size : strlen(tmp) + 1);
        if (!buf) return NULL;
        if (!size) size = strlen(tmp) + 1;
    }
    if (strlen(tmp) + 1 > size) { errno = ERANGE; return NULL; }
    strcpy(buf, tmp);
    return buf;
}

char *mkdtemp(char *tmpl)
{
    extern char *mktemp(char *);
    if (!mktemp(tmpl) || mkdir(tmpl, 0700) < 0)
        return NULL;
    return tmpl;
}

extern int wait4(int, int *, int, struct rusage *);

pid_t waitpid(pid_t pid, int *status, int options)
{
    return wait4(pid, status, options, NULL);
}

long sysconf(int name)
{
    extern int getdtablesize(void);
    switch (name) {
    case _SC_OPEN_MAX: return getdtablesize();
    case _SC_CLK_TCK: return 64;
    default: errno = EINVAL; return -1;
    }
}

/* POSIX remove(): rmdir() for a directory, unlink() for anything else.
   OPENSTEP libc remove() only unlinks, so fs.rmdirSync failed with EPERM. */
int nx_remove(const char *path)
{
    struct stat st;
    if (lstat(path, &st) == 0 && S_ISDIR(st.st_mode))
        return rmdir(path);
    return unlink(path);
}

int tcgetattr(int fd, struct termios *t)
{
    return ioctl(fd, TIOCGETA, t);
}

int tcsetattr(int fd, int act, const struct termios *t)
{
    unsigned long req = act == TCSANOW ? TIOCSETA : act == TCSADRAIN ? TIOCSETAW : TIOCSETAF;
    return ioctl(fd, req, (void *)t);
}

/* ---- environment ---- */

extern char **environ;

int setenv(const char *name, const char *value, int overwrite)
{
    size_t nl = strlen(name), i, n = 0;
    char *s;
    if (!*name || strchr(name, '=')) { errno = EINVAL; return -1; }
    for (i = 0; environ[i]; i++) {
        if (!strncmp(environ[i], name, nl) && environ[i][nl] == '=') {
            if (!overwrite) return 0;
            break;
        }
    }
    s = malloc(nl + strlen(value) + 2);
    if (!s) return -1;
    strcpy(s, name); s[nl] = '='; strcpy(s + nl + 1, value);
    if (environ[i]) { environ[i] = s; return 0; }
    for (n = 0; environ[n]; n++) {}
    {
        char **e = malloc((n + 2) * sizeof *e);
        if (!e) { free(s); return -1; }
        memcpy(e, environ, n * sizeof *e);
        e[n] = s; e[n + 1] = NULL;
        environ = e;
    }
    return 0;
}

int unsetenv(const char *name)
{
    size_t nl = strlen(name), i, j;
    for (i = j = 0; environ[i]; i++) {
        if (!strncmp(environ[i], name, nl) && environ[i][nl] == '=')
            continue;
        environ[j++] = environ[i];
    }
    environ[j] = NULL;
    return 0;
}

/* ---- 64-bit string conversion ---- */

unsigned long long strtoull(const char *s, char **end, int base)
{
    unsigned long long v = 0;
    const char *p = s;
    while (*p == ' ' || (*p >= '\t' && *p <= '\r')) p++;
    if (*p == '+') p++;
    if ((base == 0 || base == 16) && p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) { p += 2; base = 16; }
    else if (base == 0 && p[0] == '0') base = 8;
    else if (base == 0) base = 10;
    for (;; p++) {
        int d = *p >= '0' && *p <= '9' ? *p - '0' : *p >= 'a' && *p <= 'z' ? *p - 'a' + 10 :
                *p >= 'A' && *p <= 'Z' ? *p - 'A' + 10 : 99;
        if (d >= base) break;
        v = v * base + d;
    }
    if (end) *end = (char *)p;
    return v;
}

long long strtoll(const char *s, char **end, int base)
{
    const char *p = s;
    int neg = 0;
    while (*p == ' ' || (*p >= '\t' && *p <= '\r')) p++;
    if (*p == '-') { neg = 1; p++; }
    {
        long long v = (long long)strtoull(p, end, base);
        return neg ? -v : v;
    }
}

long long atoll(const char *s) { return strtoll(s, NULL, 10); }
long long llabs(long long v) { return v < 0 ? -v : v; }
float strtof(const char *s, char **e) { return (float)strtod(s, e); }
void _Exit(int c) { _exit(c); }

/* ---- fenv: no exception flags are tracked (used only by musl fma) ---- */
int feclearexcept(int e) { (void)e; return 0; }
int fetestexcept(int e) { (void)e; return 0; }
long double sqrtl(long double x) { return __builtin_sqrtl(x); }

/* ---- readdir: struct direct (what libc returns) to struct dirent (what the headers say) ---- */

#undef readdir
struct nx_direct {                /* 4.3BSD layout from <sys/dir.h> */
    unsigned long d_fileno;
    unsigned short d_reclen;
    unsigned short d_namlen;
    char d_name[256];
};

struct dirent *nx_readdir(DIR *dirp)
{
    static struct dirent out;
    const struct nx_direct *d = (const struct nx_direct *)readdir(dirp);
    size_t n;
    if (!d)
        return NULL;
    n = d->d_namlen;
    if (n > sizeof out.d_name - 1)
        n = sizeof out.d_name - 1;
    out.d_off = 0;
    out.d_fileno = d->d_fileno;
    out.d_reclen = d->d_reclen;
    out.d_namlen = (unsigned short)n;
    memcpy(out.d_name, d->d_name, n);
    out.d_name[n] = 0;
    return &out;
}
