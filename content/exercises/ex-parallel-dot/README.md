---
title: A dot product with several threads
---

The **dot product** of two arrays of the same length multiplies them place by place and adds up the results: for `a = {1, 2, 3}` and `b = {4, 5, 6}` it is 1·4 + 2·5 + 3·6 = 32. It shows up everywhere, from graphics to search engines, and every pair can be worked on separately, so it splits well across threads.

To split it, cut the indexes into ranges that do not overlap, let each thread add up the products of its own range into its own field, and add the partial sums together only after each thread has been joined. This time the ranges are cut a different way: every thread gets the same **chunk** of `n / workers` indexes, and the **last** thread also takes the indexes left over at the end.

Write `parallel_dot(a, b, n, workers)`. It returns the dot product of the `n`-element arrays `a` and `b`, using `workers` threads, between 1 and 16. With `chunk = n / workers`, thread `w` handles the indexes from `w * chunk` up to, but not including, `(w + 1) * chunk`, except the last thread, which goes all the way to `n`.

For example, with 10 pairs and 3 threads, `chunk` is 3 (10 / 3 drops the remainder). Thread 0 takes indexes 0 to 2, thread 1 takes 3 to 5, and thread 2 takes 6 to 9, four pairs instead of three.

You are done when Submit shows all four cases passing.

:::example
**Input:** `a` is `{2, -3, 4}`, `b` is `{5, 6, -7}`, `n` is 3, `workers` is 1

**Output:** `-36`, because 2·5 + (-3)·6 + 4·(-7) = 10 - 18 - 28
:::

:::hint
Give each thread a structure with both arrays, its `start` and `end`, and its own `long long sum`. Keep 16 of them in an array inside `parallel_dot`, next to 16 `pthread_t`.
:::

:::hint
Set `end` with `w == workers - 1 ? n : (w + 1) * chunk`. Without that, the leftover pairs at the end of the arrays are never added.
:::

:::hint
Two `int` values multiplied together give an `int`, and 50000 · 50000 does not fit in one. Turn one side into a `long long` before multiplying: `(long long)a[i] * b[i]`.
:::

:::case name="ten pairs, three threads"
The answer is 55. If you returned 45, the last thread stopped at `3 * chunk` instead of at `n`, and the pair at index 9 was never added.
:::

:::case name="one thread"
With one thread, `chunk` is the whole array and that thread is also the last one. Negative numbers multiply and add like any others.
:::

:::case name="more threads than pairs"
With 3 pairs and 8 threads, `chunk` is 0, so every thread but the last gets an empty range, and the last thread takes all 3 pairs. If you returned 0, the leftover pairs were skipped.
:::

:::case name="big products"
Each product is 2,500,000,000, too big for an `int`. If your answer is negative or far too small, the multiplication overflowed: cast to `long long` before multiplying, not after.
:::
