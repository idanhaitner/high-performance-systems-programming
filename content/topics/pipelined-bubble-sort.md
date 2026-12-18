---
id: pipelined-bubble-sort
title: "A pipelined bubble sort, and OpenMP or Pthreads"
sources:
  - "Lecture 7 - OpenMP.pdf"
---

The previous lessons each showed one OpenMP tool on a small example. This lesson takes one hard problem and fixes it step by step: making bubble sort run in parallel. Every step uncovers a new bug, and each bug is one you have met before: a bad schedule, false sharing, a compiler that keeps a value in a register, and too many threads watching one variable. The lesson ends by comparing OpenMP with Pthreads.

## Bubble sort, one pass at a time

Bubble sort sorts an array by repeatedly walking through it and swapping neighbors that are in the wrong order. One walk from left to right is called a **pass**. Each pass carries the largest remaining value to the end, like a bubble rising:

```c
for (int pass = 0; pass < n - 1; pass++)
    for (int i = 0; i < n - 1 - pass; i++)
        if (a[i] > a[i + 1])
            swap(&a[i], &a[i + 1]);
```

Pass 0 compares n − 1 pairs, pass 1 compares n − 2, and so on. In total that is about n² / 2 comparisons, so for 100,000 elements, about 5 billion.

## The idea: start the next pass before this one ends

At first bubble sort looks completely serial: every comparison depends on the swap just before it. But look at what pass 1 needs. Its first comparison, of `a[0]` and `a[1]`, only needs pass 0 to be done with those two elements. Pass 0 finishes with them after its first two comparisons, and moves on to the right.

So pass 1 can start right behind pass 0, as long as it never **overtakes** it. Pass 2 can follow right behind pass 1, and so on. Each pass runs on its own thread, like workers on an assembly line, each one step behind the last. This way of splitting work is called a **pipeline**.

Here is the start of a run on `{10, 7, 6, 3, 1, 41, 61, 5}`. Pass 0 moves 10 to the right. As soon as pass 0 has moved past the first pair, pass 1 starts on it:

| Step | Array | What happened |
| --- | --- | --- |
| 0 | 10 7 6 3 1 41 61 5 | the start |
| 1 | 7 10 6 3 1 41 61 5 | pass 0 swapped 10 and 7 |
| 2 | 7 6 10 3 1 41 61 5 | pass 0 swapped 10 and 6; pass 1 can now begin at the front |
| 3 | 6 7 3 10 1 41 61 5 | pass 0 swapped 10 and 3, while pass 1 swapped 7 and 6 |

## Keeping each pass behind the one before

Each pass needs a way to know when the pass before it is done with an element. Give every element a counter: `count[k]` holds how many passes have finished with `a[k]`. All the counters start at 0.

Pair `i` of a pass uses `a[i]` and `a[i + 1]`. The pass ahead touches `a[i + 1]` for the last time in its own pair `i + 1`, and raises `count[i + 1]` right after. So pass `p` waits until `count[i + 1]` has reached `p`. That means passes 0 to `p − 1` have all finished with that element:

```c
int *count = calloc(n, sizeof *count);  /* count[k]: passes finished with a[k] */

#pragma omp parallel for
for (int pass = 0; pass < n - 1; pass++) {
    for (int i = 0; i < n - 1 - pass; i++) {
        if (pass > 0)
            while (count[i + 1] < pass)
                ;                            /* wait for the pass ahead */
        if (a[i] > a[i + 1])
            swap(&a[i], &a[i + 1]);
        count[i]++;                          /* this pass is done with a[i] */
    }
}
```

In the run above, pass 0 raises `count[1]` to 1 when it finishes its second pair. That is the moment pass 1 may start at the front.

This looks right. It has four problems.

## Problem 1: the wrong schedule

