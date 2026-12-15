---
title: Count, sum, smallest, and largest in one pass
---

A reduction lets every thread keep its own running result and combines them at the end, so the threads never write a shared variable inside the loop. One loop can carry several reductions at once, each with its own operation: `+` for sums and counts, `min` for the smallest value, and `max` for the largest.

A sensor sends `n` readings. `values[i]` is reading `i`, and `valid[i]` is 1 if reading `i` is usable and 0 if it is not. Write `reading_stats(values, valid, n)`. It returns a `struct stats` with the number of valid readings in `count`, their sum in `sum`, and the smallest and largest valid reading in `lo` and `hi`. If no reading is valid, `count` and `sum` are 0, `lo` is `DBL_MAX`, and `hi` is `-DBL_MAX`. Use one `#pragma omp parallel for` with reduction clauses, and no `critical` or `atomic`.

You are done when Submit shows all three cases passing.

:::example
**Input:** `reading_stats(values, valid, 5)`, where `values` is {4.0, -2.5, 7.0, 3.0, 9.5} and `valid` is {1, 1, 0, 1, 0}

**Output:** `count` is 3, `sum` is 4.5, `lo` is -2.5, and `hi` is 4.0. Readings 2 and 4 are not valid, so 7.0 and 9.5 are ignored.
:::

:::hint
A reduction works on plain local variables, not on fields of a structure. Declare `long count = 0; double sum = 0, lo = DBL_MAX, hi = -DBL_MAX;` before the loop, and fill the structure from them after it.
:::

:::hint
The clauses can be written one after another on the same line: `reduction(+:count, sum) reduction(min:lo) reduction(max:hi)`.
:::

:::hint
Inside the loop, skip a reading with `if (!valid[i]) continue;`, then update the four variables. `DBL_MAX` comes from `<float.h>`.
:::

:::case name="small example"
Five readings, three of them valid.
:::

:::case name="none valid"
Every reading is marked not valid.
:::

:::case name="many readings"
Ten thousand readings, every third one not valid.
:::
