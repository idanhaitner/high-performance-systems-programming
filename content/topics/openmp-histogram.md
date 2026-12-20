---
id: openmp-histogram
title: "One histogram, seven ways: what synchronization costs"
sources:
  - "ps9.pdf"
---

The lessons so far showed each way of protecting shared data on its own. This lesson puts them side by side on one small job, a histogram, and measures them. You will see that one correct version can be hundreds of times slower than another correct version, and that the fastest version is the one that hardly synchronizes at all.

## The job

A **histogram** counts how many values fall into each group, called a **bin**. Here every value is 0, 1, 2, or 3, so there are 4 bins. For the 12 values

```
0 2 1 3 2 0 1 2 3 0 2 1
```

the counts are: bin 0 holds 3, bin 1 holds 3, bin 2 holds 4, and bin 3 holds 2.

Each value can be read on its own, so the loop looks easy to split. The catch is the writes: many values go to the same bin, so several threads may add to the same counter at the same moment.

## Version 0: one thread

```c
uint64_t hist[4] = {0};
for (size_t i = 0; i < n; i++)
    hist[data[i]]++;
```

This is the **baseline**: the answer every other version must match exactly, bin by bin, and the time every other version is compared with.

## Version 1: just add `parallel for`

```c
uint64_t hist[4] = {0};
#pragma omp parallel for
for (size_t i = 0; i < n; i++)
    hist[data[i]]++;
```

This is wrong. `hist[b]++` is a read, an add, and a write. Two threads can both read 5 from the same bin, both add 1, and both write 6, so one count is lost. This is a **data race**, and its result can change from run to run. There is no point timing it.

Check the result bin by bin, not just the total of all bins. A version that put the right number of counts in the wrong bins would have the right total and still be wrong.

## Versions 2 to 5: protect every update

Each of these does exactly `n` protected updates. Only the tool changes.

```c
/* V2: one named critical section */
#pragma omp parallel for schedule(static)
for (size_t i = 0; i < n; i++) {
    unsigned b = data[i];
    #pragma omp critical(hist_update)
    hist[b]++;
}

/* V3: one lock for the whole histogram */
#pragma omp parallel for schedule(static)
for (size_t i = 0; i < n; i++) {
    unsigned b = data[i];
    omp_set_lock(&L);
    hist[b]++;
    omp_unset_lock(&L);
}

/* V4: one lock per bin */
#pragma omp parallel for schedule(static)
for (size_t i = 0; i < n; i++) {
    unsigned b = data[i];
    omp_set_lock(&locks[b]);
    hist[b]++;
    omp_unset_lock(&locks[b]);
}

/* V5: atomic */
#pragma omp parallel for schedule(static)
for (size_t i = 0; i < n; i++) {
    unsigned b = data[i];
    #pragma omp atomic update
    hist[b]++;
}
```

In V3 and V4 the locks are made with `omp_init_lock` before the loop and freed with `omp_destroy_lock` after it.

## Version 6: private histograms, merged at the end

Instead of protecting every update, give each thread its own 4 bins. A thread counts only into its own bins, so no two threads ever write the same counter, and nothing needs protecting inside the loop. At the end, add the threads' bins together, bin by bin.

```c
typedef struct {
    _Alignas(64) uint64_t bin[4];   /* each row starts a new cache line */
} Row;
Row local[MAX_THREADS] = {0};

#pragma omp parallel
{
    int t = omp_get_thread_num();
    #pragma omp for
    for (size_t i = 0; i < n; i++)
        local[t].bin[data[i]]++;
}

/* after the region: merge */
for (int t = 0; t < threads; t++)
    for (int b = 0; b < 4; b++)
        hist[b] += local[t].bin[b];
```

1. `_Alignas(64)` makes each thread's row start on its own 64-byte cache line. Without it, the rows of all threads would sit in one line, and the cores would keep taking that line from each other. That is false sharing, from Lecture 6.
2. The merge does only `threads × 4` additions, for example 16 with 4 threads, instead of a protected update for each of the `n` values.
3. The merge runs after the region ends, so every thread has finished counting before it starts.

This is the same idea as `reduction`, done by hand. With OpenMP 4.5 or later you could also write `reduction(+:hist[:4])` on the loop and let OpenMP make the private copies.

## Version 7: the same with Pthreads

For comparison, a Pthreads version splits the values into ranges by hand, starts the threads with `pthread_create`, protects `hist[b]++` with one `pthread_mutex_t`, and waits with `pthread_join`. It is the same algorithm as V3, but you write the splitting, starting, and waiting yourself.

## Measuring fairly

A time only means something if every version is measured the same way:

