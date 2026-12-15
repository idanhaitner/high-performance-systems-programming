---
id: pulsestream-case-study
title: "One program, six versions: Lectures 1 to 6 in one project"
sources:
  - "ps7.html"
---

The lessons so far each taught one idea on a small example. This lesson follows one realistic program, called PulseStream, through six versions. Each version applies one idea from Lectures 1 to 6: data layout, single-core speed, threads, locks and atomics, and cache coherence. You will see which changes made it faster, which made it slower, and why. The program goes from 123 milliseconds to under 14 on a 4-core laptop.

## What the program computes

PulseStream reads 8,000,000 sensor readings. Each reading has:

- `valid`: 1 if the reading is usable, 0 if not. About 75% are valid.
- `bucket`: which of 4 zones the reading came from, 0 to 3.
- `value`: the measurement, a `double`.
- Some "cold" fields the analysis never reads: a timestamp, a sensor number, and a 32-character tag.

It works in two **phases**, two steps where the second needs the first one's result:

1. **Phase 1**: over all valid readings, count them, add up their values, and count how many fall in each zone. Then compute the mean, the sum divided by the count.
2. **Phase 2**: for every valid reading, compute its distance from the mean. If the distance is larger than 1.65, count it as an anomaly and call an expensive function, `anomaly_calibrate`, on it.

Phase 2 needs the mean, so it cannot start before Phase 1 has finished completely. Every version must give exactly the same counts as version 0, and sums within a tiny rounding tolerance.

The rule from Lecture 4 guides every step: make it correct, measure, find the bottleneck, fix that one thing, then check and measure again.

## Version 0: an array of structures

The first version stores each reading as one structure, in one big array:

```c
typedef struct {
    uint8_t  valid;      /* offset 0, then 7 bytes of padding */
    uint64_t timestamp;  /* offset 8, cold */
    uint8_t  bucket;     /* offset 16, then 3 bytes of padding */
    uint32_t sensor_id;  /* offset 20, cold */
    double   value;      /* offset 24, hot */
    char     tag[32];    /* offset 32, cold */
} TelemetryRecord;       /* sizeof is 64 */
```

Recall from Lecture 3 how alignment adds padding: `timestamp` must start at a multiple of 8, so 7 empty bytes follow `valid`. Each structure takes 64 bytes, a whole cache line. But the analysis reads only `valid`, `bucket`, and `value`: 10 bytes. So 54 of every 64 bytes that travel from memory are wasted. 8,000,000 records of 64 bytes are 512 MiB, much larger than any cache.

Version 0 took **123.3 ms**. A profiler, as in Lecture 4, showed where: almost all of the time was in the two phase loops, and none in reading options or printing results. There is no point speeding up code that takes 0% of the time.

## Version 1: fix one core first

Before adding threads, version 1 makes one core fast. Adding threads to a slow single-core loop only lets four cores wait for memory together.

**Structure of arrays.** Instead of one array of big structures, keep one array per field: `double value[n]`, `uint8_t valid[n]`, `uint8_t bucket[n]`. This is the structure of arrays layout from Lecture 3. Now a 64-byte cache line holds 8 values, or 64 flags, all of them used. The data the loops read shrinks from 512 MiB to 80 MiB.

**Four running sums.** `sum += value[i]` makes every addition wait for the one before it, a dependency chain from Lecture 4. Four separate sums, `s0` to `s3`, added together at the end, let the processor work on four additions at once.

**No branch in Phase 1.** `valid[i]` is random, so `if (valid[i])` is mispredicted often. Phase 1 multiplies instead: `s0 += value[i] * valid[i]` adds 0 for invalid readings, and `bins[bucket[i]] += valid[i]` counts without a branch. Phase 2 keeps its `if`, because skipping the expensive `anomaly_calibrate` call matters more than the occasional misprediction.

**`restrict`.** Marking the array pointers `restrict` tells the compiler they never overlap, so it can keep values in registers, as in Lecture 4.

Version 1 took **44.9 ms**, 2.75 times faster, still on one core.

:::check id=chk-ps7-aos-waste
A structure holds `uint8_t valid`, `uint64_t timestamp`, `uint8_t bucket`, `uint32_t sensor_id`, `double value`, and `char tag[32]`, and `sizeof` reports 64 bytes. A loop over an array of these structures reads only `valid`, `bucket`, and `value`. What fraction of the bytes that the loop brings from memory does it use?

