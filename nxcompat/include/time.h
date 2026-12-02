/* nxcompat time.h: NeXT time.h plus struct timespec and clock_gettime. */
#ifndef NXCOMPAT_TIME_H
#define NXCOMPAT_TIME_H
#include_next <time.h>
#include <sys/types.h>
#ifndef NXCOMPAT_TIMESPEC
#define NXCOMPAT_TIMESPEC
struct timespec { time_t tv_sec; long tv_nsec; };
#endif
typedef int clockid_t;
#define CLOCK_REALTIME 0
#define CLOCK_MONOTONIC 1
#ifndef CLOCKS_PER_SEC
#define CLOCKS_PER_SEC 64
#endif
int clock_gettime(clockid_t, struct timespec *);
int nanosleep(const struct timespec *, struct timespec *);
struct tm *gmtime_r(const time_t *, struct tm *);
struct tm *localtime_r(const time_t *, struct tm *);
#endif
