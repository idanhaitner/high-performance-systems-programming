#include <pthread.h>

typedef struct {
    const int *a;
    int start, end, limit;
    int count;
} RangeTask;

static void *count_range(void *arg) {
    RangeTask *t = arg;
    t->count = 0;
    for (int i = t->start; i < t->end; i++)
        if (t->a[i] > t->limit)
            t->count++;
    return NULL;
}

int count_above(const int *a, int n, int limit, int workers) {
    pthread_t threads[16];
    RangeTask tasks[16];
    int chunk = n / workers;
    for (int w = 0; w < workers; w++) {
        tasks[w].a = a;
        tasks[w].limit = limit;
        tasks[w].start = w * chunk;
        tasks[w].end = w == workers - 1 ? n : (w + 1) * chunk;
        pthread_create(&threads[w], NULL, count_range, &tasks[w]);
    }
    int total = 0;
    for (int w = 0; w < workers; w++) {
        pthread_join(threads[w], NULL);
        total += tasks[w].count;
    }
    return total;
}
