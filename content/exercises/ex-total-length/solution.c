#include <pthread.h>
#include <stdatomic.h>
#include <string.h>

typedef struct {
    const char **words;
    int begin, end;
    atomic_long *total;
} Task;

void *length_range(void *arg) {
    Task *t = arg;
    long mine = 0;
    for (int i = t->begin; i < t->end; i++)
        mine += (long)strlen(t->words[i]);
    atomic_fetch_add(t->total, mine);
    return NULL;
}

long total_length(const char *words[], int n, int workers) {
    atomic_long total = 0;
    Task tasks[8];
    pthread_t threads[8];
    for (int w = 0; w < workers; w++) {
        tasks[w] = (Task){words, w * n / workers, (w + 1) * n / workers, &total};
        pthread_create(&threads[w], NULL, length_range, &tasks[w]);
    }
    for (int w = 0; w < workers; w++)
        pthread_join(threads[w], NULL);
    return atomic_load(&total);
}
