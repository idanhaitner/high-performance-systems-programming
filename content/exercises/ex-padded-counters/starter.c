#include <pthread.h>
#include <stdalign.h>

struct counter {
    long value;
};

void count_evens(const int *a, int n, int workers, struct counter counts[]) {
}
