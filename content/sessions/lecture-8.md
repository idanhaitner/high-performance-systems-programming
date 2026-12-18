---
id: lecture-8
lecture: lecture-8
title: "Lecture 8 practice: GPUs and CUDA"
---

:::learn title="How this practice works"
This practice goes over the main ideas of Lecture 8 with new examples: quick questions on threads and blocks, launching kernels, copying data, timing, the GPU's memories, occupancy, and streams, and four coding exercises.

In an exercise, the panel on the left says what the function must do, and you write it on the right. **Run** shows what your code prints, and **Submit** checks it against small tests. If you are stuck, open **Hints** one at a time, or use the **Reread** link to open the step's lesson.

CUDA code needs an NVIDIA graphics card, so the exercises are plain C. A loop in the tests plays the GPU and calls your function once for every thread, or your function works out a number the GPU cares about. The ideas are the same ones you would use in a real kernel.

Your code is built by godbolt.org, a free website that runs the C compiler, so your code is sent there when you press **Run** or **Submit**.
:::

:::check id=q-gpu-which-job lesson=gpu-and-cuda
Which of these jobs gains the most from a GPU?

- [ ] Parsing one long text file, where each line changes how the next line is read
- [ ] Sorting a list of 20 names
- [x] Computing the brightness of each of the 8 million pixels of an image from its red, green, and blue values

Each pixel needs the same small calculation, and no pixel depends on another, so millions of GPU threads can each take one. The parser is a chain of steps that each need the one before, and 20 names are too little work to be worth sending to a GPU.
:::

:::check id=q-gpu-index lesson=cuda-thread-hierarchy
A kernel runs with blocks of 64 threads. Which thread handles element 200, if each thread computes `i = blockIdx.x * blockDim.x + threadIdx.x`?

- [x] Thread 8 of block 3
- [ ] Thread 0 of block 200
- [ ] Thread 3 of block 8

Blocks 0, 1, and 2 cover elements 0 to 191. Block 3 starts at 3 × 64 = 192, and 200 − 192 = 8, so it is thread 8 of block 3.
:::

:::check id=q-gpu-warps lesson=cuda-thread-hierarchy
A kernel runs with blocks of 200 threads. How many warps does each block need, and how many of their thread slots do nothing?

- [ ] 6 warps, and 8 empty slots
- [x] 7 warps, and 24 empty slots
- [ ] 7 warps, and no empty slots, because the hardware packs the threads

6 warps hold only 192 threads, so 200 threads need 7 warps, which is 224 slots. 224 − 200 = 24 slots stay empty. A block size that is a multiple of 32 wastes none.
:::

:::exercise ref=ex-cuda-invert-image lesson=cuda-thread-hierarchy
:::

:::check id=q-gpu-launch-return lesson=first-cuda-kernel
The host runs `work<<<blocks, threads>>>(d_data, n);` and on the next line reads the clock. What has the GPU done by then?

- [ ] It has finished the kernel, because a launch waits for its threads
- [x] Possibly nothing yet, because a launch returns at once and the kernel runs later
- [ ] It has finished the first block, because the launch waits for one block

A kernel launch is asynchronous: it puts the work in the GPU's queue and returns. The host must call `cudaDeviceSynchronize()`, or do a copy that waits in the same queue, to know the kernel is done.
:::

:::exercise ref=ex-cuda-saxpy lesson=first-cuda-kernel
:::

:::check id=q-gpu-memcpy-args lesson=cuda-host-device-memory
The host has `int h_v[50]` filled with input and `int *d_v` from `cudaMalloc`. Which call copies the input to the GPU?

- [ ] `cudaMemcpy(h_v, d_v, 50, cudaMemcpyHostToDevice);`
- [ ] `cudaMemcpy(d_v, h_v, 50, cudaMemcpyHostToDevice);`
- [x] `cudaMemcpy(d_v, h_v, 50 * sizeof(int), cudaMemcpyHostToDevice);`

The destination comes first and the source second, as in `memcpy`, and the size is in bytes: 50 ints are `50 * sizeof(int)` bytes. The second call copies only 50 bytes, a quarter of the array.
:::

:::check id=q-gpu-end-to-end lesson=gpu-timing
On one CPU core a job takes 80 ms. On a GPU the kernel takes 2 ms, and the copies to the GPU and back take 118 ms. What is the end-to-end speedup?

- [ ] 40, because 80 / 2 = 40
- [x] About 0.67, because the GPU job takes 120 ms in total
- [ ] About 1.5, because the copies can be left out

The end-to-end time counts the copies: 2 + 118 = 120 ms, and 80 / 120 ≈ 0.67, so the GPU version is slower. The kernel speedup of 40 is real but does not help the user, who waits for the whole job.
:::

