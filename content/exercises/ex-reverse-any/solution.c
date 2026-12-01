#include <stddef.h>

void reverse(void *base, size_t n, size_t elem_size) {
    unsigned char *p = base;
    for (size_t i = 0; i < n / 2; ++i)
        for (size_t b = 0; b < elem_size; ++b) {
            size_t left = i * elem_size + b;
            size_t right = (n - 1 - i) * elem_size + b;
            unsigned char tmp = p[left];
            p[left] = p[right];
            p[right] = tmp;
        }
}
