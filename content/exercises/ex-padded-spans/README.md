---
title: A cache line for each thread's range
---

A thread's result does not have to be one number. Here every thread finds the smallest and the largest value in its part of an array, and keeps both in a small structure with two fields. The threads' structures sit next to each other in one array. If several of them share a 64-byte cache line, the line moves between the cores on almost every write, even though no thread touches another thread's structure. This slowdown is called false sharing.

The fix is to give every structure a cache line of its own: make the whole structure 64 bytes long, and start it at an address that is a multiple of 64.

Do two things.

First, change `struct span` so that `sizeof(struct span)` is 64 and every `struct span` starts at a multiple of 64. Keep the two members `int lo` and `int hi`, in that order.

Second, write `find_spans(a, n, workers, spans)`. Use `workers` threads, between 1 and 8. `n` is at least `workers`, so every thread gets at least one value. Thread `w` looks at the indexes from `w * n / workers` up to, but not including, `(w + 1) * n / workers`. While it walks its part, it keeps the smallest value seen so far in `spans[w].lo` and the largest in `spans[w].hi`.

You are done when Submit shows all four cases passing.

:::example
**Input:** `find_spans(a, 6, 2, spans)`, where `a` is {5, -2, 9, 4, 4, 1}

**Output:** thread 0 looks at {5, -2, 9}, so `spans[0].lo` is -2 and `spans[0].hi` is 9. Thread 1 looks at {4, 4, 1}, so `spans[1].lo` is 1 and `spans[1].hi` is 4.
:::

:::hint
`#include <stdalign.h>` and put `alignas(64)` on the first member: `alignas(64) int lo;`. A structure starts where its first member starts, so the whole structure now starts at a multiple of 64. The compiler then pads its size up to 64, so the next structure in an array starts at a multiple of 64 too.
:::

:::hint
Start both fields at the first value of the thread's part, `t->a[t->begin]`. Then compare every later value with them.
:::

:::hint
Give each thread a small structure with `a`, its range, and a pointer to its own `struct span`. Pass its address to `pthread_create`, and join every thread before `find_spans` returns.
:::

:::case name="a line of its own"
`sizeof(struct span)` must be 64, and `_Alignof(struct span)` must be 64.
:::

:::case name="small example"
Six values split between two threads.
:::

:::case name="one thread"
One thread looks at every value, including negative ones.
:::

:::case name="many values"
Ten thousand values split between eight threads, with old numbers left in the structures.
:::