- [ ] All of them, because the loop reads every structure
- [x] About 1 in 6: 10 useful bytes out of every 64
- [ ] About half, because three of the six fields are read

The cache always brings whole 64-byte lines. Each line holds one structure, and the loop uses 1 + 1 + 8 = 10 of its bytes. Keeping each field in its own array puts only useful bytes in each line.
:::

## Version 2: threads that race

Version 2 splits the readings into 4 ranges, one per thread, as in Lecture 5. Every thread adds into the **same** shared counters:

```c
s->valid_count++;          /* shared: a data race */
s->global_sum += value[i]; /* shared: a data race */
s->bins[bucket[i]]++;      /* shared: a data race */
```

On a small run of 100,000 readings, ThreadSanitizer reported data races on exactly these lines. The results were wrong in a chain:

- About a quarter of the updates were lost, so the count was 56,223 instead of 74,982.
- The wrong count gave a wrong mean, 23.49 instead of 20.00.
- The wrong mean made Phase 2 report 49,387 anomalies instead of 2,548.

One lost update in Phase 1 made every result of Phase 2 wrong. And it was not even fast: 110.9 ms, slower than one core in version 1.

## Version 3: correct, but slower than one core

Version 3 makes the updates safe in the most direct way.

- **3a, a mutex**: lock, update the three counters, unlock, for every valid reading. The result is correct, and it takes **336.9 ms**, 7.5 times slower than version 1. The threads spend their time waiting for each other at the lock.
- **3b, atomics**: `atomic_fetch_add` on the count and the zone counters, no mutex. Correct again, and **239.5 ms**, still 5.3 times slower than one core.

Why are atomics so slow here? Lecture 6 has the answer. An atomic add needs the cache line in state M on the core that adds. With four cores adding millions of times to the same counters, the line moves from core to core on almost every add. This is **true sharing**: the threads really do update the same variables, and the cache line acts like a hidden lock.

The lesson from this version: never synchronize inside a hot loop when each thread can compute its own partial result.

## Version 4: no locks, and still slow

Version 4 gives each thread its own zone counters, so no two threads update the same variable and no locks are needed:

```c
typedef struct {
    uint32_t bins[4];    /* 16 bytes */
} UnpaddedBins;

UnpaddedBins all_bins[4];    /* thread t writes only all_bins[t] */
```

ThreadSanitizer finds no race, and the result is correct. It took **25.3 ms**, but Phase 1 was **slower** with 4 threads than with 1. The reason is in the sizes: 4 threads × 16 bytes = 64 bytes, so all four threads' counters sit in one cache line. Each write by one core takes the line away from the other three. This is **false sharing**, from Lecture 6: different variables, one line.

:::check id=chk-ps7-false-sharing
Four threads each count into their own `uint32_t bins[4]`, stored together in one array of four such structures that starts at a multiple of 64. Each thread writes only its own `bins`. Why is this slower than it should be?

- [ ] Two threads sometimes write the same `bins` element, so updates are lost
- [x] The four structures take 64 bytes together, one cache line, so every write moves that line between cores
- [ ] `uint32_t` counters cannot be written by several threads at the same time

Each structure is 4 × 4 = 16 bytes, and four of them fill exactly one 64-byte line. The variables are separate, but the line is shared, so each write takes it away from the other cores.
:::

## Version 5: the full design

The last version puts every lesson together:

1. **Count in local variables.** During each phase, a thread adds only into its own local variables, which live on its own stack. Nothing shared is touched inside the loop.
2. **Publish once, to a padded slot.** At the end of a phase, each thread writes its totals once into its own slot of a shared array. Each slot starts with `_Alignas(64)`, the C11 spelling of `alignas(64)`, so every slot has a cache line of its own and there is no false sharing.
3. **One team of threads, two barriers.** The threads are created once and run both phases:
   - All threads do Phase 1 and write their slots.
   - **Barrier 1**: wait until every slot is written.
   - Thread 0 alone adds up the slots and computes the mean.
   - **Barrier 2**: wait until the mean is ready, so no thread starts Phase 2 with an old mean.
   - All threads do Phase 2 with the mean, and write their anomaly counts to their slots.
4. **Dynamic work for uneven data.** When the anomalies are bunched in the last quarter of the data, static ranges leave three threads idle while one does the expensive calls. Instead, threads take chunks of 4,096 readings from a shared counter with `atomic_fetch_add`, which is the dynamic schedule of Lecture 7. The counter is changed only about 2,000 times in total, so it costs almost nothing.