With the default schedule, thread 0 gets a block of passes, say 0 to 24, and runs them one after another. Pass 1 cannot start until thread 0 has finished all of pass 0, which is exactly the serial order you wanted to avoid. The pipeline needs each thread to take **one** pass at a time, so that passes 0, 1, 2, and 3 run together on four threads. That is `schedule(static, 1)` from the lesson on schedules:

```c
#pragma omp parallel for schedule(static, 1)
```

## Problem 2: false sharing, twice

`count` is an array of `int`s, 4 bytes each, so 16 counters share one 64-byte cache line. While pass `p` raises `count[i]`, the pass ahead raises `count[i + 2]`, on another core, in the same line. That is false sharing from Lecture 6, and the line moves between cores constantly.

The fix is to space the counters out, one per cache line. With `PAD = 16`, the counter of element `k` lives at `count[k * PAD]`, and the 15 `int`s after it are unused.

The array being sorted has the same problem. Pass `p` and pass `p − 1` work on elements only 2 apart, so they write the same cache line of `a` at the same time. The fix is to make each pass stay further behind: wait until the pass ahead has gone `GAP = 16` elements, a whole cache line, past you. Then two passes never write the same line of `a` at the same moment.

## Problem 3: the compiler waits forever

The program now sometimes hangs. Look at the waiting loop from the compiler's side:

```c
while (count[(i + 1) * PAD] < pass)
    ;
```

Nothing inside this loop changes `count`. The compiler does not know that another thread does, because a plain variable that another thread writes at the same time is a data race, and C lets the compiler assume races never happen. So with optimization on, it may read `count[...]` **once** into a register and test that register forever. The value in memory changes, but the loop never looks again.

The fix is to read the counter with an atomic read, which must go to memory every time:

```c
int seen;
do {
    #pragma omp atomic read seq_cst
    seen = count[(i + 1) * PAD];
} while (seen < pass);
```

The write on the other side must be atomic too, or it is still a data race:

```c
#pragma omp atomic update seq_cst
count[i * PAD]++;
```

The word `seq_cst` asks for the strictest ordering. It promises that when pass `p` sees the new count, it also sees every swap pass `p − 1` made before it raised the count. Without it, OpenMP's atomics only promise that the counter itself is updated safely.

:::check id=chk-spin-register
A thread waits with `while (ready == 0) ;`, where `int ready` is a plain shared variable that another thread will set to 1. The program is compiled with `-O2`. Why can the waiting thread loop forever, even after `ready` becomes 1?

- [ ] The cache keeps the old value of `ready`, because MESI does not update other cores
- [x] The compiler may load `ready` into a register once and test the register forever, since nothing in the loop changes it
- [ ] `-O2` removes all loops that have an empty body

Caches stay coherent, so memory is not the problem. The compiler may assume no other thread writes `ready` at the same time, because that would be a data race. Reading it with `#pragma omp atomic read`, or making it an `atomic_int`, forces a fresh read every time.
:::

## Problem 4: everyone watching the same counter

The version so far keeps one counter per **element**, and every pass raises every counter in turn. At the start, all the waiting passes check the same few counters near the front of the array, while the pass ahead keeps raising them. Many cores keep reading a cache line that one core keeps writing.

Recall from Lecture 6 that before a core can write a line, every other copy of that line must be made invalid. So each time the pass ahead raises a counter, it must first take the line away from all the waiting readers. The one pass that everyone is waiting for is the one that gets slowed down the most.

A better design keeps one counter per **pass** instead. `done[p * PAD]` counts how many pairs pass `p` has finished. Pass `p` reads only the counter of the pass ahead, `done[(p − 1) * PAD]`, and writes only its own. Each counter has exactly one writer and one reader, so no line is fought over by many cores.

Because the counter now counts pairs, the wait changes too. Before pair `i`, pass `p` waits until the pass ahead has finished `i + 1 + GAP` pairs, which are pairs 0 to `i + GAP`. Here is the whole function:

```c
#define PAD 16   /* 16 ints = 64 bytes: one counter per cache line */
#define GAP 16   /* stay one cache line of elements behind */

void pipeline_sort(int *a, int n) {
    int *done = calloc((size_t)n * PAD, sizeof *done);  /* done[p * PAD]: pairs pass p has finished */
    #pragma omp parallel for schedule(static, 1)
    for (int pass = 0; pass < n - 1; pass++) {
        int pairs = n - 1 - pass;                        /* this pass compares pairs 0 to pairs - 1 */
        for (int i = 0; i < pairs; i++) {
            if (pass > 0) {
                int need = i + 1 + GAP;                  /* the pass ahead must have finished pair i + GAP */
                if (need > pairs + 1)
                    need = pairs + 1;                    /* ... but it only has pairs + 1 pairs */
                int seen;
                do {
                    #pragma omp atomic read seq_cst
                    seen = done[(pass - 1) * PAD];
                } while (seen < need);
            }
            if (a[i] > a[i + 1]) {
                int t = a[i];
                a[i] = a[i + 1];
                a[i + 1] = t;
            }
            #pragma omp atomic update seq_cst
            done[pass * PAD]++;
        }
    }
    free(done);
}
```

1. `done` is set to zeros by `calloc`, with room for one 64-byte slot per pass.
2. `schedule(static, 1)` gives each thread one pass at a time.
3. Before each comparison, a pass waits for the pass ahead to be `GAP` pairs further along. Near the end of the array there are not that many pairs left, so it waits for the pass ahead to finish all of its pairs instead.
4. After each comparison, the pass raises its own counter for the pass behind it to see.

With enough threads for all the passes, each pass starts only `GAP` steps after the one before it, so the whole sort takes time proportional to n, not n². With fewer threads, each thread runs its passes one after another, and the gain is smaller.

:::check id=chk-pipeline-counter
In the per-pass design, the counter of pass `p` is `done[p * PAD]`, with `PAD = 16` and 4-byte `int`s. How many threads write each counter, and how many cache lines does a waiting pass read?

- [ ] Every thread writes every counter, and a waiting pass reads all the lines
- [x] Only the thread running pass `p` writes `done[p * PAD]`, and a waiting pass reads only the one line of the pass ahead of it
- [ ] Two threads write each counter, so it must be under `critical`

Each pass raises only its own counter and reads only its neighbor's. Because counters are 16 `int`s, or 64 bytes, apart, every counter has its own line, so no two passes write the same line.
:::

## Bubble sort is still bubble sort

Even pipelined, bubble sort does about n² / 2 comparisons. The threads only do them at the same time. A better serial algorithm, such as merge sort with about n × log₂ n comparisons, beats it easily for large arrays. The point of this example is the list of bugs, which appear in many parallel programs: the wrong schedule, false sharing, a waiting loop the compiler breaks, and too many threads watching one variable.

## OpenMP or Pthreads?

Both start threads that share one memory, and you can use both in one program. They differ in how much they do for you:

| Question | OpenMP | Pthreads |
| --- | --- | --- |
| How you write it | Add `#pragma omp` lines to ordinary code | Write thread functions, argument structures, create and join |
| Effort for common patterns | Small: loops, reductions, and tasks are built in | Large: you write the splitting and combining yourself |
| Control | Less: OpenMP decides how threads are made and reused | Full: you decide everything, including waiting with condition variables |
| Speed | Close to hand-written threads for common patterns | Can be faster, with careful work |

A simple rule: to make a loop or a recursive computation parallel with as little work as possible, use OpenMP. When you need fine control over each thread, such as a thread that waits for events or a custom way of handing out work, use Pthreads.

## What comes next

That is the end of Lecture 7. You can now start a team with `parallel`, split loops with `for`, choose `shared`, `private`, `firstprivate`, and `lastprivate`, combine results with `reduction`, balance uneven loops with `schedule`, protect shared updates with `critical`, `atomic`, and locks, and handle irregular work with tasks. The practice goes over these ideas with questions and four coding exercises.
