---
title: The largest element of any array
---

A function can work on arrays of any type if it gets the array as `void *`, the size of one element in bytes, and a comparison function. It cannot index a `void *` directly, but it can step through the bytes: element `i` starts `i * size` bytes after the start.

Write `largest(base, n, size, cmp)`. `base` points to an array of `n` elements, each `size` bytes long. `cmp(a, b)` returns a positive number when the element at `a` is greater than the element at `b`, 0 when they are equal, and a negative number otherwise. Return a pointer to the largest element. If several are equal and largest, return the first of them. `n` is at least 1.

You are done when Submit shows all three cases passing.

:::example
**Input:** `largest(nums, 5, sizeof(int), cmp_int)`, where `nums` is {4, 9, 2, 9, 1}

**Output:** a pointer to `nums[1]`, the first 9
:::

:::hint
Cast `base` to `const char *`, so that adding `i * size` moves by bytes. The element `i` is at `(const char *)base + i * size`.
:::

:::hint
Keep a pointer `best` to element 0. For each later element `e`, if `cmp(e, best) > 0`, set `best = e`. Using `> 0` and not `>= 0` keeps the first of equal elements.
:::

:::case name="ints"
The first 9 in {4, 9, 2, 9, 1}.
:::

:::case name="structures"
The record with the highest score, in an array of structures.
:::

:::case name="one element"
An array of one `double` returns a pointer to it.
:::
