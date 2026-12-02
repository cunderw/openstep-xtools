#include <stdio.h>
#include <stdint.h>
volatile int64_t a = 1234567890123LL, b = 86400000LL, n = -7, d = 2;
volatile uint64_t ua = 0xFFFFFFFFFFFFULL, ub = 1000;
int main(void) {
    printf("%lld %lld %lld %lld %llu %llu\n", a / b, a % b, n / d, n % d, ua / ub, ua % ub);
    printf("%lld %g\n", (int64_t)1e15, (double)a);
    return 0;
}
