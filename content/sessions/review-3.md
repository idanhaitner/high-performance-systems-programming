---
id: review-3
review: review-3
title: "Review 3: the whole course so far"
---

:::learn title="How this review works"
This review covers Lectures 1 to 6. Most questions are exam-style questions: they show a short piece of C and ask what it does, whether it is correct, or how fast it can be. It teaches nothing new.

The questions jump between lectures on purpose, the way an exam does, so each time you first have to recall which idea fits. Answer each question before you look anything up. Once you have answered, a **Reread** link appears at the top, in case you want to go back to the lesson. When you get through every step, you have covered everything so far.

The two coding exercises are built by godbolt.org, a free website that runs the C compiler, so your code is sent there when you press **Run** or **Submit**.
:::

:::check id=r3-one-past-end lesson=pointer-arithmetic
`int a[6] = {3, 6, 9, 12, 15, 18}; int *p = a + 2; int *end = a + 6;` An `int` is 4 bytes and a pointer is 8 bytes. Which statement is true?

- [x] `end - p` is 4, and `*(end - 1)` is 18
- [ ] `*end` is a valid read, because `end` may point one past the last element
- [ ] `sizeof(p) == sizeof(a)`, since both name the same array

`end - p` counts elements from index 2 to index 6. A pointer one past the end may be computed and compared, but never read through, so `*end` is wrong. `sizeof(p)` is 8, the size of a pointer, while `sizeof(a)` is 24, the whole array.
:::

:::check id=r3-cache-lru lesson=efficient-c
`int a[4][16];` starts at a multiple of 64, and a cache line is 64 bytes, so each row is exactly one line. The cache starts empty, holds only **2** lines, any line can go anywhere, and when it is full it throws out the line used longest ago. How many misses do row-by-row and column-by-column reading of every element cause?

- [ ] 4 and 4
- [x] 4 row-by-row, 64 column-by-column
- [ ] 16 and 16

Row by row, each row is loaded once and used 16 times: 4 misses. Column by column, the reads go row 0, 1, 2, 3, 0, 1, … With room for only 2 lines, each row has been thrown out by the time it comes back, so all 64 reads miss. With room for 4 lines, both orders would cause only 4 misses.
:::

:::check id=r3-join-order lesson=creating-threads
`main` starts thread 0, which prints `W0`, and thread 1, which prints `W1`. Then it runs `pthread_join(t[1], NULL); puts("J1"); pthread_join(t[0], NULL); puts("DONE");`. Which output can **never** appear?

- [ ] `W0 W1 J1 DONE`
- [ ] `W1 J1 W0 DONE`
- [x] `W0 J1 W1 DONE`

`J1` prints only after thread 1 has finished, so `W1` must come before `J1`. `W0` may come before or after `J1`, but before `DONE`. The third order has `J1` before `W1`, which the join forbids.
:::

:::check id=r3-readers-after-m lesson=mesi-transitions
Core A holds a line in state M, and cores B and C hold it in I. Then B reads the line, and after that C reads it. What is true at the end?

- [x] A, B, and C are all in S, and memory holds the current bytes
- [ ] A is still in M, B and C are in S, and memory is out of date
- [ ] A is in I, B and C are in S

When B reads, A has the only current bytes, so it sends them, memory is updated, and A and B both move to S. When C reads, the line is already shared and memory is current, so C simply gets a copy in S. Reads never take a copy away from another core.
:::

:::check id=r3-realloc-fail lesson=realloc-and-strings
```c
int append_zero(int **arr, size_t *n) {
    *arr = realloc(*arr, (*n + 1) * sizeof(**arr));
    if (*arr == NULL) return 0;
    (*arr)[*n] = 0;
    ++*n;
    return 1;
}
```
Is this function correct when `realloc` fails?

- [ ] Yes: it returns 0, and the caller's array is untouched
- [x] No: `realloc` returns `NULL`, which overwrites `*arr`, so the old block can no longer be reached or freed
- [ ] No: `realloc` frees the old block when it fails

A failed `realloc` leaves the old block alone. But writing its result straight into `*arr` throws away the only address of that block. Store it in `int *tmp` first, and only set `*arr = tmp` when `tmp` is not `NULL`.
:::

:::check id=r3-benchmark-removed lesson=measure-first
A student times this, built with `gcc -O2`, and concludes that the processor did 100 million additions in the measured time:
```c
int main(void) {
    uint64_t sum = 0;
    for (uint64_t i = 0; i < 100000000ULL; ++i)
        sum += i;
    return 0;
}
```
What is wrong with the conclusion?

- [ ] Nothing: 100 million loop turns mean 100 million additions
- [x] `sum` is never used, so the compiler may remove the whole loop, and the time measures almost nothing
- [ ] `-O2` makes additions slower, so the time is too long

The program's visible behavior does not depend on `sum`, so the compiler may delete the loop as dead code. Use the result, for example by printing it, and look at the machine code to see what really ran.
:::

:::exercise ref=ex-reverse-any lesson=generic-functions
:::

:::check id=r3-shared-sum-race lesson=race-conditions
Two threads each get their own `Task` with a separate index range of a read-only array `a`. Each worker runs `t->partial += t->a[i];` and also `*t->shared_sum += t->a[i];`, where both tasks' `shared_sum` points to the same variable. Which line is a data race?

- [ ] `t->partial += t->a[i];`, because both tasks have a field called `partial`
- [x] `*t->shared_sum += t->a[i];`, because both threads write the same variable with no lock
- [ ] Reading `t->a[i]`, because both threads read the array

Each `partial` belongs to one task, so only one thread writes it. Reading an array nobody changes is safe. Only `*shared_sum` is written by both threads. The fix is to drop that line and add up the `partial` fields in `main` after the joins.
:::

