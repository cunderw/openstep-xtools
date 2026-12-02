/* nxcompat dlfcn.h: no dynamic loading of native modules on OPENSTEP (dlopen always fails). */
#ifndef NXCOMPAT_DLFCN_H
#define NXCOMPAT_DLFCN_H
#define RTLD_LAZY 1
#define RTLD_NOW 2
#define RTLD_LOCAL 0
#define RTLD_GLOBAL 0x100
void *dlopen(const char *, int);
void *dlsym(void *, const char *);
int dlclose(void *);
char *dlerror(void);
#endif
