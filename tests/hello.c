#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct pt { int x, y; };
static long long mul(long long a, long long b) { return a * b / 3; }
int main(int argc, char **argv) {
    struct pt p = { .y = 2, .x = 1 };
    for (int i = 0; i < 2; i++) p.x += i;
    double d = 1.5 * argc;
    char buf[64];
    sprintf(buf, "c99 ok %d %d %lld %g", p.x, p.y, mul(1LL << 40, 7), d);
    puts(buf);
    return 0;
}
