#include <float.h>
#include <omp.h>

struct stats {
    long count;
    double sum, lo, hi;
};

struct stats reading_stats(const double *values, const unsigned char *valid, int n) {
    struct stats s = {0, 0.0, DBL_MAX, -DBL_MAX};
    return s;
}
