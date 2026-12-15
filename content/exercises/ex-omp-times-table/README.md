---
title: Fill a times table with every thread
---

When every cell of a table can be computed on its own, `#pragma omp parallel for` can split the work among threads. With two nested loops it splits only the outer one. If the outer loop is short, most threads get nothing to do. The clause `collapse(2)` joins the two loops into one long loop, so all threads can share the cells.

Write `times_table(out, rows, cols)`. `out` points to `rows * cols` integers, stored row by row: the cell in row `r` and column `c` is `out[r * cols + c]`. Set every cell to `(r + 1) * (c + 1)`. Split the two loops among the threads with `#pragma omp parallel for collapse(2)`.

You are done when Submit shows all three cases passing.

:::example
**Input:** `times_table(out, 2, 3)`

**Output:** `out` holds {1, 2, 3, 2, 4, 6}: row 0 is 1, 2, 3 and row 1 is 2, 4, 6.
:::

:::hint
Write the two loops as usual, `r` outside and `c` inside, and put `#pragma omp parallel for collapse(2)` on the line just before the outer `for`.
:::

:::hint
`collapse(2)` needs the two loops to be directly nested: no statement may stand between the outer `for` line and the inner one.
:::

:::case name="small table"
Two rows and three columns.
:::

:::case name="one row"
A single row of 8 cells.
:::

:::case name="tall table"
A table of 300 rows and 2 columns, where the inner loop alone gives too little work to split.
:::
