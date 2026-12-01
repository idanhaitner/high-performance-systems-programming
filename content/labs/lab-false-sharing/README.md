---
title: "Lab: time false sharing"
---

Two threads that never touch the same variable can still slow each other down, if their variables sit in the same 64-byte cache line. In this lab you measure that on your own computer. Four threads each add 1 to their own counter many times, and only the layout of the counters changes. Then you write two threaded functions that give every thread memory of its own. It needs a real machine, because the times depend on your own processor and its caches.

## Get ready

1. Download the lab files with the button on this page, and unzip them.
2. In VS Code, choose **File → Open Folder…** and open the unzipped folder.
3. Open a terminal inside VS Code: **Terminal → New Terminal**.
4. Check that you have `gcc`, the compiler, and `make`, a tool that runs the long `gcc` commands for you. To install them, type `xcode-select --install` on macOS, or `sudo apt install build-essential` on Linux or WSL (the Linux system built into Windows).

The folder holds:

- `bench.c`: the program for Part 1.
- `Makefile`: the recipe file that `make` reads. It adds `-pthread` to every `gcc` command for you.
- `final/` and `tests/`: the code for Part 2, a final exercise that uses the whole lecture.

## Part 1: pad the counter

`bench.c` times four designs. In each one, 4 threads each add 1 to their own counter 50 million times:

1. **Side by side:** the four counters are one `long` array, so all four sit in one cache line.
2. **Padded:** each counter is a `struct padded_counter`, which should fill a cache line of its own.
3. **Local:** each thread counts in a local variable and stores the result once at the end.
4. **One shared atomic counter:** all four threads add to the same `atomic_long`.

The counters are written through a `volatile` pointer. `volatile` tells the compiler to really store to memory on every add, instead of keeping the count in a register until the end. Without it, the compiler would remove the very stores we want to time.

1. Type `make test` and press Enter. It prints `WRONG: sizeof(struct padded_counter) is 8 and its alignment is 8, but both should be 64.`, and then make prints a line like `make: *** [test] Error 1`. That is expected.
2. Open `bench.c` and find `struct padded_counter`. Change it so that it is exactly 64 bytes long and starts at a multiple of 64. Keep the member `long value`. `alignas` from `<stdalign.h>` does both.
3. Run `make test` again until it prints `OK: struct padded_counter fills one 64-byte cache line.`

## Part 1: watch the numbers

Type `make run`. It builds `bench.c` with `-O2` and prints the times. Here is one run on a laptop:

```text
4 threads, 50000000 adds each:
  side by side, one line:         96.4 ms
  padded, a line each:            21.2 ms
  local, stored once:             18.0 ms
  one shared atomic counter:    1224.2 ms
```

Your computer will print different times. A few things to notice in this run:

- Side by side was more than four times slower than padded, although each thread wrote only its own counter. That is false sharing: the one line holding all four counters moved between the cores on almost every add.
- Padded and local were close. Once each thread has a line of its own, its writes are cache hits and nobody waits.
- The shared atomic counter was by far the slowest. Every add needs the one line in the Modified state on that core, so the line ping-pongs between all four cores, and each add also waits until it owns the line. That is true sharing.

### Write down what you found

Write down the four times. Then write **three sentences**. The first explains why "side by side" is slower than "padded", using the words "line" and "core". The second explains why "padded" and "local" are about as fast as each other. The third explains why the shared atomic counter is the slowest, using the words "Modified" and "ownership".

Part 1 is done when `make test` prints `OK`, and you have the times and your three sentences.

### Going further (optional)

- Run `make run OPT=-O0`, with no optimization. Do the gaps between the designs stay about the same?
- Change `THREADS` to 2 and to 8. How does the "side by side" time change? Does the shared atomic counter get worse with more threads?

## Part 2: what you will build

You build two functions in `final/slots.c`, which have nothing inside them yet, and fix one structure in `final/slots.h`. Each function must give the same answer as a simple one-thread version, using `workers` threads, between 1 and `SLOTS_MAX_WORKERS` (8). Thread `w` handles the indexes from `w * n / workers` up to, but not including, `(w + 1) * n / workers`. Some threads may get an empty range when `n` is small.

**`struct slot`** in `final/slots.h` must fill exactly one 64-byte cache line, like `struct padded_counter` in Part 1.

**`par_sum_slots(a, n, workers, slots)`** returns the sum of the `n` values in `a`. Thread `w` sets `slots[w].value` to 0 and then adds every value of its range straight into `slots[w].value`. Because each slot has a line of its own, these repeated writes do not cause false sharing. After joining all the threads, add up the slots and return the total. A thread with an empty range leaves its slot at 0.

**`par_histogram(a, n, workers, bins)`** counts the bytes of `a` into 16 bins: `bins[v]` must end up holding how many values have `a[i] % 16 == v`. Each thread counts into a **local** array of 16 counters, then copies them into its own task structure once at the end. After joining all the threads, set `bins` to zero and add up every thread's counts.

## Part 2: build and test it

1. Type `make final`. It builds your code and prints one line for each check: `OK` or `WRONG`, and the reason. They all say `WRONG` for now, and make ends with an error line. That is expected.
2. Fix `struct slot` and write the functions in `final/slots.c`. Run `make final` after each one, and watch the `WRONG` lines disappear.

You are done with the whole lab when `make final` prints `OK: every final check passes.`

### What you practiced

| You wrote | What it practices |
| --- | --- |
| `struct padded_counter` and `struct slot` | Padding data to a cache line with `alignas(64)` |
| Your sentences about the times | False sharing, true sharing, and what a cache line in the Modified state costs |
| `par_sum_slots` | One padded slot per thread, combined after the joins |
| `par_histogram` | Counting locally, and writing shared memory once per thread |
