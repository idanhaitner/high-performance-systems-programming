---
id: openmp-reduction
title: "Adding up across threads: from a π program to reduction"
sources:
  - "Lecture 7 - OpenMP.pdf"
  - "ps8.pdf"
---

The previous lesson split loops whose iterations each write their own element. This lesson is about the other common kind of loop: one that adds everything into a single total. You will follow one program, which computes π, through four parallel versions. Each version fixes a problem in the one before, and the last one needs a single clause.

## The program: π as a sum of thin rectangles

A fact from calculus: the area under the curve 4 / (1 + x²), between x = 0 and x = 1, is exactly π. You can estimate an area by cutting it into many thin rectangles and adding up their areas. Each rectangle has width `step`, and its height is the curve's value at the middle of its slice.

```c
long num_steps = 100000000;          /* one hundred million rectangles */
double step = 1.0 / (double)num_steps;
double sum = 0.0;

for (long i = 0; i < num_steps; i++) {
    double x = (i + 0.5) * step;     /* the middle of slice i */
    sum += 4.0 / (1.0 + x * x);      /* the height there */
}
double pi = step * sum;              /* width times total height */
```

1. `x` is the middle of slice `i`. Adding 0.5 moves from the slice's left edge to its middle.
2. `sum` adds up all the heights.
3. Multiplying by the width once at the end gives the total area, about 3.141593.

On one test machine this loop took **1.83 seconds**. Every iteration adds into the same `sum`, so splitting it among threads is not as simple as adding `parallel for`.

## Version 1: one slot per thread

A first idea: give each thread its own slot in an array, so no two threads write the same variable. Each thread starts at its own ID and jumps forward by the team size, so thread 0 takes slices 0, 4, 8, and so on.

```c
#define MAX_THREADS 4
double sum[MAX_THREADS] = {0};
int team;

omp_set_num_threads(MAX_THREADS);
#pragma omp parallel
{
    int id = omp_get_thread_num();
    #pragma omp single
    team = omp_get_num_threads();      /* the team may be smaller than asked */

    for (long i = id; i < num_steps; i += team) {
        double x = (i + 0.5) * step;
        sum[id] += 4.0 / (1.0 + x * x);
    }
}
double pi = 0.0;
for (int t = 0; t < team; t++)
    pi += step * sum[t];
```

This version is correct, and it gets faster with 2 threads. Then it stops:

| Threads | 1 | 2 | 3 | 4 |
| --- | --- | --- | --- | --- |
| Seconds | 1.86 | 1.03 | 1.08 | 0.97 |

Why does a third and a fourth thread barely help? Look at where the slots are in memory. `sum` holds 4 `double`s of 8 bytes each, 32 bytes in a row, so all four slots sit in **one 64-byte cache line**. Every `sum[id] +=` writes that line. Recall from Lecture 6 that a core must hold a line in state M to write it, so the line keeps moving from core to core. This is **false sharing**: the threads write different variables, but the hardware treats them as one.

:::check id=chk-pi-false-sharing
Four threads each add into their own element of `double sum[4]`, which starts at an address that is a multiple of 64, inside a long loop. Why can this run barely faster than with two threads?

- [ ] The threads overwrite each other's elements, so the work is repeated
- [x] All four elements are in one 64-byte cache line, so the line moves between the cores on almost every write
- [ ] `double` additions cannot run on several cores at the same time

The result is correct, because each thread writes only its own element. But 4 × 8 = 32 bytes fit in one cache line, and every write needs that line in state M on the writing core. The cores spend their time passing the line around.
:::

## Version 2: one cache line per thread

The fix from Lecture 6: give each thread its own cache line. A simple way is to make each slot a whole row of 8 `double`s, 64 bytes, and use only the first one:

```c
double sum[MAX_THREADS][8] = {{0}};
/* ... the same loop, but writing ... */
sum[id][0] += 4.0 / (1.0 + x * x);
```

This wastes 56 bytes per thread, which does not matter. Speed now grows with every thread:

| Threads | 1 | 2 | 3 | 4 |
| --- | --- | --- | --- | --- |
| Seconds | 1.86 | 1.01 | 0.69 | 0.40 |

It works, but the code is clumsy: an array with unused space, a `single`, a jump by the team size, and a final loop to add the slots.

## Version 3: a local sum and one `critical` add

A cleaner idea: each thread adds into a **local** variable, which lives in its own stack and never causes false sharing. At the end, each thread adds its local sum into the shared result once. That single add must not race, so it goes under `#pragma omp critical`, which lets only one thread at a time run the next statement:

```c
double pi = 0.0;
#pragma omp parallel
{
    int id = omp_get_thread_num();
    int team = omp_get_num_threads();
    double local = 0.0;
    for (long i = id; i < num_steps; i += team) {
        double x = (i + 0.5) * step;
        local += 4.0 / (1.0 + x * x);
    }
    #pragma omp critical
    pi += local * step;
}
```

It runs as fast as version 2, 0.40 seconds with 4 threads, and it is much easier to read. The `critical` costs almost nothing, because each thread passes through it only once. The lesson on synchronization covers `critical` in detail.

## Version 4: `reduction`

This pattern, where each thread keeps a private total and the totals are combined at the end, is so common that OpenMP does it for you. The clause `reduction(+:sum)` says: give each thread a private `sum`, and at the end of the loop, add all of them into the shared one.

```c
double sum = 0.0;
#pragma omp parallel for reduction(+:sum)
for (long i = 0; i < num_steps; i++) {
    double x = (i + 0.5) * step;
    sum += 4.0 / (1.0 + x * x);
}
double pi = step * sum;
```

Compare it with the one-thread loop at the top of this lesson: the only change is one line. That is the main promise of OpenMP, parallel code that still reads like the plain version. With 4 threads it took 0.45 seconds, about as fast as versions 2 and 3.

