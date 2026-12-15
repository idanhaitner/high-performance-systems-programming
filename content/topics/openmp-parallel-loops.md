---
id: openmp-parallel-loops
title: "Splitting a loop: parallel for"
sources:
  - "Lecture 7 - OpenMP.pdf"
  - "ps8.pdf"
---

In the previous lessons every thread ran the whole parallel region. That is rarely what you want for a loop: four threads that each run all 1,000 iterations do the work four times, not four times faster. This lesson shows how to hand each thread only some of the iterations, which loops can be split this way, and which cannot.

## The problem: every thread runs the whole loop

```c
#pragma omp parallel num_threads(4)
{
    for (int i = 0; i < 4; i++)
        printf("%d\n", i);
}
```

Each of the 4 threads runs all 4 iterations, so this prints 16 lines: 0, 1, 2, 3 four times over, mixed together. The loop is repeated, not shared.

## The fix: `omp for`

Put `#pragma omp for` right before the loop, inside the region:

```c
#pragma omp parallel num_threads(4)
{
    #pragma omp for
    for (int i = 0; i < 4; i++)
        printf("%d\n", i);
}
```

Now OpenMP splits the 4 iterations among the 4 threads, and each iteration runs exactly once. This prints 4 lines, in some order. This splitting is called **work sharing**: the threads share the work of one loop instead of each doing all of it.

Because this pair of lines is so common, there is a short form that starts the team and splits the loop in one line:

```c
#pragma omp parallel for
for (int i = 0; i < 4; i++)
    printf("%d\n", i);
```

The loop counter `i` is automatically private, so each thread has its own. At the end of the loop the threads wait for each other, just like at the end of a region. Code after the loop can trust that every iteration is done.

:::check id=chk-parallel-for-count
A team of 4 threads runs a loop of 8 iterations that each print one line. How many lines are printed with `#pragma omp parallel` alone before the loop, and how many with `#pragma omp parallel for`?

- [ ] 8 and 8
- [x] 32 and 8
- [ ] 8 and 2

With `parallel` alone, each of the 4 threads runs all 8 iterations: 32 lines. `parallel for` splits the 8 iterations among the threads, so each runs once: 8 lines.
:::

## Which loops can be split

OpenMP can only split a loop if it knows, before the loop starts, exactly which iterations there are. So the loop must have the simple shape called a **canonical loop**:

- It is a `for` loop with one integer (or pointer) counter.
- The counter starts at a value, is compared with `<`, `<=`, `>`, or `>=` against a limit, and changes by a fixed step each time.
- The body does not change the counter or the limit, and does not leave early with `break`.

A `while` loop, or a `for` loop that stops when it finds something, does not have this shape.

Having the right shape is not enough. The iterations must also be **independent**: no iteration may need a result that another iteration of the same loop produces. Compare these two loops:

```c
/* A: independent */
#pragma omp parallel for
for (int i = 0; i < n; i++)
    b[i] = a[i] * 2;

/* B: each iteration needs the one before it */
for (int i = 1; i < n; i++)
    a[i] += a[i - 1];
```

In loop A each iteration reads `a[i]` and writes `b[i]`, its own element. Any thread can do any iteration at any time, so A can be split.

Loop B computes running totals, called a **prefix sum**: `a[i]` becomes the sum of all elements up to `i`. Iteration 5 needs the new `a[4]`, which iteration 4 writes. If two threads ran iterations 4 and 5 at the same time, iteration 5 could read the old `a[4]`. This is called a **loop-carried dependency**, and adding `parallel for` to loop B gives wrong answers.

:::definition id=def-loop-carried title="Loop-carried dependency" source="ps8.pdf"
A **loop-carried dependency** is when one iteration of a loop uses a value that another iteration of the same loop writes. A loop with one cannot be split among threads by simply adding `#pragma omp parallel for`.
:::

:::check id=chk-which-loop-splits
Which of these loops can be split among threads by adding `#pragma omp parallel for`, and still give the right answer? The arrays `a` and `b` do not overlap.

- [x] `for (int i = 0; i < n; i++) b[i] = a[i] + a[n - 1 - i];`
- [ ] `for (int i = 1; i < n; i++) a[i] = a[i] + a[i - 1];`
- [ ] `int i = 0; while (a[i] != 0) { b[i] = a[i]; i++; }`

The first loop only reads `a` and writes each `b[i]` once, so its iterations are independent. The second needs the new `a[i - 1]` from the iteration before. The third is a `while` loop whose length is not known in advance, so OpenMP cannot split it.
:::

## Turning a `while` into a `for`

Sometimes a `while` loop is a `for` loop in disguise. If you know how many times it runs, and each round is independent, rewrite it:

```c
/* before: OpenMP cannot split this */
int i = 0;
while (i < n) {
    b[i] = a[i] * 2;
    i++;
}

/* after: the same work, in canonical form */
#pragma omp parallel for
for (int i = 0; i < n; i++)
    b[i] = a[i] * 2;
```

A `while` loop whose stopping test depends on results computed inside it, like walking a linked list until `NULL`, cannot be rewritten this way. The lesson on tasks shows a different tool for it.

## Nested loops and `collapse`

With two nested loops, `parallel for` splits only the **outer** loop. Each thread runs the whole inner loop for the outer iterations it gets:

```c
#pragma omp parallel for
for (int r = 0; r < 2; r++)
    for (int c = 0; c < 4; c++)
        out[r][c] = f(r, c);
```

There are only 2 outer iterations, so at most 2 threads get any work, even in a team of 4. The other 2 wait.

The clause `collapse(2)` tells OpenMP to treat the two loops as one loop of 2 × 4 = 8 iterations, and split those:

```c
#pragma omp parallel for collapse(2)
for (int r = 0; r < 2; r++)
    for (int c = 0; c < 4; c++)
        out[r][c] = f(r, c);
```

Now all 4 threads get 2 cells each. `collapse` gives OpenMP more iterations to hand out. It does not make dependent iterations independent, so every cell must still be computable on its own.

:::check id=chk-collapse
A team of 8 threads runs `#pragma omp parallel for` on two nested loops: an outer loop of 3 iterations, and an inner loop of 100 iterations. How many threads get some work, without `collapse` and then with `collapse(2)`?

- [ ] 8 and 8
- [x] 3 and 8
- [ ] 3 and 3

Without `collapse`, only the 3 outer iterations are handed out, so at most 3 threads get work. With `collapse(2)` there are 3 × 100 = 300 iterations to share, enough for all 8 threads.
:::

## What comes next

Splitting a loop is easy when each iteration writes its own element. Many loops instead combine everything into one number, like a sum. The next lesson shows why that needs care, through a full example that computes π, and the clause that makes it both correct and fast.
