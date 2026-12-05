#include <pthread.h>
#include <stdalign.h>

struct span {
    int lo;
    int hi;
};

void find_spans(const int *a, int n, int workers, struct span spans[]) {
}
