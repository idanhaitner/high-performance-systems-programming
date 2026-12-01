---
title: Split pixels into color planes
---

A color image is often stored as an array of structures: each **pixel** is a `Pixel` with four 1-byte members, red `r`, green `g`, blue `b`, and `a`, how see-through it is. That is an array of structures, so the red values sit 4 bytes apart in memory, with the other colors in between.

Many image steps look at only one color. Brightening the red, or adding up how much red the picture has, reads every red value and nothing else. For those steps, a structure of arrays is better: one array, or **plane**, per color, with all the red values side by side.

Write `split_pixels(p, n, r, g, b, a)`. The array `p` holds `n` pixels. Copy each pixel's four members into place `i` of the four planes `r`, `g`, `b`, and `a`. Then add up the red plane and return the total. Write nothing past place `n - 1` of any plane.

You are done when Submit shows all three cases passing.

:::example
**Input:** `p` is `{{10, 20, 30, 255}, {40, 50, 60, 128}, {70, 80, 90, 0}}`, `n` is 3

**Output:** `r` is `{10, 40, 70}`, `g` is `{20, 50, 80}`, `b` is `{30, 60, 90}`, `a` is `{255, 128, 0}`, and the function returns 120
:::

:::hint
One loop over `i` from 0 to `n - 1` fills all four planes: `r[i] = p[i].r;` and the same for `g`, `b`, and `a`.
:::

:::hint
A second loop adds up `r[i]`. That loop reads the red plane in order, one byte after another, which is exactly what the new layout is for.
:::

:::hint
Each red value fits in an `unsigned char`, but the total does not: it can go far above 255. Keep the total in a `long`, the type the function returns.
:::

:::case name="planes filled"
Each plane gets one member from every pixel, in the same order as the pixels. If a plane looks shifted, check that you wrote to place `i` of the plane from pixel `i`.
:::

:::case name="red total over 255"
Three pixels with red 200 add up to 600. If you returned 88, the total was kept in an `unsigned char`, which wrapped around after 255. Use a `long`.
:::

:::case name="nothing extra"
The planes have room for 4 values, but only 3 pixels were given, so place 3 must stay as it was. Stop the loop at `i < n`.
:::
