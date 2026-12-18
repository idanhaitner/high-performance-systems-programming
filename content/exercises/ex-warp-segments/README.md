---
title: Count the memory pieces a warp reads
---

When the threads of a warp read global memory together, the hardware fetches it in pieces of 32 bytes, called segments. The fewer different segments the threads' addresses fall into, the fewer bytes move. Counting the segments tells you whether a read pattern is coalesced.

Write `segments_touched(index, lanes)`. There are `lanes` threads, and thread `t` reads the 4-byte float at element `index[t]` of an array that starts at the beginning of a segment. Every `index[t]` is 0 or more. Return the number of **different** 32-byte segments those reads fall into. Element `e` starts at byte `4 * e`, so it is in segment `4 * e / 32`.

You are done when Submit shows all five cases passing.

:::example
**Input:** 32 threads where thread `t` reads element `t`, and then 32 threads where thread `t` reads element `8 * t`

**Output:** 4, because elements 0 to 31 fill 128 bytes in a row, and then 32, because elements 32 bytes apart each land in their own segment.
:::

:::hint
Compute each thread's segment number, then count how many different numbers appear. With at most 32 threads, comparing each one with the ones before it is fast enough.
:::

:::hint
Several threads reading the same element, or elements in the same segment, count that segment only once.
:::

:::case name="coalesced"
Thread `t` reads element `t`.
:::

:::case name="stride 8"
Thread `t` reads element `8 * t`.
:::

:::case name="shifted start"
Thread `t` reads element `t + 3`.
:::

:::case name="same element"
Every thread reads element 0.
:::

:::case name="reversed"
Thread `t` reads element `31 - t`.
:::