:::check id=q-gpu-coalesce-2d lesson=gpu-memory-hierarchy
A kernel uses `col = blockIdx.x * blockDim.x + threadIdx.x` and `row = blockIdx.y * blockDim.y + threadIdx.y` on a matrix `M` of `n` columns stored row by row. Which read is coalesced?

- [x] `M[row * n + col]`
- [ ] `M[col * n + row]`
- [ ] Both, because the threads read the same total number of floats

Threads next to each other in a warp differ in `threadIdx.x`, so in `col`. In `M[row * n + col]` they read neighboring floats. In `M[col * n + row]` each neighbor is a whole row, `n` floats, further on.
:::

:::exercise ref=ex-warp-segments lesson=gpu-memory-hierarchy
:::

:::check id=q-gpu-bank-stride lesson=gpu-shared-memory
Shared memory has 32 banks, and the 4-byte word `w` is in bank `w mod 32`. Each of the 32 threads of a warp reads `tile[4 * threadIdx.x]` from a shared `float` array. How many steps does the read take?

- [ ] 1, because every thread reads a different word
- [x] 4, because the threads use only 8 banks, with 4 different words in each
- [ ] 32, because every thread waits for the same bank

Thread `t` reads word `4t`, in bank `4t mod 32`, which is one of banks 0, 4, 8, up to 28. That is 8 banks for 32 threads, so each bank serves 4 different words in turn. Different words in one bank are a bank conflict, even though no two threads read the same word.
:::

:::check id=q-gpu-tile-reuse lesson=tiled-matrix-multiplication
A block of 8 × 8 threads computes an 8 × 8 tile of C, loading 8 × 8 tiles of A and B into shared memory each phase. How many global-memory reads does one phase make, against the simple kernel where each thread reads its own 8 elements of A and 8 of B?

- [x] 128 against 1,024
- [ ] 64 against 128
- [ ] 1,024 against 128

Tiled: each of the 64 threads loads one element of A and one of B, 128 reads. Simple: each of the 64 threads reads 16 elements, 1,024 reads. Each loaded value is used by 8 threads, so the tiled version reads 8 times less.
:::

:::check id=q-gpu-occupancy-limit lesson=gpu-occupancy
An SM holds at most 2048 threads, 64 warps, and 16 blocks, and has 65,536 registers. A kernel uses 512 threads per block and 64 registers per thread, and no shared memory. Which resource limits it, and what is its occupancy?

- [ ] Threads, with 100% occupancy
- [x] Registers, with 50% occupancy
- [ ] Blocks, with 25% occupancy

Threads allow 2048 / 512 = 4 blocks and warps allow 64 / 16 = 4, but registers allow only 65,536 / (512 × 64) = 2. So 2 blocks of 16 warps fit, 32 of 64 warps.
:::

:::exercise ref=ex-occupancy lesson=gpu-occupancy
:::

:::check id=q-gpu-divergence lesson=gpu-occupancy
In a kernel with blocks of 128 threads, `if (threadIdx.x >= 32)` chooses between two branches. How many warps of each block diverge?

- [x] None, because 32 is a warp boundary, so each warp takes one branch
- [ ] All 4, because every warp checks the condition
- [ ] 1, the warp of threads 0 to 31

Threads 0 to 31 are warp 0 and all take the second branch. Threads 32 to 127 are warps 1 to 3 and all take the first. No warp has threads on both sides of the condition.
:::

:::check id=q-gpu-streams-overlap lesson=cuda-streams
A program splits its data into 4 chunks, and puts each chunk's copy in, kernel, and copy out into its own stream with `cudaMemcpyAsync`. The host arrays come from `malloc`. Why might the copies still not overlap with the kernels?

- [ ] Four streams are too few to overlap anything
- [x] `cudaMemcpyAsync` needs pinned host memory to run alongside other work, and `malloc` memory is pageable
- [ ] Each stream waits for the stream before it

Copies from pageable memory go through a staging buffer and do not overlap with other GPU work. Allocating the host arrays with `cudaMallocHost` makes them pinned, so the copy hardware can work while the kernels run.
:::

:::check id=q-gpu-pipeline lesson=cuda-streams
A job is cut into 8 chunks, and each chunk's copy in, kernel, and copy out take 5 ms each. With ideal overlap, how long does the whole job take?

- [ ] 120 ms
- [x] 50 ms
- [ ] 15 ms

With ideal overlap the time is (S + 2) × t = (8 + 2) × 5 = 50 ms, against 3 × 8 × 5 = 120 ms one after another. The first chunk takes 15 ms to pass all three steps, then one chunk finishes every 5 ms.
:::
