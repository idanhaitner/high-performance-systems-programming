---
title: Count primes with uneven work
---

A parallel loop is only as fast as its slowest thread. When some iterations cost much more than others, handing out equal blocks of iterations can leave one thread with most of the work while the rest wait. `schedule(dynamic, chunk)` hands out small chunks of iterations on demand instead: a thread that finishes early simply takes the next chunk.

A number is **prime** if it is at least 2 and no number from 2 up to its square root divides it evenly. Checking a large number takes longer than checking a small one, so the iterations of a loop over 2, 3, 4, and so on get more and more expensive.

Write `count_primes(n)`, which returns how many primes are smaller than `n`. Check each number `k` from 2 to `n - 1` by trying the divisors `d = 2, 3, 4, ...` while `d * d <= k`. Split the loop over `k` with `#pragma omp parallel for`, use `schedule(dynamic, 64)`, and combine the count with a reduction.

You are done when Submit shows all three cases passing.

:::example
**Input:** `count_primes(20)`

**Output:** `8`, for the primes 2, 3, 5, 7, 11, 13, 17, and 19
:::

:::hint
Write a helper `static int is_prime(int k)` that returns 0 when `k < 2` or when some `d` with `d * d <= k` gives `k % d == 0`, and returns 1 otherwise.
:::

:::hint
The loop is `for (int k = 2; k < n; k++) count += is_prime(k);`, with `reduction(+:count)` and `schedule(dynamic, 64)` on the pragma line.
:::

:::case name="small example"
The primes below 20.
:::

:::case name="nothing to count"
There are no primes below 2.
:::

:::case name="larger range"
The primes below 200,000.
:::
