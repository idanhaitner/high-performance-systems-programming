---
id: openmp-shared-and-private
title: "Shared and private variables"
sources:
  - "ps8.pdf"
  - "Lecture 7 - OpenMP.pdf"
---

The previous lesson started a team of threads with one line. This lesson answers the first question you must ask about every variable a parallel region touches: do all the threads use **one** copy of it, or does each thread get a copy of its **own**? Getting this wrong is the most common OpenMP bug.

## One box or many boxes

Think of a variable as a box in memory with a name on it. In a parallel region there are two possibilities:

- **Shared**: there is one box, and every thread reads and writes that same box.
- **Private**: every thread gets its own box with the same name. What one thread puts in its box, no other thread sees.

The difference is in memory, not in the name. The same name `x` can mean one box or four boxes, depending on how the region was written.

## The default rule

Without any extra words, OpenMP decides like this:

1. A variable declared **before** the region, outside it, is **shared**.
2. A variable declared **inside** the region is **private**, because each thread runs the declaration itself.
3. The counter of a loop that OpenMP splits among the threads, which you will meet in the next lesson, is private.

```c
int total = 0;                 /* declared outside: shared */
#pragma omp parallel
{
    int local = 0;             /* declared inside: private */
    local++;                   /* safe: each thread has its own local */
    total++;                   /* DATA RACE: all threads change one total */
}
```

With 4 threads, every `local` ends at 1. But `total` is not certain to end at 4. Recall from Lecture 5 that `total++` is three steps: read, add, write. Two threads can both read 0 and both write 1, and one update is lost. This is a **data race**, and in C a data race means the behavior is undefined.

:::check id=chk-shared-default
A region is written as `int hits = 0; #pragma omp parallel { int mine = omp_get_thread_num(); hits += mine; }`, with no other clauses. Which statement is true?

- [ ] Both `hits` and `mine` are private, because the region uses them
- [x] `hits` is shared and `mine` is private, so `hits += mine` is a data race
- [ ] Both are shared, so `mine` is overwritten by every thread

`hits` is declared before the region, so all threads share one `hits`, and adding to it from several threads at once is a race. `mine` is declared inside, so each thread has its own.
:::

## Saying it yourself: four clauses

A **clause** is an extra word you add to a `#pragma omp` line to change how it works. Four clauses choose how a variable that was declared outside the region behaves inside it. They differ in three ways: is there a separate box, what is in it at the start, and what is kept at the end?

| Clause | Boxes | Value at the start | Value after the region |
| --- | --- | --- | --- |
| `shared(x)` | One box for all threads | The original value | Every change stays |
| `private(x)` | A new box per thread | Not set: garbage, like any uninitialized local | The original is unchanged |
| `firstprivate(x)` | A new box per thread | A copy of the original value | The original is unchanged |
| `lastprivate(x)` | A new box per thread | Not set | The value from the last iteration of the loop |

`lastprivate` only makes sense on a loop that OpenMP splits, because it needs a "last iteration". "Last" means last in the loop's own order, the iteration with the largest counter. It does not mean the thread that happened to finish last.

## `shared` and `private`, side by side

```c
int x = 10;
#pragma omp parallel shared(x) num_threads(4)
{
    printf("%d\n", x);
}
printf("%d\n", x);
```

All 4 threads read the one shared `x`, so this prints `10` four times, and then `10` once more after the region. Sharing is fine for input that the threads only read.

```c
int x = 10;
#pragma omp parallel private(x) num_threads(4)
{
    x = omp_get_thread_num();
    printf("%d\n", x);
}
printf("%d\n", x);
```

Each thread has its own `x` and sets it to its own ID, so the region prints 0, 1, 2, and 3 in some order. After the region the original `x` is untouched and prints `10`. Note the order of lines inside the region: each thread **writes** its private `x` before reading it. A private copy starts with no value, so reading it first would read garbage.

:::trap
A private copy of a pointer is a new box holding an address. It does not copy the data the pointer points to. Two threads with private copies of `p` that hold the same address still share the array or structure behind it.
:::

## `firstprivate` and `lastprivate`, side by side

```c
int x = 10;
#pragma omp parallel firstprivate(x) num_threads(4)
{
    x += 5;
    printf("%d\n", x);
}
printf("%d\n", x);
```

Each thread's copy starts at 10, so each one prints `15`. The original is never changed, so the last line prints `10`.

`lastprivate` needs a loop that is split among the threads. The line `#pragma omp parallel for` does that: it starts a team and gives each thread some of the loop's iterations instead of all of them. The next lesson covers it in full.

```c
int x = -1;
#pragma omp parallel for lastprivate(x)
for (int i = 0; i < 4; i++) {
    x = i * 10;
}
printf("%d\n", x);
```

The loop's iterations are spread over the threads. The last iteration in loop order is `i = 3`, which sets its copy to 30. `lastprivate` copies that value out, so the program prints `30`, no matter which thread ran `i = 3` or when it finished.

:::problem id=prac-scope-quiz title="Guess before you run" source="ps8.pdf" kind=exercise solution_origin=derived
Four threads run this loop. The clause `schedule(static, 1)` gives each thread one iteration at a time, in turn, so thread 0 runs `i = 0`, thread 1 runs `i = 1`, and so on:

```c
int base = 10, last = -1, out[4];
#pragma omp parallel for firstprivate(base) lastprivate(last) shared(out) schedule(static, 1)
for (int i = 0; i < 4; i++) {
    int tmp = base + i;
    out[i] = tmp;
    last = tmp;
}
```

:::check id=prac-scope-quiz-q1
After the loop, `base` is {{=10|13|garbage}}.

`firstprivate` copies `base` into each thread's copy but never copies it back, so the original keeps 10.
:::

:::check id=prac-scope-quiz-q2
After the loop, `last` is {{=13|-1|the value from whichever thread finished last}}.

`lastprivate` copies out the value from iteration `i = 3`, the last in loop order, which is `10 + 3 = 13`.
:::

:::check id=prac-scope-quiz-q3
The writes to `out` {{=are not a data race|are a data race}}.

Every iteration writes a different element of `out`, so no two threads touch the same box.
:::
:::

## Choosing

- Data that the threads only **read**: leave it shared.
- A helper variable each thread needs for itself: declare it **inside** the region. If it needs the starting value from outside, use `firstprivate`.
- A result each thread adds to: keep it private while the loop runs, and combine the copies at the end. The lesson after next shows the clause that does this for you.
- A shared variable that threads **write**: this needs one of the tools from later in this lecture, or it is a data race.

## What comes next

So far every thread runs the whole region. The next lesson gives each thread only part of a loop, which is how most OpenMP programs get their speed.
