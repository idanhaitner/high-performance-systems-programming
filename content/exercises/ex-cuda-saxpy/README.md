---
title: Turn a loop into one thread's work
---

To move a loop to the GPU, you remove the loop: each thread does one iteration, and uses its global index `block * block_dim + thread` as the loop counter. The host must also start enough blocks to cover every element, which means rounding the division up. Here a plain C loop plays the GPU: it asks your `blocks_for` how many blocks to start, then calls your `saxpy_thread` once for every thread of every block.

The loop to replace is `for (int i = 0; i < n; i++) y[i] = a * x[i] + y[i];`.

Write two functions. `blocks_for(n, threads)` returns the smallest number of blocks of `threads` threads that covers `n` elements. `saxpy_thread(block, block_dim, thread, a, x, y, n)` is the work of one thread: compute its index `i`, and if `i` is less than `n`, set `y[i]` to `a * x[i] + y[i]`.

You are done when Submit shows all four cases passing.

:::example
**Input:** `blocks_for(10, 4)`, then every thread with `a = 2`, `x` = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, and `y` all 1

**Output:** `blocks_for` returns 3, and `y` becomes {3, 5, 7, 9, 11, 13, 15, 17, 19, 21}. Threads 10 and 11 of the last block do nothing.
:::

:::hint
Rounding up a division of positive integers: `(n + threads - 1) / threads`.
:::

:::hint
Without the check `i < n`, the extra threads in the last block write past the end of `y`.
:::

:::case name="exact fit"
512 elements in blocks of 128 threads.
:::

:::case name="rounds up"
1000 elements in blocks of 256 threads, so 4 blocks are needed.
:::

:::case name="guard"
1000 elements in blocks of 256 threads, with memory after the end of `y` that must not change.
:::

:::case name="smaller than a block"
5 elements in blocks of 256 threads.
:::
