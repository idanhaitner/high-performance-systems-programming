/* Four ways for threads to keep one counter each, timed.
   Every thread adds 1 to its own counter many times. Only the layout changes. */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdalign.h>
#include <stdatomic.h>
#include <stdio.h>
#include <time.h>

#define THREADS 4
#ifdef SMALL
#define ADDS 1000L
#else
#define ADDS 50000000L
#endif

/* alignas(64) makes value start at a multiple of 64, so the compiler pads the structure to 64 bytes. */
struct padded_counter {
    alignas(64) long value;
};

/* Design 1: the counters sit side by side, so they share one cache line. */
static long side_by_side[THREADS];

/* Design 2: each counter fills a cache line of its own. */
static struct padded_counter padded[THREADS];

/* Design 4: one counter that every thread adds to. */
static atomic_long shared_total;

/* volatile makes the compiler really store to memory on every add,
   instead of keeping the count in a register until the end. */
static void *add_side_by_side(void *arg) {
    volatile long *mine = &side_by_side[(long)arg];
    for (long i = 0; i < ADDS; i++)
        (*mine)++;
    return NULL;
}

static void *add_padded(void *arg) {
    volatile long *mine = &padded[(long)arg].value;
    for (long i = 0; i < ADDS; i++)
        (*mine)++;
    return NULL;
}

/* Design 3: count in a local variable and store once at the end. */
static void *add_local(void *arg) {
    volatile long local = 0;
    for (long i = 0; i < ADDS; i++)
        local++;
    side_by_side[(long)arg] = local;
    return NULL;
}

static void *add_shared(void *arg) {
    for (long i = 0; i < ADDS; i++)
        atomic_fetch_add(&shared_total, 1);
    return NULL;
}

static double now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}

static double run(void *(*worker)(void *)) {
    pthread_t threads[THREADS];
    double start = now_ms();
    for (long w = 0; w < THREADS; w++)
        pthread_create(&threads[w], NULL, worker, (void *)w);
    for (int w = 0; w < THREADS; w++)
        pthread_join(threads[w], NULL);
    return now_ms() - start;
}

int main(void) {
    int ok = sizeof(struct padded_counter) == 64 && _Alignof(struct padded_counter) == 64;
#ifdef SMALL
    if (!ok) {
        printf("WRONG: sizeof(struct padded_counter) is %zu and its alignment is %zu, but both should be 64.\n",
               sizeof(struct padded_counter), (size_t)_Alignof(struct padded_counter));
        return 1;
    }
    run(add_padded);
    for (int w = 0; w < THREADS; w++)
        if (padded[w].value != ADDS) {
            printf("WRONG: padded counter %d is %ld, but should be %ld.\n", w, padded[w].value, ADDS);
            return 1;
        }
    printf("OK: struct padded_counter fills one 64-byte cache line.\n");
    return 0;
#else
    printf("%d threads, %ld adds each:\n", THREADS, ADDS);
    printf("  side by side, one line:    %9.1f ms\n", run(add_side_by_side));
    printf("  padded, a line each:       %9.1f ms%s\n", run(add_padded), ok ? "" : "   (not padded yet: fix struct padded_counter)");
    printf("  local, stored once:        %9.1f ms\n", run(add_local));
    printf("  one shared atomic counter: %9.1f ms\n", run(add_shared));
    return 0;
#endif
}
