---
title: Count values above a limit with several threads
---

To split a job across threads, cut the array into ranges that do not overlap, let each thread work on its own range and keep its own answer, and combine the answers only after each thread has been joined. This time the ranges are cut a different way: every thread gets the same **chunk** of `n / workers` elements, and the **last** thread also takes the elements left over at the end.

Write `count_above(a, n, limit, workers)`. It returns how many of the `n` numbers in `a` are greater than `limit`, using `workers` threads, between 1 and 16. With `chunk = n / workers`, thread `w` looks at the indexes from `w * chunk` up to, but not including, `(w + 1) * chunk`, except the last thread, which goes all the way to `n`.

For example, with 10 numbers and 3 threads, `chunk` is 3 (10 / 3 drops the remainder). Thread 0 takes indexes 0 to 2, thread 1 takes 3 to 5, and thread 2 takes 6 to 9, four numbers instead of three.

You are done when Submit shows all five cases passing.

:::example
**Input:** `a` is `{1, 2, 3, 4, 5, 6, 7, 8, 9, 10}`, `limit` is 8, `workers` is 3

**Output:** `2`, for the 9 and the 10
:::

:::hint
Give each thread a structure with the array, its `start` and `end`, the `limit`, and its own `count`. Keep 16 of them in an array inside `count_above`, next to 16 `pthread_t`.
:::

:::hint
Set `end` with `w == workers - 1 ? n : (w + 1) * chunk`. Without that, the leftover numbers at the end of the array are never looked at.
:::

:::hint
Each thread adds to its own `count`, never to one shared variable, so no two threads write the same memory. After joining thread `w`, add its `count` to the total.
:::

:::case name="ten numbers, three threads"
The 9 and the 10 are above 8, and the 10 is in the leftover part. If you counted 1, the last thread stopped at `3 * chunk` instead of at `n`.
:::

:::case name="one thread"
With one thread, `chunk` is the whole array and that thread is also the last one. 5 of the numbers 1 to 10 are above 5.
:::

:::case name="more threads than numbers"
With 3 numbers and 8 threads, `chunk` is 0, so every thread but the last gets an empty range, and the last thread takes all 3 numbers. Empty ranges are fine. Their loop simply does not run.
:::

:::case name="none above"
No number is above the limit, so the answer is 0. Start every thread's count at 0.
:::

:::case name="big array"
A million numbers split across 7 threads, with 6 left over. If you counted 499999, the leftover part was skipped. If the count changes from run to run, threads are adding to one shared counter.
:::