1. **Same input.** One million values, made once before any timing starts.
2. **Same settings.** The same compiler, the same optimization flags, and 1, 2, and 4 threads.
3. **Measure carefully.** Run each version once to warm up, then time it 3 times with `omp_get_wtime()` and keep the **median**, the middle one of the 3 times.
4. **Check outside the timing.** After each run, compare all 4 bins with the baseline. Making the input and checking the answer are not part of the time.

## The measured times

These times come from one laptop, in milliseconds, each the median of 3 runs. The values were spread evenly over the 4 bins:

| Version | 1 thread | 2 threads | 4 threads |
| --- | --- | --- | --- |
| V0 one thread | 0.658 | | |
| V2 critical | 19.781 | 54.213 | 88.863 |
| V3 one lock | 18.853 | 64.894 | 136.139 |
| V4 lock per bin | 17.768 | 23.659 | 88.634 |
| V5 atomic | 6.449 | 7.619 | 19.484 |
| V6 private + merge | 0.673 | 0.471 | 0.470 |
| V7 Pthreads mutex | 19.694 | 50.071 | 48.412 |

What the numbers show:

- **Protecting each update is expensive even alone.** With 1 thread, nobody ever waits, yet `critical` is about 30 times slower than V0. Taking and releasing a lock costs far more than the `++` it protects.
- **More threads made the protected versions slower.** `critical` went from about 20 ms to about 89 ms with 4 threads. The threads spend their time waiting for each other and passing the counters' cache line between cores.
- **`atomic` was the fastest protected version**, because each update is one machine instruction instead of a lock and an unlock. With 4 threads it was still more than 25 times slower than V0.
- **Only V6 got faster than V0.** It does almost no synchronization, so the threads really work at the same time.

## When most values go to one bin

The same test was run with about 95% of the values in bin 0, with 4 threads:

| Version | Spread evenly (ms) | 95% in bin 0 (ms) |
| --- | --- | --- |
| V0 one thread | 0.731 | 2.344 |
| V2 critical | 88.863 | 68.142 |
| V3 one lock | 136.139 | 131.989 |
| V4 lock per bin | 88.634 | 142.002 |
| V5 atomic | 19.484 | 17.547 |
| V6 private + merge | 0.470 | 0.618 |
| V7 Pthreads mutex | 48.412 | 47.316 |

Look at V4. With the values spread out, one lock per bin let threads on different bins go ahead together. With almost every value in bin 0, almost every thread wants the same lock, so the extra locks no longer help, and V4 became the slowest version. More locks lower the chance of two threads blocking each other. They do not promise a faster program: that depends on the data.

These are measurements of one machine. Some explanations, such as how much of the cost is the cache line moving between cores, are likely reasons, not something these numbers prove. Other hardware, compilers, and inputs give other times, so measure on yours.

:::problem id=prac-histogram-pick title="Pick the tool" source="ps9.pdf" kind=exercise solution_origin=derived
Each sentence describes a piece of a parallel program. Pick the best first choice.

:::check id=prac-histogram-pick-q1
Many threads each add 1 to one shared `long hits`, once per item, and nothing else changes with it. The best first choice is {{=atomic|critical|a barrier}}.

A single update of one variable is exactly what `atomic` protects, with one machine instruction instead of a lock.
:::

:::check id=prac-histogram-pick-q2
Many threads count values into 8 bins, and the only thing needed is the 8 totals at the end. The best first choice is {{=a private set of bins per thread merged at the end|one lock for all 8 bins|one lock per bin}}.

The counts can be collected separately and added at the end, so no thread needs to wait during the loop. Every lock, even one per bin, makes each update slow.
:::

:::check id=prac-histogram-pick-q3
Step 2 of a parallel region reads every element that step 1 wrote, and both steps are `#pragma omp for` loops. Between them you need {{=the implicit barrier at the end of step 1's loop|a critical section around step 2|nothing since the arrays are shared}}.

Step 2 may only start when all of step 1 is written. The implicit barrier at the end of step 1's loop gives exactly that, as long as `nowait` does not remove it.
:::
:::

## Choosing a tool

Start from what must be protected, not from which tool is fastest:

| What the code needs | Start with |
| --- | --- |
| One update of one variable | `atomic` |
| Several steps that must happen together | `critical` or a lock |
| Independent data, with threads blocking each other on one lock | named `critical` sections, or one lock per item |
| A second step that reads the first step's results | a barrier, often the implicit one |
| Totals that can be collected separately | `reduction`, or private copies merged at the end |

## What comes next

That is the end of Lecture 7. You can now start a team with `parallel`, split loops with `for`, choose `shared`, `private`, `firstprivate`, and `lastprivate`, combine results with `reduction`, balance uneven loops with `schedule`, protect shared updates with `critical`, `atomic`, and locks, wait only where a step depends on another, handle irregular work with tasks, and measure what each choice costs. The practice goes over these ideas with questions and five coding exercises. The next lecture moves the work from the processor's few cores to the thousands of small cores of a graphics card.
