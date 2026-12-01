#include <pthread.h>
#include <stdatomic.h>

typedef struct {
    const int *a;
    int begin, end, limit;
    atomic_long *total;
} Task;

void *count_range(void *arg) {
    Task *t = arg;
    long mine = 0;
    for (int i = t->begin; i < t->end; i++)
        if (t->a[i] > t->limit)
            mine++;
    atomic_fetch_add(t->total, mine);
    return NULL;
}

long count_above(const int *a, int n, int workers, int limit) {
    atomic_long total = 0;
    Task tasks[8];
    pthread_t threads[8];
    for (int w = 0; w < workers; w++) {
        tasks[w] = (Task){a, w * n / workers, (w + 1) * n / workers, limit, &total};
        pthread_create(&threads[w], NULL, count_range, &tasks[w]);
    }
    for (int w = 0; w < workers; w++)
        pthread_join(threads[w], NULL);
    return atomic_load(&total);
}
