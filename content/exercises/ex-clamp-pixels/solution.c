#include <stddef.h>
#include <stdint.h>

void clamp_pixels(const int *in, uint8_t *out, size_t n) {
    for (size_t i = 0; i < n; i++) {
        int v = in[i] < 0 ? 0 : in[i];
        out[i] = v > 255 ? 255 : v;
    }
}
