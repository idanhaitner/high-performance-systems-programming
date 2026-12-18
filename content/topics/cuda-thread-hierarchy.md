---
id: cuda-thread-hierarchy
title: "Grids, blocks, and threads: which element is mine?"
sources:
  - "Lecture 8 - GPU and CUDA.pdf"
---

The previous lesson said a kernel runs in many GPU threads at once. This lesson shows how CUDA groups those threads, how each thread works out which element of the data it owns, and how the hardware runs the groups.

## Threads, blocks, and a grid

Picture a school exam hall. Each student is one worker. Students sit in classrooms of a fixed size, and the whole school takes the exam at the same time. CUDA organizes threads the same way, with three levels:

- A **thread** is one copy of the kernel, running on its own. It is one student.
- A **block** is a group of threads, often 128 or 256. Threads in the same block can share a small fast memory and wait for each other. It is one classroom.
- A **grid** is all the blocks that one kernel start creates. It is the whole school.

:::definition id=def-thread-gpu title="Thread" source="Lecture 8 - GPU and CUDA.pdf"
**Thread** (in CUDA): one running copy of a kernel.
:::

:::definition id=def-block title="Block" source="Lecture 8 - GPU and CUDA.pdf"
**Block** (thread block): a group of threads that can share fast memory and wait for each other.
:::

:::definition id=def-grid title="Grid" source="Lecture 8 - GPU and CUDA.pdf"
**Grid**: all the blocks created when the host starts one kernel.
:::

One rule matters a lot: **blocks must not depend on each other**. The GPU may run them in any order, all at once or a few at a time. A block may never wait for another block.

## Finding your element: the global index

The usual plan is **one thread per data element**: thread number `i` handles element `i`. But each thread only knows its place in a small group, so it has to compute `i` from three numbers that CUDA gives every thread:

- `threadIdx.x`: the thread's number inside its block, from 0 to the block size minus 1.
- `blockIdx.x`: the block's number inside the grid.
- `blockDim.x`: how many threads each block has.

The thread's place in the whole grid, its **global index**, is:

```c
int i = blockIdx.x * blockDim.x + threadIdx.x;
```

Walk through it with small numbers. Blocks of 4 threads. Thread 2 of block 0 gets `0 * 4 + 2 = 2`. Thread 1 of block 2 gets `2 * 4 + 1 = 9`. Each block skips over all the threads of the blocks before it, then adds the thread's own number.

![A grid of three blocks with four threads each. The threads are numbered 0 to 3 inside each block, and 0 to 11 across the grid. Elements 0 to 9 of an array are matched to threads 0 to 9, and threads 10 and 11 in the last block have no element.](../assets/figures/cuda-grid-index.svg)

:::check id=chk-global-index
Blocks have 128 threads each. What is the global index of thread 5 in block 3?

- [ ] 133
- [x] 389
- [ ] 643

Blocks 0, 1, and 2 come first, with 128 threads each, which is 384 threads. Thread 5 of block 3 comes 5 after that: 3 × 128 + 5 = 389. The answer 643 swaps the block and the thread: 5 × 128 + 3.
:::

## How many blocks? Round up, then guard

You choose the block size, say 256. Then you need enough blocks to cover all `N` elements. `N / 256` rounds down, which would leave the last few elements with no thread. So you round up with a standard trick:

```c
int threads = 256;
int blocks = (N + threads - 1) / threads;
```

With `N = 10` and 4 threads per block: `(10 + 3) / 4 = 13 / 4 = 3` blocks, which is 12 threads. Rounding up means the last block can have threads with **no element**: here threads 10 and 11. If they wrote `y[10]` and `y[11]`, they would write past the end of the array. So every kernel checks its index first:

```c
int i = blockIdx.x * blockDim.x + threadIdx.x;
if (i < N)
    y[i] = f(x[i]);
```

This `if` is called the **bounds check** or **guard**. Forgetting it is one of the most common CUDA bugs.

:::check id=chk-blocks-needed
`N = 1000` elements, 256 threads per block. How many blocks does `(N + threads - 1) / threads` give, and how many threads in total have no element?

- [ ] 3 blocks, and no idle threads
- [x] 4 blocks, and 24 threads with no element
- [ ] 4 blocks, and 256 threads with no element

`(1000 + 255) / 256 = 1255 / 256 = 4` blocks, which is 1024 threads. 1024 − 1000 = 24 threads in the last block have no element, so the guard `if (i < N)` stops them.
:::

## Two dimensions for images and matrices

