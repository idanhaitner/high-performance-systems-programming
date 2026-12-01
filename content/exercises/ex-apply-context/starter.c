#include <stddef.h>

typedef void (*Update)(int *x, void *ctx);

struct range {
    int lo, hi;
};

void apply(int *a, size_t n, Update f, void *ctx) {
}

void clamp(int *x, void *ctx) {
}
