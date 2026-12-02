/* nxrt.c: the run-time helpers that clang calls on Darwin targets and OPENSTEP does not supply.
   Every clang-compiled program needs this file. Compile it with -fno-builtin, or clang turns the
   memset in __bzero into a call to __bzero. It uses only the guest headers, so the nxcc-driver
   links it into programs that do not use nxcompat. */
#include <string.h>

void __bzero(void *p, size_t n) { memset(p, 0, n); }

void memset_pattern16(void *dst, const void *pat, size_t n)
{
    unsigned char *d = dst;
    while (n >= 16) { memcpy(d, pat, 16); d += 16; n -= 16; }
    memcpy(d, pat, n);
}