An image or a matrix has rows and columns, so it is easier to give each thread an `x` (column) and a `y` (row). CUDA lets blocks and grids have two dimensions. The type `dim3` holds up to three sizes, called `x`, `y`, and `z`. The line `dim3 block(16, 16);` makes one with `x = 16` and `y = 16`, and `z` is 1 when you leave it out. (This way of giving values when you create a variable comes from C++, which CUDA files may use.)

```c
/* 16 × 16 = 256 threads per block */
dim3 block(16, 16);

/* enough blocks across and down to cover the image */
dim3 grid((width + block.x - 1) / block.x,
          (height + block.y - 1) / block.y);

invert<<<grid, block>>>(d_img, width, height);
```

The last line starts a kernel called `invert` with that grid and block shape. The next lesson explains this launch syntax in detail.

Inside the kernel, each thread computes its column and its row with the same formula as before, once with `.x` and once with `.y`:

```c
int x = blockIdx.x * blockDim.x + threadIdx.x;  /* column */
int y = blockIdx.y * blockDim.y + threadIdx.y;  /* row */
if (x < width && y < height)
    out[y * width + x] = ...;
```

The image is stored row by row, as in Lecture 3, so the pixel at row `y` and column `x` is element `y * width + x`. Both parts of the guard are needed, because extra blocks can stick out on the right and at the bottom.

Take a 38 × 25 image with 16 × 16 blocks. The grid is `(38 + 15) / 16 = 3` blocks across and `(25 + 15) / 16 = 2` blocks down. Thread (3, 5) of block (1, 0) is at column `1 × 16 + 3 = 19` and row `0 × 16 + 5 = 5`.

## How the hardware runs blocks

A GPU is built from units called **streaming multiprocessors**, or **SMs**. Each SM is like a small processor of its own, with many simple cores. When a kernel starts, the GPU hands blocks to the SMs. Each SM takes as many blocks as its resources allow. When a block finishes, the SM takes the next waiting block. One kernel start can create far more blocks than fit on the GPU at once, and that is normal.

An SM does not run a block's threads one by one. It cuts each block into **warps** of 32 threads. A warp is the unit the hardware schedules: the 32 threads of a warp run the same instruction at the same time.

:::definition id=def-streaming-multiprocessor title="Streaming multiprocessor (SM)" source="Lecture 8 - GPU and CUDA.pdf"
**Streaming multiprocessor (SM)**: one of the GPU's processing units. It runs several blocks at once.
:::

:::definition id=def-warp title="Warp" source="Lecture 8 - GPU and CUDA.pdf"
**Warp**: a group of 32 threads from one block that the GPU runs together, one instruction at a time.
:::

This is why block sizes are usually a **multiple of 32**. A block of 80 threads needs 3 warps (96 thread slots), and the last warp has 16 empty slots that do nothing. A block of 96 threads fills its 3 warps exactly. Start with 128 or 256 threads per block, and measure to find the best size.

:::check id=chk-warp-waste
A block has 100 threads. How many warps does the SM split it into, and how many thread slots in them do nothing?

- [ ] 3 warps, and 0 empty slots
- [x] 4 warps, and 28 empty slots
- [ ] 4 warps, and 4 empty slots

3 warps hold only 96 threads, so 100 threads need 4 warps, which is 128 slots. 128 − 100 = 28 slots stay empty.
:::

## Practice

:::problem id=prac-cuda-2d-thread title="Which pixel is mine?" source="Lecture 8 - GPU and CUDA.pdf" kind=exercise solution_origin=derived
An image is 50 pixels wide and 20 pixels high, stored row by row. A kernel runs with `dim3 block(16, 16)` and a grid that covers the whole image. Each thread computes `x = blockIdx.x * blockDim.x + threadIdx.x` and `y = blockIdx.y * blockDim.y + threadIdx.y`.

:::check id=prac-cuda-2d-thread-q1
The grid has {{=4|3|5}} blocks across and {{=2|1|3}} blocks down.

Across: `(50 + 15) / 16 = 65 / 16 = 4`. Down: `(20 + 15) / 16 = 35 / 16 = 2`. Rounding up makes sure the right edge and the bottom edge are covered.
:::

:::check id=prac-cuda-2d-thread-q2
Thread (2, 3) of block (3, 1) has `x` = {{=50|35|51}}, so the guard `x < width` {{=stops it|lets it write}}.

`x = 3 × 16 + 2 = 50` and `y = 1 × 16 + 3 = 19`. Columns go from 0 to 49, so column 50 is past the right edge. Without the guard this thread would write `img[19 × 50 + 50]`, which is `img[1000]`: one past the end of the 1,000-pixel image. On any row but the last, the same mistake would change the first pixel of the next row.
:::
:::

## What comes next

You now know how each thread finds its element. The next lesson writes a whole kernel: how to mark it, how to start it with a chosen number of blocks and threads, and how to find out whether it worked.
