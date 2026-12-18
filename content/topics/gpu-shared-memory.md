---
id: gpu-shared-memory
title: "Shared memory: barriers and bank conflicts"
sources:
  - "Lecture 8 - GPU and CUDA.pdf"
---

The previous lesson made each read from global memory cheaper. This lesson is about reading global memory less often. Each block has a small, fast memory of its own, called shared memory, where it can keep data and pass values between its threads. You will learn how to use it, how to make threads wait for each other so the values are ready, and how to avoid a slowdown that is special to shared memory.

## A block's own fast memory

**Shared memory** is a small, fast memory inside each SM that your code manages itself. Each block gets its own copy, and every thread of the block can read and write it. Threads in other blocks cannot see it. You declare it inside a kernel with the word `__shared__`:

```c
/* one array for the whole block */
__shared__ float tile[256];

/* one variable for each thread */
float value;
```

The difference is in who owns each one. `value` is an ordinary local variable, so every thread has its own. `tile` exists once per block, and all the threads of the block see the same 256 floats.

Shared memory has two uses:

1. Threads of a block can **pass values to each other**.
2. Data loaded once from global memory can be **reused** many times by many threads.

:::definition id=def-shared-memory title="Shared memory" source="Lecture 8 - GPU and CUDA.pdf"
**Shared memory**: a small, fast memory inside the SM that all threads of one block share. Declared with `__shared__`.
:::

## Waiting for the others with __syncthreads()

If a thread reads a value that another thread writes, it must be sure the writing is done first. `__syncthreads()` is a **barrier** for one block, like the Pthreads and OpenMP barriers of Lectures 5 and 7: no thread of the block goes past it until every thread of the block has reached it.

This kernel has each thread copy one value into shared memory, then read the value of the next thread. It assumes blocks of exactly 256 threads:

```c
__global__ void neighbor(const float *A, float *B) {
    __shared__ float tile[256];
    int t = threadIdx.x;
    int i = blockIdx.x * blockDim.x + t;

    /* 1. each thread loads one value */
    tile[t] = A[i];

    /* 2. wait until every value is in */
    __syncthreads();

    /* 3. read the next thread's value */
    B[i] = tile[(t + 1) % 256];
}
```

The `% 256` makes the last thread, 255, read `tile[0]`, so the reads go around in a circle. Without the barrier, thread 5 could read `tile[6]` before thread 6 has written it, and get an old value.

:::trap
Every thread of the block must reach the same `__syncthreads()`. Putting it inside a condition that only some of the threads pass, as in `if (threadIdx.x < 16) __syncthreads();`, is a bug. The other threads never arrive, so the block may hang or give wrong results. A condition that every thread of the block answers the same way is fine.
:::

:::check id=chk-syncthreads-scope
In a kernel, every block declares `__shared__ float tile[64];`. Thread 3 of block 0 writes `tile[3]`, then calls `__syncthreads()`. Which threads can then read the value it wrote?

- [ ] Every thread in the grid
- [x] Only the threads of block 0
- [ ] Only thread 3

Shared memory belongs to one block, and every block has its own `tile`. The barrier only makes the threads of block 0 wait for each other. Threads of other blocks see their own `tile`, not this one.
:::

## Avoiding bank conflicts

Shared memory is split into 32 **banks**, like 32 checkout counters in a shop. Think of shared memory as a row of 4-byte words, numbered 0, 1, 2, and so on. Consecutive words go to consecutive banks: word 0 to bank 0, word 1 to bank 1, up to word 31 in bank 31. Then word 32 goes back to bank 0. In general, word `w` is in bank `w mod 32`.

Each bank can hand out one word per step. When the 32 threads of a warp read shared memory together, three things can happen:

- **Different banks.** The 32 threads read words in 32 different banks, so all the reads happen in one step. `tile[threadIdx.x]` does this.
- **Same bank, different words.** Several threads want different words that live in the same bank, so they must take turns. This is a **bank conflict**. With `tile[32 * threadIdx.x]`, every word number is a multiple of 32, so all 32 threads hit bank 0 and wait in a line of 32.
- **Same word.** All threads read the very same word, as with `tile[0]`. The bank reads it once and hands it to everyone. This is called a **broadcast**, and it costs nothing extra.

![Shared memory drawn as 32 banks in a row, with three ways a warp can read it. When each thread t reads word t, every thread uses its own bank. When thread t reads word 32 × t, all the threads land in bank 0 on different words and wait in a line. When every thread reads word 0, the bank reads it once and hands it to all of them.](../assets/figures/shared-memory-banks.svg)

:::definition id=def-bank-conflict title="Bank conflict" source="Lecture 8 - GPU and CUDA.pdf"
**Bank conflict**: when threads of a warp read different words in the same bank of shared memory, so the reads must take turns.
:::

:::check id=chk-bank-conflict
Shared memory has 32 banks, and word `w` is in bank `w mod 32`. The 32 threads of a warp each read `tile[2 * threadIdx.x]` from a shared `float` array. How many threads share each bank that is used?

- [ ] 1, so there is no conflict
- [x] 2, so each used bank serves two different words in turn
- [ ] 32, so every thread waits for bank 0

Thread `t` reads word `2t`, in bank `2t mod 32`. Threads 0 and 16 both land in bank 0, threads 1 and 17 both land in bank 2, and so on. Only the 16 even banks are used, two different words each, so the reads take two steps.
:::

## Choosing a memory

Here are all the GPU's memories side by side, with how you get each one:

| Memory | Scope | Typical use | How you get it |
| --- | --- | --- | --- |
| Registers | thread | counters, running sums | an ordinary local variable |
| Local memory | thread | spills, large private arrays | chosen by the compiler |
| Shared memory | block | passing values, reuse | `__shared__` |
| Global memory | GPU | big inputs and outputs | `cudaMalloc` |
| Constant memory | GPU | small read-only tables | `__constant__` |

**Constant memory** is a small area for values that kernels only read, such as a table of 64 coefficients that every thread uses. It is fastest when all threads of a warp read the same value. There is also a special read-only path for images, called texture memory, which this course does not need.

## What comes next

Shared memory pays off when many threads need the same data. The next lesson shows the classic example: multiplying two matrices, where loading small squares into shared memory cuts the reads from global memory many times over.
