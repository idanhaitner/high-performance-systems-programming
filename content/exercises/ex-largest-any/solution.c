#include <stddef.h>

void *largest(void *base, size_t n, size_t size, int (*cmp)(const void *, const void *)) {
    char *best = base;
    for (size_t i = 1; i < n; i++) {
        char *e = (char *)base + i * size;
        if (cmp(e, best) > 0)
            best = e;
    }
    return best;
}
