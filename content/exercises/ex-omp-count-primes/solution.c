#include <omp.h>

static int is_prime(int k) {
    if (k < 2)
        return 0;
    for (int d = 2; d * d <= k; d++)
        if (k % d == 0)
            return 0;
    return 1;
}

int count_primes(int n) {
    int count = 0;
#pragma omp parallel for num_threads(4) schedule(dynamic, 64) reduction(+ : count)
    for (int k = 2; k < n; k++)
        count += is_prime(k);
    return count;
}
