#ifndef SLOTS_H
#define SLOTS_H

#include <stdalign.h>

#define SLOTS_MAX_WORKERS 8

/* Every slot fills one 64-byte cache line, so no two threads write the same line. */
struct slot {
    alignas(64) long value;
};

long par_sum_slots(const int *a, int n, int workers, struct slot slots[]);
void par_histogram(const unsigned char *a, int n, int workers, long bins[16]);

#endif
