---
title: Reverse an array of any type
---

A function that works on any type gets the array as `void *` and the size of one element in bytes. To move data, it treats the array as a row of bytes through an `unsigned char *`. The catch is that element number `i` does not start at byte `i`: it starts at byte `i * elem_size`.

Write `reverse(base, n, elem_size)`. `base` points to `n` elements, each `elem_size` bytes long. Reverse their order in place: the first element trades places with the last, the second with the one before last, and so on. Swap the bytes one at a time, so the function works for any element size.

You are done when Submit shows all three cases passing.

:::example
**Input:** `reverse(a, 5, sizeof(int))`, where `a` is {1, 2, 3, 4, 5}

**Output:** `a` is {5, 4, 3, 2, 1}
:::

:::hint
`unsigned char *p = base;` Element `i` starts at `p + i * elem_size`, and the element it trades with, `n - 1 - i`, starts at `p + (n - 1 - i) * elem_size`.
:::

:::hint
Loop `i` from 0 while `i < n / 2`. Inside, loop `b` from 0 to `elem_size` and swap byte `i * elem_size + b` with byte `(n - 1 - i) * elem_size + b`, using one `unsigned char` as the spare.
:::

:::case name="ints"
{1, 2, 3, 4, 5} becomes {5, 4, 3, 2, 1}. The middle element stays where it is.
:::

:::case name="structures"
Four 12-byte structures, an even count.
:::

:::case name="empty and single"
An array of 0 or 1 elements stays as it is.
:::
