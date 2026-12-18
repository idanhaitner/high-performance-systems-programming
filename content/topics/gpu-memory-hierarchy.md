---
id: gpu-memory-hierarchy
title: "The GPU's memories: registers, global memory, and shared memory"
sources:
  - "Lecture 8 - GPU and CUDA.pdf"
---

The previous lesson showed that copying data to the GPU can cost more than the kernel itself. Once the data is on the GPU, the threads still have to read it, and that has a cost too. This lesson describes the GPU's different memories, from small and fast to big and slow, and three rules for reading them well.

## Several memories, as on the CPU

Lecture 3 showed that a CPU has a ladder of memories: registers, then caches, then RAM. Each step down is bigger and slower. A GPU has the same idea, with a few kinds of its own:

| Memory | Who can use it | Size and speed |
| --- | --- | --- |
| Registers | one thread | tiny, fastest |
| Shared memory | the threads of one block | small, very fast, on the SM |
| L1 and L2 caches | filled by the hardware | medium |
| Global memory | every thread, and the host through copies | large, slow |
| Local memory | one thread | in global memory, so slow |

Each kind has a different **scope**: who can see it. A register belongs to one thread. Shared memory belongs to one block. Global memory belongs to the whole GPU.

## Registers and local memory

A **register** is a tiny storage slot inside the chip, the fastest place a value can be. The compiler tries to keep each thread's local variables in registers:

```c
__global__ void compute(float *A, int N) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;   /* i, x, and y are   */
    if (i < N) {                                      /* likely kept in    */
        float x = A[i];                               /* registers         */
        float y = x * x;
        A[i] = y + 1.0f;
    }
}
```

But an SM has a fixed number of registers, shared by all the threads on it. If a kernel needs more registers than it can get, the compiler moves some variables out to **local memory**. This move is called a **spill**. The name is misleading: local memory is private to one thread, but it lives in the slow global memory. Large arrays declared inside a kernel often end up there too.

:::trap
"Private to one thread" does not mean "fast". A variable in local memory is as slow to reach as global memory, unless a cache happens to hold it.
:::

## Global memory and the caches

**Global memory** is the large memory you get with `cudaMalloc`. Every thread in every block can read and write it, which is why kernels use it for their input and output. It is also the slowest memory to reach. An L1 cache next to each SM and an L2 cache shared by all SMs keep recently used data closer, as on the CPU. The goal is the same as in Lecture 3: move as few bytes from global memory as you can, and reuse what you have brought in.

## Rule 1: neighboring threads, neighboring addresses

Recall that the 32 threads of a warp run the same instruction together. When that instruction is a read from global memory, the hardware looks at **all 32 addresses at once** and fetches them in pieces of 32 bytes, called **segments**. The fewer segments the 32 addresses fall into, the fewer bytes move.

Suppose each thread `i` of a warp reads `A[i]`, a 4-byte float. The 32 floats are 128 bytes in a row, which is 4 segments. Every byte fetched is used. This is called a **coalesced** access.

Now suppose each thread reads `A[8 * i]`. The floats are 32 bytes apart, so each one lands in a different segment. The warp touches 32 segments, 1024 bytes, to use 128 bytes. Seven eighths of what moved was wasted.

:::definition id=def-coalesced-access title="Coalesced access" source="Lecture 8 - GPU and CUDA.pdf"
**Coalesced access**: the threads of a warp read neighboring addresses, so the hardware serves them with the fewest pieces of memory.
:::

| Each thread `i` reads | Segments touched | Bytes fetched | Bytes used |
| --- | --- | --- | --- |
| `A[i]` | 4 | 128 | 128 |
| `A[8 * i]` | 32 | 1024 | 128 |

These are the segments covered. The real traffic also depends on the caches, but the pattern is what you control.

:::check id=chk-coalesce-stride
Each of the 32 threads of a warp reads one 4-byte float, `A[2 * i]`, where `i` is the thread's number in the warp and `A` starts at a multiple of 32 bytes. How many 32-byte segments does the warp touch?

- [ ] 4
- [x] 8
- [ ] 32

The floats are 8 bytes apart, so the warp's reads span 32 × 8 = 256 bytes, which is 8 segments of 32 bytes. Each segment holds 4 of the wanted floats, so half the bytes fetched are used.
:::

## Coalescing in two dimensions

With a 2D block, the threads with neighboring `threadIdx.x` are the ones in the same warp. So `x` should move along a row, where addresses are next to each other. For a square matrix of side `N` stored row by row:

```c
int col = blockIdx.x * blockDim.x + threadIdx.x;
int row = blockIdx.y * blockDim.y + threadIdx.y;

float good = A[row * N + col];   /* neighbors in x read neighbors in memory */
float bad  = A[col * N + row];   /* neighbors in x are N floats apart */
```

The first line reads along a row: thread 0, thread 1, thread 2 read three floats in a row. The second reads down a column: each neighboring thread jumps a whole row ahead. This is the same row-or-column question as loop order in Lecture 3, seen across threads instead of across iterations.

## Shared memory: a block's own fast memory

