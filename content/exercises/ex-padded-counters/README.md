---
title: One cache line per counter
---

When threads on different cores keep writing variables that sit in the same 64-byte cache line, the line moves between the cores on every write. This slowdown is called false sharing. The fix is to give every thread's counter a line of its own: make each counter structure 64 bytes long and start it at an address that is a multiple of 64.

Do two things.

First, change `struct counter` so that `sizeof(struct counter)` is 64 and every `struct counter` starts at a multiple of 64. Keep the member `long value`.

Second, write `count_evens(a, n, workers, counts)`. Use `workers` threads, between 1 and 8. Thread `w` looks at the indexes from `w * n / workers` up to, but not including, `(w + 1) * n / workers`, and adds 1 to `counts[w].value` for every even number it finds there. Set `counts[w].value` to 0 before thread `w` starts counting.

You are done when Submit shows all three cases passing.

:::example
**Input:** `count_evens(a, 6, 2, counts)`, where `a` is {2, 3, 4, 7, 8, 10}

**Output:** `counts[0].value` is 2, because 2 and 4 are even, and `counts[1].value` is 2, because 8 and 10 are even
:::

:::hint
`#include <stdalign.h>` and write `alignas(64) long value;`. The member must start at a multiple of 64, so the compiler pads the whole structure to 64 bytes.
:::

:::hint
Give each thread a small structure with `a`, its range, and a pointer to its own `struct counter`. Pass its address to `pthread_create`.
:::

:::hint
A number `x` is even when `x % 2 == 0`. That works for negative numbers too.
:::

:::case name="a line of its own"
`sizeof(struct counter)` must be 64, and `_Alignof(struct counter)` must be 64.
:::

:::case name="small example"
Six values split between two threads.
:::

:::case name="many values"
Ten thousand values counted by eight threads, with old numbers left in the counters.
:::
