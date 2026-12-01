---
title: Count in a range without a branch
---

When the values are in random order, the processor cannot guess which way an `if` will go, and every wrong guess costs time. A comparison in C is itself a number: `x < y` is 1 when true and 0 when false. So you can add the result of the comparison instead of branching on it.

Write `count_in_range(a, n, lo, hi)`. It returns how many of the `n` values in `a` are at least `lo` and less than `hi`. Do not use `if`, `?:`, `&&`, or `||` inside the loop: add the result of the comparisons instead.

You are done when Submit shows all three cases passing.

:::example
**Input:** `count_in_range(a, 6, 10, 20)`, where `a` is {5, 10, 19, 20, 15, 30}

**Output:** `3`, because 10, 19, and 15 are at least 10 and less than 20
:::

:::hint
`(a[i] >= lo)` is 0 or 1, and so is `(a[i] < hi)`. Their product, or the `&` of the two, is 1 only when both are true.
:::

:::hint
`count += (a[i] >= lo) & (a[i] < hi);`
:::

:::case name="small example"
Three of six values are in [10, 20).
:::

:::case name="ends of the range"
`lo` itself counts, and `hi` itself does not.
:::

:::case name="many values"
A thousand values in a mixed-up order.
:::
