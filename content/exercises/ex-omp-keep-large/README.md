---
title: Keep the large readings
---

When many threads put results into one shared output array, each result needs its own place in that array. If two threads pick the same place, one result overwrites the other. `#pragma omp atomic capture` can hand out places like numbered tickets: in one atomic step, a thread reads the next free position into its own variable and moves the shared position on by 1, so no two threads ever get the same position.

Write `keep_large(in, n, limit, out)`. It copies every value of `in` that is greater than `limit` into `out`, and returns how many values it copied. The values may land in `out` in any order, but each kept value must appear exactly once, and `out` holds no other values in its first places. `out` has room for `n` values. Split the loop over `in` with `#pragma omp parallel for`, and give each kept value its position with `atomic capture` on a shared counter.

You are done when Submit shows all three cases passing.

:::example
**Input:** `keep_large(in, 6, 10, out)`, where `in` is {4, 12, 10, 30, 11, 7}

**Output:** returns `3`, and the first 3 places of `out` hold 12, 30, and 11 in some order
:::

:::hint
Keep one shared `int next = 0;` before the loop. Inside the loop, declare `int pos;` so each iteration has its own.
:::

:::hint
When `in[i] > limit`, run `#pragma omp atomic capture` on `pos = next++;`, then store `out[pos] = in[i];`. After the loop, `next` is the number of kept values.
:::

:::case name="small example"
Three of six values are greater than 10.
:::

:::case name="nothing kept"
No value is greater than the limit.
:::

:::case name="many values"
Half of 100,000 values are kept, each exactly once.
:::
