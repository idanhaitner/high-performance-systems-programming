#include <pthread.h>
#include <stdalign.h>

struct counter {
    alignas(64) long value;
};

typedef struct {
    const int *a;
    int begin, end;
    struct counter *out;
} Task;

void *count_range(void *arg) {
    Task *t = arg;
    t->out->value = 0;
    for (int i = t->begin; i < t->end; i++)
        if (t->a[i] % 2 == 0)
            t->out->value++;
    return NULL;
}

void count_evens(const int *a, int n, int workers, struct counter counts[]) {
    Task tasks[8];
    pthread_t threads[8];
    for (int w = 0; w < workers; w++) {
        tasks[w] = (Task){a, w * n / workers, (w + 1) * n / workers, &counts[w]};
        pthread_create(&threads[w], NULL, count_range, &tasks[w]);
    }
    for (int w = 0; w < workers; w++)
        pthread_join(threads[w], NULL);
}
