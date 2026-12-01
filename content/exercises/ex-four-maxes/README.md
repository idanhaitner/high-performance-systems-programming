---
title: Find the largest value with four running maximums
---

The lesson split one long chain of additions into four short ones. The same trick works for any step that needs the result of the step before. Finding the largest value is one: with a single running maximum, every comparison waits for the one before, because it needs the newest maximum. Four separate running maximums do not wait for each other, so the processor can work on several comparisons at once.

Write `max4(a, n)`. It returns the largest of the `n` whole numbers in `a`, and `n` is at least 1. Use four running maximums `m0`, `m1`, `m2`, and `m3`, in a main loop that steps by 4: `m0` looks at `a[i]`, `m1` at `a[i + 1]`, `m2` at `a[i + 2]`, and `m3` at `a[i + 3]`. After that loop, look at the 0 to 3 numbers that are left, then return the largest of the four maximums.

You are done when Submit shows all four cases passing.

:::example
**Input:** `max4(a, 8)`, where `a` is `{3, 9, 1, 4, 8, 2, 7, 5}`

**Output:** `9`
:::

:::example
**Input:** `max4(a, 5)`, where `a` is `{-8, -3, -5, -9, -4}`

**Output:** `-3`
:::

:::hint
Start all four maximums at a value that is really in the array, `a[0]`. Starting them at 0 gives the wrong answer when every number is negative.
:::

:::hint
The main loop is `for (i = 0; i + 3 < n; i += 4)`, and inside it, for example, `m1 = a[i + 1] > m1 ? a[i + 1] : m1;`. Declare `i` before the loop so the second loop can carry on from where it stopped.
:::

:::hint
A second loop, `for (; i < n; i++)`, compares the leftover numbers with `m0`. At the end, compare `m0` with `m1`, `m2` with `m3`, and the two winners with each other.
:::

:::case name="multiple of four"
With 8 numbers the main loop handles everything, and the largest is 9.
:::

:::case name="numbers left over"
With 10 numbers the main loop handles 8, and the largest, 42, is one of the 2 left over. If you returned 8, you never looked at the leftover numbers.
:::

:::case name="fewer than four"
With 3 numbers the main loop does not run at all, so the leftover loop must find 6 on its own.
:::

:::case name="all negative"
The largest of five negative numbers is -3. If you returned 0, your maximums started at 0, a value that is not in the array. Start them at `a[0]`.
:::
