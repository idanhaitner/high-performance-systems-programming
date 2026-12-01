/* The checks behind "make final". You do not need to change this file.
   Each check compares your function with a simple one-thread version of it. */
#include <stdio.h>
#include "slots.h"

static int wrong = 0;

static void check(int ok, const char *what, const char *help) {
    if (ok) {
        printf("OK     %s\n", what);
    } else {
        printf("WRONG  %s: %s\n", what, help);
        wrong = 1;
    }
}

static int numbers[30000];
static unsigned char bytes[30000];

int main(void) {
    check(sizeof(struct slot) == 64 && _Alignof(struct slot) == 64, "struct slot fills one cache line",
          "sizeof(struct slot) and _Alignof(struct slot) must both be 64");

    long want = 0;
    for (int i = 0; i < 30000; i++) {
        numbers[i] = (i * 7919) % 1001 - 500;
        want += numbers[i];
        bytes[i] = (unsigned char)((i * 31 + i / 7) % 256);
    }

    struct slot slots[SLOTS_MAX_WORKERS];
    int sums_ok = 1, slots_ok = 1;
    for (int workers = 1; workers <= SLOTS_MAX_WORKERS; workers++) {
        for (int w = 0; w < workers; w++) slots[w].value = 12345;
        if (par_sum_slots(numbers, 30000, workers, slots) != want) sums_ok = 0;
        long part = 0;
        for (int i = 0; i < 30000 / workers; i++) part += numbers[i];
        if (workers > 1 && slots[0].value != part) slots_ok = 0;
    }
    check(sums_ok, "par_sum_slots gives the total for 1 to 8 threads", "the returned total does not match the one-thread sum");
    check(slots_ok, "par_sum_slots leaves each thread's partial sum in its slot",
          "slots[0].value should hold the sum of the first thread's range, starting from 0");
    check(par_sum_slots(numbers, 3, 8, slots) == numbers[0] + numbers[1] + numbers[2], "par_sum_slots with more threads than values",
          "some threads get an empty range; their slot must be 0");

    long want_bins[16] = {0}, bins[16];
    for (int i = 0; i < 30000; i++) want_bins[bytes[i] % 16]++;
    int hist_ok = 1;
    for (int workers = 1; workers <= SLOTS_MAX_WORKERS; workers++) {
        for (int v = 0; v < 16; v++) bins[v] = 99;
        par_histogram(bytes, 30000, workers, bins);
        for (int v = 0; v < 16; v++)
            if (bins[v] != want_bins[v]) hist_ok = 0;
    }
    check(hist_ok, "par_histogram counts every value for 1 to 8 threads",
          "bins[v] must hold how many values have a[i] % 16 == v, starting from 0");

    if (wrong) return 1;
    printf("OK: every final check passes.\n");
    return 0;
}
