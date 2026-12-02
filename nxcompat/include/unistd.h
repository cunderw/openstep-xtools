/* nxcompat unistd.h: NeXT unistd.h plus BSD/POSIX calls that it leaves out. */
#ifndef NXCOMPAT_UNISTD_H
#define NXCOMPAT_UNISTD_H
#include_next <unistd.h>
#include <sys/types.h>
#include <sys/time.h>
int select(int, fd_set *, fd_set *, fd_set *, struct timeval *);
void bzero(void *, size_t);
extern char **environ;
int ioctl(int, unsigned long, ...);
int isatty(int);
int fsync(int);
int ftruncate(int, off_t);
int truncate(const char *, off_t);
int symlink(const char *, const char *);
int readlink(const char *, char *, int);
int gethostname(char *, int);
int usleep(unsigned int);
int getpagesize(void);
int lstat();
int setgroups(int, const gid_t *);
#endif
