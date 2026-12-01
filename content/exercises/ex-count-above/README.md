---
title: Count locally, share once
---

When every thread adds to one shared counter inside its loop, the counter's cache line must move to a thread's core on every single add, even if the add is atomic. A thread that counts in its own local variable never touches the shared line in the loop. It adds its total to the shared counter once, at the end.

Write `count_above(a, n, workers, limit)`. It returns how many of the `n` values in `a` are greater than `limit`. Use `workers` threads, between 1 and 8. Thread `w` handles the indexes from `w * n / workers` up to, but not including, `(w + 1) * n / workers`. Each thread counts in a local variable, then adds its count to one shared `atomic_long` with a single `atomic_fetch_add`. Do not use a mutex.

You are done when Submit shows all three cases passing.

:::example
**Input:** `count_above(a, 5, 2, 10)`, where `a` is {4, 12, 11, 10, 30}

**Output:** `3`, because 12, 11, and 30 are greater than 10
:::

:::hint
`#include <stdatomic.h>` and declare `atomic_long total = 0;` inside `count_above`. Give each thread a pointer to it in its argument structure.
:::

:::hint
In the worker: `long mine = 0;`, the loop adds 1 to `mine`, and after the loop `atomic_fetch_add(t->total, mine);`.
:::

:::hint
Join every thread before you read `total`. Return it with `atomic_load(&total)`.
:::

:::case name="small example"
Five values split between two threads.
:::

:::case name="nothing above"
No value is greater than the limit, so the answer is 0.
:::

:::case name="many values"
Twenty thousand values counted by eight threads.
:::
