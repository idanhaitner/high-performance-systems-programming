#include <pthread.h>
#include <ctype.h>

typedef struct {
    const char *word;
    int count;
} WordTask;

static void *count_one(void *arg) {
    WordTask *t = arg;
    t->count = 0;
    for (const char *p = t->word; *p != '\0'; p++) {
        char c = (char)tolower((unsigned char)*p);
        if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u')
            t->count++;
    }
    return NULL;
}

void count_vowels(const char **words, int *counts, int n) {
    pthread_t threads[16];
    WordTask tasks[16];
    for (int i = 0; i < n; i++) {
        tasks[i].word = words[i];
        pthread_create(&threads[i], NULL, count_one, &tasks[i]);
    }
    for (int i = 0; i < n; i++) {
        pthread_join(threads[i], NULL);
        counts[i] = tasks[i].count;
    }
}
