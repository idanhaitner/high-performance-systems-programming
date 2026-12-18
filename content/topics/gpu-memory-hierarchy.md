---
id: gpu-memory-hierarchy
title: "The GPU's memories and coalesced reads"
sources:
  - "Lecture 8 - GPU and CUDA.pdf"
---

The previous lesson showed that copying data to the GPU can cost more than the kernel itself. Once the data is on the GPU, the threads still have to read it, and that has a cost too. This lesson describes the GPU's different memories, from small and fast to big and slow. Then it gives the most important rule for reading the big, slow one quickly: threads that run together should read addresses that sit together.

## Several memories, as on the CPU

Lecture 3 showed that a CPU has a ladder of memories: registers, then caches, then RAM. Each step down is bigger and slower. A GPU has the same idea, with a few kinds of its own:

| Memory | Who can use it | Size and speed |
| --- | --- | --- |
| Registers | one thread | tiny, fastest |
| Shared memory | the threads of one block | small, very fast |
| L1 cache | the threads on one SM, filled by the hardware | small, fast |
| L2 cache | every thread, filled by the hardware | medium |
| Global memory | every thread, and the host through copies | large, slow |
| Local memory | one thread | kept in global memory, so slow |

Each kind has a different **scope**: who can see it. A register belongs to one thread. Shared memory belongs to one block. Global memory belongs to the whole GPU. This lesson covers registers, local memory, and global memory. The next lesson covers shared memory.

## Registers and local memory

A **register** is a tiny storage slot inside the chip, the fastest place a value can be. The compiler tries to keep each thread's local variables in registers. In this kernel, `i`, `x`, and `y` are likely kept in registers:

```c
__global__ void compute(float *A, int N) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < N) {
        float x = A[i];
        float y = x * x;
        A[i] = y + 1.0f;
    }
}
```

But an SM has a fixed number of registers, shared by all the threads on it. If a kernel needs more registers than it can get, the compiler moves some variables out to **local memory**. This move is called a **spill**.

The name "local memory" is misleading. It is private to one thread, but it is kept in the slow global memory. Large arrays declared inside a kernel often end up there too.

:::trap
"Private to one thread" does not mean "fast". A variable in local memory is as slow to reach as global memory, unless a cache happens to hold it.
:::

## Global memory and the caches

**Global memory** is the large memory you get with `cudaMalloc`. Every thread in every block can read and write it, which is why kernels use it for their input and output. It is also the slowest memory to reach.

As on the CPU, caches keep recently used data closer: an L1 cache inside each SM, and an L2 cache shared by all the SMs. The goal is the same as in Lecture 3. Move as few bytes from global memory as you can, and reuse what you have brought in.

## Neighboring threads should read neighboring addresses

Recall that the 32 threads of a warp run the same instruction together. When that instruction is a read from global memory, the hardware looks at **all 32 addresses at once**. It fetches memory in pieces of 32 bytes in a row, called **segments**. The fewer segments the 32 addresses fall into, the fewer bytes move.

:::definition id=def-segment title="Segment" source="Lecture 8 - GPU and CUDA.pdf"
**Segment**: a piece of 32 bytes in a row, starting at an address that is a multiple of 32. The GPU fetches global memory a segment at a time.
:::

Take an array `A` of 4-byte floats. `cudaMalloc` always returns an address that is a multiple of 32 (in fact of 256), so `A[0]` starts at the beginning of a segment, and each segment holds 8 floats.

**Each thread `i` reads `A[i]`.** The 32 floats sit in 128 bytes in a row, which is exactly 4 segments. Every byte fetched is used. This is called a **coalesced** access.

**Each thread `i` reads `A[8 * i]`.** Neighboring floats are now 8 × 4 = 32 bytes apart, so each one lands in its own segment. The warp touches 32 segments, 1,024 bytes, to use 128 of them. Seven eighths of what moved was wasted.

![Two rows of memory, each cut into 32-byte segments. In the top row, thread i reads element i: the 32 floats sit side by side and fill exactly 4 segments. In the bottom row, thread i reads element 8 × i: each float is in a different segment, so 32 segments are touched and most of each one goes unused.](../assets/figures/coalescing-segments.svg)

:::definition id=def-coalesced-access title="Coalesced access" source="Lecture 8 - GPU and CUDA.pdf"
**Coalesced access**: the threads of a warp read neighboring addresses, so the hardware serves them with the fewest segments.
:::

| Each thread `i` reads | Segments touched | Bytes fetched | Bytes used |
| --- | --- | --- | --- |
| `A[i]` | 4 | 128 | 128 |
| `A[8 * i]` | 32 | 1,024 | 128 |

These counts are the segments the warp touches. How many bytes really come from memory also depends on the caches, but the access pattern is the part you control.

:::check id=chk-coalesce-stride
Each of the 32 threads of a warp reads one 4-byte float, `A[2 * i]`, where `i` is the thread's number in the warp and `A` starts at a multiple of 32 bytes. Global memory is fetched in 32-byte segments. How many segments does the warp touch?

- [ ] 4
- [x] 8
- [ ] 32

The floats are 8 bytes apart, so the warp's reads span 32 × 8 = 256 bytes, which is 8 segments of 32 bytes. Each segment holds 4 of the wanted floats, so half the bytes fetched are used.
:::

## Coalescing in two dimensions

With a 2D block, which threads end up in the same warp? The GPU numbers the threads of a block row by row, `threadIdx.y * blockDim.x + threadIdx.x`, and cuts that list into warps of 32. So threads next to each other in `threadIdx.x` are next to each other in a warp. With blocks of 32 × 8 threads, each warp is one row of 32 threads with the same `threadIdx.y`. With blocks of 16 × 16, each warp is two rows of 16.

So `x`, the part that follows `threadIdx.x`, should move along a row of the data, where addresses are next to each other. For a square matrix of side `N` stored row by row:

```c
int col = blockIdx.x * blockDim.x + threadIdx.x;
int row = blockIdx.y * blockDim.y + threadIdx.y;

/* good: neighbors in x read neighbors in memory */
float good = A[row * N + col];

/* bad: neighbors in x are N floats apart */
float bad = A[col * N + row];
```

The first read goes along a row: thread 0, thread 1, thread 2 read three floats in a row. The second goes down a column: each neighboring thread jumps a whole row ahead. This is the same row-or-column question as loop order in Lecture 3, seen across threads instead of across iterations.

## Practice

:::problem id=prac-warp-segments title="Count the segments" source="Lecture 8 - GPU and CUDA.pdf" kind=exercise solution_origin=derived
A warp of 32 threads reads 4-byte floats from an array `A` that starts at a multiple of 32 bytes. Memory is fetched in 32-byte segments. Count the segments touched when thread `i` (0 to 31) reads the given element.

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

Coalescing makes each trip to global memory cheaper. The next lesson shows how to make fewer trips: a block can load data once into its own fast shared memory and let all its threads reuse it.
