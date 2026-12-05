#include <pthread.h>

typedef struct {
    const int *a, *b;
    int start, end;
    long long sum;
} DotTask;

static void *dot_range(void *arg) {
    DotTask *t = arg;
    t->sum = 0;
    for (int i = t->start; i < t->end; i++)
        t->sum += (long long)t->a[i] * t->b[i];
    return NULL;
}

long long parallel_dot(const int *a, const int *b, int n, int workers) {
    pthread_t threads[16];
    DotTask tasks[16];
    int chunk = n / workers;
    for (int w = 0; w < workers; w++) {
        tasks[w].a = a;
        tasks[w].b = b;
        tasks[w].start = w * chunk;
        tasks[w].end = w == workers - 1 ? n : (w + 1) * chunk;
        pthread_create(&threads[w], NULL, dot_range, &tasks[w]);
    }
    long long total = 0;
    for (int w = 0; w < workers; w++) {
        pthread_join(threads[w], NULL);
        total += tasks[w].sum;
    }
    return total;
}
