---
title: Keep every pixel in range without a jump
---

A gray image stores each **pixel**, one dot of the picture, as a brightness from 0 (black) to 255 (white). After a filter adds or subtracts brightness, some results fall outside that range, like -5 or 999. To **clamp** a value means to pull it back to the nearest edge of the range: anything below 0 becomes 0, anything above 255 becomes 255, and everything else stays as it is.

In a real photo, whether a pixel is out of range changes from one pixel to the next with no pattern, so an `if` would make the processor guess wrong often. Write the choice with `? :` instead. Then each step picks a **value**, and the compiler can do that without a jump.

Write `clamp_pixels(in, out, n)`. The array `in` holds `n` values of type `int`. Write each clamped value into the same position of `out`, an array of `uint8_t`, a 1-byte whole number with no sign that holds 0 to 255. Do not use `if` in your loop.

You are done when Submit shows all four cases passing.

:::example
**Input:** `in` is `{-5, 128, 999, 255}`, `n` is 4

**Output:** `out` is `{0, 128, 255, 255}`
:::

:::hint
Copying `in[i]` straight into `out[i]` does not clamp. A `uint8_t` keeps only the last 8 bits, so -1 turns into 255 and 256 turns into 0.
:::

:::hint
Clamp in two steps. First `int v = in[i] < 0 ? 0 : in[i];` handles the bottom edge.
:::

:::hint
Then `out[i] = v > 255 ? 255 : v;` handles the top edge. Do both steps while the value is still an `int`, before it is stored as a `uint8_t`.
:::

:::case name="inside the range"
Values from 0 to 255 should come out unchanged, including the edges 0 and 255.
:::

:::case name="below zero"
Negative values should become 0. If -1 came out as 255, you stored it into a `uint8_t` before clamping it.
:::

:::case name="above 255"
Values over 255 should become 255. If 256 came out as 0, the value wrapped around because it was not clamped first.
:::

:::case name="mixed"
Each value is clamped on its own. Check that the low edge and the high edge are both handled in the same loop.
:::
