#include <stddef.h>

typedef void (*Update)(int *x, void *ctx);

struct range {
    int lo, hi;
};

void apply(int *a, size_t n, Update f, void *ctx) {
    for (size_t i = 0; i < n; ++i)
        f(&a[i], ctx);
}

void clamp(int *x, void *ctx) {
    const struct range *r = ctx;
    if (*x < r->lo)
        *x = r->lo;
    else if (*x > r->hi)
        *x = r->hi;
}
