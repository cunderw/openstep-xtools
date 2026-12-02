/* nxcompat dirent.h: readdir() that returns the POSIX struct dirent.
 *
 * The headers declare struct dirent with d_off first (d_name at offset 12), but the
 * System framework's readdir() returns the 4.3BSD struct direct (d_fileno, d_reclen,
 * d_namlen, d_name at offset 8). Callers that use struct dirent read every name 4 bytes
 * late. nx_readdir() converts the entry, and the macro sends every caller to it. */
#ifndef NXCOMPAT_DIRENT_H
#define NXCOMPAT_DIRENT_H
#include_next <dirent.h>
struct dirent *nx_readdir(DIR *dirp);
#define readdir(dirp) nx_readdir(dirp)
#endif
