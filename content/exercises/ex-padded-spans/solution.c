#include <pthread.h>
#include <stdalign.h>

struct span {
    alignas(64) int lo;
    int hi;
};

typedef struct {
    const int *a;
    int begin, end;
    struct span *out;
} Task;

void *span_range(void *arg) {
    Task *t = arg;
    t->out->lo = t->a[t->begin];
    t->out->hi = t->a[t->begin];
    for (int i = t->begin + 1; i < t->end; i++) {
        if (t->a[i] < t->out->lo)
            t->out->lo = t->a[i];
        if (t->a[i] > t->out->hi)
            t->out->hi = t->a[i];
    }
    return NULL;
}

void find_spans(const int *a, int n, int workers, struct span spans[]) {
    Task tasks[8];
    pthread_t threads[8];
    for (int w = 0; w < workers; w++) {
        tasks[w] = (Task){a, w * n / workers, (w + 1) * n / workers, &spans[w]};
        pthread_create(&threads[w], NULL, span_range, &tasks[w]);
    }
    for (int w = 0; w < workers; w++)
        pthread_join(threads[w], NULL);
}
