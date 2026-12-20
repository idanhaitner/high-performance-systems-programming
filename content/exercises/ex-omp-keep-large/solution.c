#include <omp.h>

int keep_large(const int *in, int n, int limit, int *out) {
    int next = 0;
#pragma omp parallel for num_threads(4)
    for (int i = 0; i < n; i++) {
        if (in[i] > limit) {
            int pos;
#pragma omp atomic capture
            pos = next++;
            out[pos] = in[i];
        }
    }
    return next;
}