:::definition id=def-reduction title="Reduction" source="Lecture 7 - OpenMP.pdf"
A **reduction** combines many values into one with an operation such as + or max. The clause `reduction(op:var)` gives each thread a private copy of `var`, starting at the neutral value of `op`, and at the end combines all the copies and the original value of `var` with `op`.
:::

## What the reduction does, step by step

Take the array `{4, -2, 7, 3, 0, 8, 6, -1}` and add it with 4 threads, 2 elements each:

| Thread | Its elements | Its private `sum` |
| --- | --- | --- |
| 0 | 4, -2 | 2 |
| 1 | 7, 3 | 10 |
| 2 | 0, 8 | 8 |
| 3 | 6, -1 | 5 |

1. Each private `sum` starts at 0, the **neutral value** of +: the value that changes nothing when you add it.
2. Each thread adds only into its own copy, so there is no race.
3. At the end OpenMP combines the copies **and the original**: if `sum` was 0 before the loop, it ends as 0 + 2 + 10 + 8 + 5 = 25. If it was 100, it ends as 125.

Why not just `private(sum)`? A private copy is thrown away at the end, so the partial sums would be lost, and the copies would not even start at 0.

:::check id=chk-reduction-start
An `int total = 50;` is followed by `#pragma omp parallel for reduction(+:total)` over a loop that adds the numbers 1 to 10 into `total`, with 4 threads. What is `total` after the loop?

- [ ] 55, because each private copy starts at 0
- [x] 105, because the original 50 is combined with the 55 the threads add
- [ ] 255, because each of the 4 threads starts from 50

Each private copy starts at 0, the neutral value of +, so the four copies together hold 1 + 2 + ... + 10 = 55. At the end the copies are added to the original value 50, giving 105.
:::

## Other operations

The operation decides the starting value of each private copy:

| Operation | Each copy starts at | Typical use |
| --- | --- | --- |
| `+` | 0 | sums and counts |
| `*` | 1 | products |
| `min` | the largest value the type can hold | smallest element |
| `max` | the smallest value the type can hold | largest element |
| `&&` (logical and) | 1 (true) | "are all of them ...?" |
| logical or | 0 (false) | "is any of them ...?" |
| `&` (bitwise and) | all bits 1 | bit masks |
| bitwise or | all bits 0 | bit masks |
| `^` (bitwise xor) | all bits 0 | bit masks |

You write the operation before the colon. Logical or is written `||`, as in `reduction(||:found)`, and bitwise or is written `|`, as in `reduction(|:mask)`.

One loop can have several reductions at once:

```c
int sum = 0, positives = 0, biggest = INT_MIN;
#pragma omp parallel for reduction(+:sum, positives) \
                         reduction(max:biggest)
for (int i = 0; i < n; i++) {
    sum += a[i];
    positives += (a[i] > 0);
    if (a[i] > biggest)
        biggest = a[i];
}
```

The `\` at the end of the first line continues the `#pragma` on the next line. For the array `{4, -2, 7, 3, 0, 8, 6, -1}` this gives `sum = 25`, `positives = 5`, and `biggest = 8`. `INT_MIN` comes from `<limits.h>`.

:::trap
Floating-point addition gives slightly different results when you change the order of the additions, because each step rounds. A reduction adds the partial sums in a different order than the one-thread loop. Expect the last few digits of a `double` sum to differ, and compare results with a small tolerance, not with `==`.
:::

:::check id=chk-reduction-any
A loop checks whether any element of `int a[n]` is negative, by setting a flag when it finds one. Which reduction fits it, so that the flag ends as 1 when there is at least one negative element and 0 otherwise?

- [ ] `int found = 1;` with `reduction(&&:found)` and `found = found && (a[i] < 0);`
- [x] `int found = 0;` with `reduction(||:found)` and `found = found || (a[i] < 0);`
- [ ] `int found = 0;` with `reduction(+:found)` and `found = (a[i] < 0);`

"Is any element negative" is an OR over all elements, so each copy starts at 0 and becomes 1 as soon as it sees a negative element. The `&&` version asks whether **all** elements are negative. The `+` version overwrites the copy on every iteration, so it only remembers the last element each thread saw.
:::

## Practice

:::problem id=prac-one-pass-stats title="Four answers from one loop" source="ps8.pdf" kind=exercise solution_origin=derived
One parallel loop runs over `int a[8] = {4, -2, 7, 3, 0, 8, 6, -1}` with 4 threads and these clauses: `reduction(min:lo)`, `reduction(||:any_negative)`, and `reduction(&&:all_non_negative)`. Before the loop, `lo = INT_MAX`, `any_negative = 0`, and `all_non_negative = 1`. Each iteration runs `if (a[i] < lo) lo = a[i];`, then `any_negative = any_negative || (a[i] < 0);`, then `all_non_negative = all_non_negative && (a[i] >= 0);`.

:::check id=prac-one-pass-stats-q1
After the loop, `lo` is {{=-2|-1|0}}.

The smallest element is -2. Each thread's copy starts at the largest `int` and ends at the smallest element it saw, and the smallest of those, together with the original `INT_MAX`, is -2.
:::

:::check id=prac-one-pass-stats-q2
`any_negative` ends as {{=1|0}} and `all_non_negative` ends as {{=0|1}}.

Two elements, -2 and -1, are negative. So at least one copy of `any_negative` becomes 1, and the OR of all copies is 1. The copies of `all_non_negative` that saw a negative element become 0, and the AND of all copies is 0.
:::
:::

## What comes next

The π loop has iterations that all cost the same. When some iterations take much longer than others, the way OpenMP hands them out starts to matter. The next lesson shows how to choose it.