**Shared memory** is a small, fast memory on each SM that you manage yourself. Each block gets its own copy, and every thread of the block can read and write it. Threads in other blocks cannot see it. You declare it inside a kernel with `__shared__`:

```c
__shared__ float tile[256];    /* one array for the whole block */
float value;                   /* one variable for each thread */
```

It has two uses: threads of a block can **pass values to each other**, and data loaded once from global memory can be **reused** many times.

:::definition id=def-shared-memory title="Shared memory" source="Lecture 8 - GPU and CUDA.pdf"
**Shared memory**: a small, fast memory on the SM that all threads of one block share. Declared with `__shared__`.
:::

## Rule 2: wait for the others with __syncthreads()

If threads read values that other threads wrote, they must be sure the writing is done. `__syncthreads()` is a **barrier** for one block: no thread of the block goes past it until every thread of the block has reached it.

This kernel has each thread copy one value into shared memory, then read its neighbor's value:

```c
__global__ void neighbor(const float *A, float *B) {
    __shared__ float tile[256];
    int t = threadIdx.x;
    int i = blockIdx.x * blockDim.x + t;
    tile[t] = A[i];                  /* 1. each thread loads one value */
    __syncthreads();                 /* 2. wait until every value is in */
    B[i] = tile[(t + 1) % 256];      /* 3. read the next thread's value */
}
```

The kernel assumes blocks of exactly 256 threads. Without the barrier, thread 5 could read `tile[6]` before thread 6 has written it.

:::trap
Every thread of the block must reach the same `__syncthreads()`. Putting it inside a condition, as in `if (threadIdx.x < 16) __syncthreads();`, is a bug: the other threads never arrive, and the block may hang or give wrong results.
:::

:::check id=chk-syncthreads-scope
Thread 3 of block 0 writes `tile[3]` in shared memory, then calls `__syncthreads()`. Which threads can then read the value it wrote?

- [ ] Every thread in the grid
- [x] Only the threads of block 0
- [ ] Only thread 3

Shared memory belongs to one block, and every block has its own `tile`. The barrier only makes the threads of block 0 wait for each other. Threads of other blocks see their own `tile`, not this one.
:::

## Rule 3: avoid bank conflicts

Shared memory is split into 32 **banks**, like 32 checkout counters. Consecutive 4-byte words go to consecutive banks: word 0 to bank 0, word 1 to bank 1, word 32 back to bank 0. In general, word `w` is in bank `w mod 32`.

Each bank serves one word per step. So:

- If the 32 threads of a warp read 32 words in **32 different banks**, all reads happen at once. `tile[threadIdx.x]` does this.
- If several threads read **different words in the same bank**, they must take turns. This is a **bank conflict**. With `tile[32 * threadIdx.x]`, every address is a multiple of 32, so all 32 threads hit bank 0 and wait in a line of 32.
- If all threads read **the same word**, as in `tile[0]`, the bank reads it once and gives it to everyone. This is called a **broadcast**, and it costs nothing extra.

:::check id=chk-bank-conflict
The 32 threads of a warp each read `tile[2 * threadIdx.x]` from a shared `float` array. How many threads share each bank that is used?

- [ ] 1, so there is no conflict
- [x] 2, so each used bank serves two different words in turn
- [ ] 32, so every thread waits for bank 0

Thread `t` reads word `2t`, in bank `2t mod 32`. Threads 0 and 16 both land in bank 0, threads 1 and 17 both land in bank 2, and so on. Only the 16 even banks are used, two different words each, so the reads take two steps.
:::

## Choosing a memory

| Memory | Scope | Typical use | Declared with |
| --- | --- | --- | --- |
| Registers | thread | counters, running sums | an ordinary local variable |
| Local memory | thread | spills, large private arrays | chosen by the compiler |
| Shared memory | block | passing values, reusing data | `__shared__` |
| Global memory | GPU | big inputs and outputs | `cudaMalloc` |
| Constant memory | GPU | small tables every thread reads, never written by kernels | `__constant__` |

Texture memory is another special read-only path, used mostly for images. This course does not need it.

## Practice

:::problem id=prac-warp-segments title="Count the segments" source="Lecture 8 - GPU and CUDA.pdf" kind=exercise solution_origin=derived
A warp of 32 threads reads 4-byte floats from an array `A` that starts at a multiple of 32 bytes. Count the 32-byte segments touched when thread `i` (0 to 31) reads the given element.

:::check id=prac-warp-segments-q1
`A[i + 8]` touches {{=4|5|32}} segments.

Elements 8 to 39 cover bytes 32 to 159, a run of 128 bytes that starts exactly on a segment edge. That is segments 1 to 4.
:::

:::check id=prac-warp-segments-q2
`A[i + 3]` touches {{=5|4|8}} segments.

Elements 3 to 34 cover bytes 12 to 139. The run is still 128 bytes long, but it starts in the middle of segment 0 and ends in segment 4, so it touches 5 segments. Shifting the start breaks the alignment.
:::
:::

## What comes next

Shared memory pays off when many threads need the same data. The next lesson shows the classic example: multiplying two matrices, where loading small tiles into shared memory cuts the reads from global memory many times over.
