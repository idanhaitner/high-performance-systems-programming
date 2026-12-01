#include <pthread.h>
#include "slots.h"

typedef struct {
    const int *a;
    int begin, end;
    struct slot *out;
} SumTask;

static void *sum_range(void *arg) {
    SumTask *t = arg;
    t->out->value = 0;
    for (int i = t->begin; i < t->end; i++)
        t->out->value += t->a[i];
    return NULL;
}

long par_sum_slots(const int *a, int n, int workers, struct slot slots[]) {
    SumTask tasks[SLOTS_MAX_WORKERS];
    pthread_t threads[SLOTS_MAX_WORKERS];
    for (int w = 0; w < workers; w++) {
        tasks[w] = (SumTask){a, w * n / workers, (w + 1) * n / workers, &slots[w]};
        pthread_create(&threads[w], NULL, sum_range, &tasks[w]);
    }
    long total = 0;
    for (int w = 0; w < workers; w++) {
        pthread_join(threads[w], NULL);
        total += slots[w].value;
    }
    return total;
}

typedef struct {
    const unsigned char *a;
    int begin, end;
    long bins[16];
} HistTask;

static void *count_range(void *arg) {
    HistTask *t = arg;
    long local[16] = {0};
    for (int i = t->begin; i < t->end; i++)
        local[t->a[i] % 16]++;
    for (int v = 0; v < 16; v++)
        t->bins[v] = local[v];
    return NULL;
}

void par_histogram(const unsigned char *a, int n, int workers, long bins[16]) {
    HistTask tasks[SLOTS_MAX_WORKERS];
    pthread_t threads[SLOTS_MAX_WORKERS];
    for (int v = 0; v < 16; v++)
        bins[v] = 0;
    for (int w = 0; w < workers; w++) {
        tasks[w].a = a;
        tasks[w].begin = w * n / workers;
        tasks[w].end = (w + 1) * n / workers;
        pthread_create(&threads[w], NULL, count_range, &tasks[w]);
    }
    for (int w = 0; w < workers; w++) {
        pthread_join(threads[w], NULL);
        for (int v = 0; v < 16; v++)
            bins[v] += tasks[w].bins[v];
    }
}
