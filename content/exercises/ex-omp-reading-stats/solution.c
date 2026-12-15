#include <float.h>
#include <omp.h>

struct stats {
    long count;
    double sum, lo, hi;
};

struct stats reading_stats(const double *values, const unsigned char *valid, int n) {
    long count = 0;
    double sum = 0.0, lo = DBL_MAX, hi = -DBL_MAX;
#pragma omp parallel for reduction(+ : count, sum) reduction(min : lo) reduction(max : hi)
    for (int i = 0; i < n; i++) {
        if (!valid[i])
            continue;
        count++;
        sum += values[i];
        if (values[i] < lo)
            lo = values[i];
        if (values[i] > hi)
            hi = values[i];
    }
    struct stats s = {count, sum, lo, hi};
    return s;
}
