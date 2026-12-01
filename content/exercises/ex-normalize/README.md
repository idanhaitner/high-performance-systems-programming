---
title: Scale by the largest value, found once
---

To **normalize** a list of numbers here means to divide every number by the largest one in the list. After that, the largest number becomes 1 and every other number becomes a fraction of it. For example, `{2, 8, 4, 6}` becomes `{0.25, 1, 0.5, 0.75}`.

A natural first try finds the largest value inside the loop, with a helper like `max_of(v, n)` called once for every element. That is slow, because each call walks the whole array again. It is also **wrong**. The loop changes the array as it goes, so after the 8 becomes 1, the largest value left is 6, and the 4 gets divided by 6 instead of 8. The compiler cannot move that call out of the loop for you either, because it sees the loop writing to the same array the call reads.

Write `normalize(v, n)`. Here `v` points to `n` numbers of type `double`, all greater than 0. Find the largest value **once**, before you change anything, keep it in a variable, then divide every element by it. When `n` is 0, do nothing.

You are done when Submit shows all four cases passing.

:::example
**Input:** `v` is `{2, 8, 4, 6}`, `n` is 4

**Output:** `v` is `{0.25, 1, 0.5, 0.75}`
:::

:::example
**Input:** `v` is `{10, 5, 1}`, `n` is 3

**Output:** `v` is `{1, 0.5, 0.1}`
:::

:::hint
Use two loops. The first only reads the array, and the second only writes it.
:::

:::hint
Start the first loop with `double max = v[0];` and replace `max` whenever you see a bigger element. Return early when `n` is 0, so you never read `v[0]` from an empty array.
:::

:::hint
In the second loop, write `v[i] = v[i] / max;`. Because `max` is a plain local variable, nothing the loop writes can change it.
:::

:::case name="largest in the middle"
`{2, 8, 4, 6}` should become `{0.25, 1, 0.5, 0.75}`. If the third value came out as 0.666667, you looked for the largest value again after the 8 had already become 1. Find it once, before the loop that divides.
:::

:::case name="largest first"
`{10, 5, 1}` should become `{1, 0.5, 0.1}`. If every value came out as 1, each element was divided by the largest value of an array you had already changed.
:::

:::case name="one value"
A single value is its own largest value, so `{7}` becomes `{1}`.
:::

:::case name="empty array"
With `n` equal to 0 there is nothing to scale. Make sure you do not read or write any element.
:::
