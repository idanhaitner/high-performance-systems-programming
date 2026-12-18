---
title: Invert an image, one pixel per thread
---

A GPU runs one copy of a kernel for every thread. Each copy works out its own pixel from its block number and thread number, in two directions: `x` for the column and `y` for the row. Here a plain C loop plays the GPU: it calls your function once for every thread of every block, in no particular order.

Write `invert_thread(bx, by, bdx, bdy, tx, ty, img, width, height)`. It is the work of one thread. Its arguments are:

- `bx` and `by`: the block's column and row in the grid.
- `bdx` and `bdy`: the block's width and height, in threads.
- `tx` and `ty`: the thread's column and row inside its block.
- `img`: `width * height` gray values from 0 to 255, stored row by row.

Compute the thread's column `x` and row `y` in the whole image. If that pixel is inside the image, replace its value `v` with `255 - v`. The grid is rounded up, so some threads fall outside the image and must do nothing.

You are done when Submit shows all three cases passing.

:::example
**Input:** a 3 × 2 image {10, 20, 30, 40, 50, 60} with blocks of 2 × 2 threads, so the grid is 2 × 1 blocks

**Output:** `img` becomes {245, 235, 225, 215, 205, 195}. The two threads of block (1, 0) with `tx = 1` have `x = 3`, past the right edge, so they do nothing.
:::

:::hint
The column is `x = bx * bdx + tx` and the row is `y = by * bdy + ty`, the same formula as the one-dimensional global index, once in each direction.
:::

:::hint
The pixel at column `x` and row `y` is `img[y * width + x]`. Check both `x < width` and `y < height` before touching it.
:::

:::case name="small image"
A 3 × 2 image with blocks of 2 × 2 threads.
:::

:::case name="every pixel once"
A 40 × 32 image whose size is an exact multiple of 8 × 8 blocks, so every thread has a pixel.
:::

:::case name="edges guarded"
A 38 × 25 image with 16 × 16 blocks, so the last blocks stick out on the right and at the bottom.
:::