:::check id=r3-volatile-no-fix lesson=coherence-and-atomicity
Would declaring the shared sum `volatile` fix a race where two threads run `*shared_sum += x;`?

- [ ] Yes, `volatile` makes every update reach memory, so none is lost
- [x] No, each update is still a separate read, add, and write, and two threads can still read the same old value
- [ ] Yes, but only on x86-64

`volatile` only stops the compiler from keeping the value in a register. It does not join the read and the write into one step. Use a mutex, an atomic, or private sums combined after the joins.
:::

:::check id=r3-dangling-copy lesson=malloc-and-free
`int *p = malloc(sizeof *p); int *q = p; *p = 9; free(p); p = NULL;` Which statement is true?

- [ ] `q` became `NULL` too, because it was a copy of `p`
- [x] Reading `*q` now is an error, and so is `free(q)`
- [ ] The block leaks, because `q` still points to it

`p = NULL` changes only `p`. `q` still holds the old address of a block that was freed, so it is a dangling pointer. The block was freed, so nothing leaks. `free(p)` with `p` now `NULL` would be allowed: it does nothing.
:::

:::check id=r3-shallow-copy lesson=structures-on-the-heap
```c
typedef struct { int *data; size_t n; } Buffer;
Buffer a;
a.n = 4;
a.data = malloc(a.n * sizeof *a.data);
a.data[0] = 10;
Buffer b = a;
b.data[0] = 99;
b.n = 1;
```
What are `a.data[0]` and `a.n` at the end?

- [ ] 10 and 4
- [x] 99 and 4
- [ ] 99 and 1

Copying the structure copies the pointer, not the block it points to, so `a.data` and `b.data` share one block, and `a.data[0]` is 99. `n` is copied by value, so `a.n` stays 4. Freeing both `a.data` and `b.data` would free one block twice.
:::

:::check id=r3-false-sharing-tasks lesson=false-sharing
Eight worker threads each have a `Task` in one array `Task tasks[8]`, which starts at a multiple of 64. Each `Task` is 40 bytes, and its `partial` field is updated on every turn of the worker's loop. Why can this be much slower than expected, although the result is correct?

- [x] Tasks are smaller than a 64-byte cache line, so neighbouring tasks share lines, and those lines move between cores on almost every update
- [ ] Each `Task` must be locked before its `partial` is changed
- [ ] 40 bytes is not a multiple of 8

Eight 40-byte tasks fill 320 bytes, only 5 lines, so every line holds parts of two or three tasks. Each thread writes only its own `partial`, but the line must be in M on the writer's core, so it ping-pongs. Sum into a local variable and store `partial` once at the end, or pad each task to 64 bytes.
:::

:::check id=r3-callback-context lesson=function-pointers
```c
void apply(int *a, size_t n, void (*f)(int *, void *), void *ctx) {
    for (size_t i = 0; i < n; ++i) f(&a[i], ctx);
}
void add_value(int *x, void *ctx) { *x += *(int *)ctx; }

int a[3] = {1, 2, 3};
int delta = 2;
apply(a, 3, add_value, &delta);
delta = 5;
apply(a, 3, add_value, &delta);
printf("%d %d %d\n", a[0], a[1], a[2]);
```
What does it print?

- [ ] `3 4 5`
- [ ] `6 7 8`
- [x] `8 9 10`

`ctx` is the address of `delta`, not a copy of 2. The first call adds 2 to every element, giving 3 4 5. The second call reads `delta` again, now 5, giving 8 9 10.
:::

:::exercise ref=ex-apply-context lesson=function-pointers
:::

:::check id=r3-reorder-record lesson=alignment-and-padding
On a typical 64-bit machine, what is the smallest `sizeof` you can get by reordering the fields of `struct { char active; double value; int id; char category; }`?

- [ ] 14
- [x] 16
- [ ] 24

In the given order it is 24: 7 bytes of padding after `active` and 3 at the end. Putting the largest field first, `double value; int id; char active; char category;`, uses 8 + 4 + 1 + 1 = 14 bytes, and the total is rounded up to a multiple of 8, giving 16.
:::

:::check id=r3-restrict lesson=compiler-limits
`void f(int *restrict x, int *restrict y)`. What does `restrict` tell the compiler?

- [ ] To check at run time that `x` and `y` differ
- [x] The programmer promises that `x` and `y` never point to the same memory, so it may optimize as if they do not alias
- [ ] That `*x` and `*y` will not change

`restrict` is a promise, not a check. With it, the compiler may, for example, read `*y` once instead of twice. If the promise is broken and the pointers do overlap, the behavior is undefined.
:::

:::check id=r3-speedup-small-large lesson=parallel-speedup
With 4 threads, a large input goes from 12 ms to 4 ms, and a small input of 64 records goes from 0.20 ms to 0.80 ms. What are the two speedups?

- [x] 3 for the large input, 0.25 for the small one
- [ ] 4 for both
- [ ] 0.33 for the large input, 4 for the small one

Speedup is the one-thread time divided by the threaded time: 12 / 4 = 3, with efficiency 3 / 4 = 75%, and 0.20 / 0.80 = 0.25. For 64 records, starting and joining threads costs more than the work itself.
:::

:::check id=r3-taking-turns lesson=mesi-transitions
A line starts in state I in core A and core B. The two cores then take turns writing it: A, B, A, B, A, B, six writes in all. How many of the six writes are hits that need no message to the other cache?

- [x] 0
- [ ] 3
- [ ] 5

Each write finds its own core's copy in I, because the other core's write just threw it away. So every write sends a read for ownership and waits for the line. If A wrote three times and then B wrote three times, only 2 writes would need a message, and the other 4 would be hits.
:::