Why two barriers and not one? Without barrier 1, thread 0 could add up the slots before the other threads finished writing them. Without barrier 2, a thread could start Phase 2 before thread 0 had stored the new mean.

Version 5 took **14.3 ms** with ranges fixed in advance, and **13.6 ms** with dynamic chunks: 9 times faster than version 0, and 25 times faster than the mutex version.

:::check id=chk-ps7-two-barriers
In version 5, every thread finishes Phase 1, then thread 0 alone computes the mean from all the threads' slots, then every thread starts Phase 2 using that mean. Where are barriers needed?

- [ ] Only after Phase 2, so the main thread can print the results
- [x] Before thread 0 adds the slots, and again before Phase 2 starts
- [ ] Nowhere, because each thread writes only its own slot

The first barrier makes sure every slot is written before thread 0 reads them. The second makes sure the mean is written before any thread uses it. Writing only your own slot avoids races between writers, but not reading a value before it exists.
:::

## All the numbers

Measured on a 4-core laptop, the middle value of 5 runs:

| Version | Threads | Time | Correct? |
| --- | --- | --- | --- |
| 3a: mutex in the loop | 4 | 336.9 ms | yes |
| 3b: shared atomics | 4 | 239.5 ms | yes |
| 0: array of structures | 1 | 123.3 ms | yes, the reference |
| 2: shared counters, no locks | 4 | 110.9 ms | **no** |
| 1: structure of arrays, four sums | 1 | 44.9 ms | yes |
| 4: per-thread counters, one line | 4 | 25.3 ms | yes |
| 5: local sums, padded slots, barriers | 4 | 14.3 ms | yes |
| 5 with dynamic chunks | 4 | 13.6 ms | yes |

Two versions with 4 threads were slower than one well-written thread. Threads only help once the single-thread code is good and the threads stop fighting over cache lines.

## Six rules for fast parallel C

1. **Check first, measure always.** Keep a simple correct version to compare against, run ThreadSanitizer and AddressSanitizer, and report the middle value of several runs.
2. **Design the data layout first.** Keep the data the loop reads close together, as a structure of arrays, so every byte the cache brings is used.
3. **Make one core fast before using many.** Use `restrict`, several running sums, and no unpredictable branches around cheap work.
4. **Keep locks and shared atomics out of hot loops.** Add into local variables, and combine once at the end.
5. **Give each thread its own cache line** for anything it writes that sits next to another thread's data.
6. **Match the coordination to the work.** Barriers separate phases, and dynamic chunks handle uneven work.

## Practice

:::problem id=prac-pulsestream-diagnose title="Name the slowdown" source="ps7.html" kind=exercise solution_origin=derived
Each sentence describes one version of a two-phase program that runs on 4 threads and processes 8,000,000 readings. Name what slows it down.

:::check id=prac-pulsestream-diagnose-q1
Every thread runs `atomic_fetch_add(&shared_count, 1)` for each valid reading. The result is right, but 4 threads are 5 times slower than 1. The cause is {{=true sharing|false sharing|a data race}}.

All four threads really update the same counter, so its cache line must move to each core for every add. That is true sharing.
:::

:::check id=prac-pulsestream-diagnose-q2
Each thread counts into its own `uint32_t bins[4]`, and the four threads' arrays sit next to each other in memory. No two threads write the same variable, but the loop got slower when threads were added. The cause is {{=false sharing|true sharing|a data race}}.

Four arrays of 16 bytes fill one 64-byte cache line, so every write by one core takes the line away from the others, even though the variables are different.
:::

:::check id=prac-pulsestream-diagnose-q3
Each record is a 64-byte structure, and the loop reads only 10 bytes of it. The fix that helped most on one core was {{=storing each field in its own array|adding more threads|using a mutex}}.

The cache brings whole 64-byte lines, so with one structure per line, 54 of every 64 bytes are wasted. One array per field, a structure of arrays, fills every line with data the loop uses.
:::
:::

## What comes next

That is the end of Lecture 6. Its practice has questions, coding exercises, and a lab where you time false sharing on your own computer. The next lecture shows OpenMP, which builds the patterns of version 5, such as private sums combined at the end, dynamic chunks, and barriers between phases, into one-line instructions to the compiler.
