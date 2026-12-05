---
title: Add up word lengths, share the total once
---

When every thread adds into one shared total inside its loop, the total's 64-byte cache line must move to that thread's core for every single add, even when the add is atomic. A thread that adds into its own local variable never touches the shared line during the loop. It adds its result to the shared total once, at the very end.

Write `total_length(words, n, workers)`. `words` is an array of `n` strings, and the function returns the sum of their lengths, the number of characters before each string's ending `'\0'`. Use `workers` threads, between 1 and 8. Thread `w` handles the indexes from `w * n / workers` up to, but not including, `(w + 1) * n / workers`. Each thread adds up its lengths in a local variable, then adds its sum to one shared `atomic_long` with a single `atomic_fetch_add`. Do not use a mutex.

You are done when Submit shows all three cases passing.

:::example
**Input:** `total_length(words, 4, 2)`, where `words` is {"cache", "line", "M", ""}

**Output:** `10`, because the lengths are 5, 4, 1, and 0
:::

:::hint
`strlen(s)`, from `<string.h>`, returns the length of the string `s`. The empty string `""` has length 0.
:::

:::hint
Declare `atomic_long total = 0;` inside `total_length`, and give each thread a pointer to it in its argument structure. In the worker, add into `long mine = 0;` and, after the loop, run `atomic_fetch_add(t->total, mine);` once.
:::

:::hint
Join every thread before you read `total`. Return it with `atomic_load(&total)`.
:::

:::case name="small example"
Four words split between two threads.
:::

:::case name="only empty words"
Every word is `""`, so the answer is 0.
:::

:::case name="many words"
Five thousand words of different lengths, split between eight threads.
:::
