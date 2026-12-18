---
id: gpu-occupancy
title: "Keeping the GPU busy: warps, occupancy, and divergence"
sources:
  - "Lecture 8 - GPU and CUDA.pdf"
---

The previous lessons cut down how much memory a kernel reads. Some waiting for memory is still unavoidable. This lesson shows how the GPU keeps working while threads wait, how to count how many warps it keeps on hand to switch between, how to choose a block size, and two other things that decide how well a warp uses its time.

## Many warps, one SM

Recall that an SM runs several blocks at once and splits each block into warps of 32 threads. Inside the SM, **warp schedulers** look at the warps every cycle, pick ones that have an instruction ready, and send those instructions to the SM's execution units, the parts of the chip that do the actual math. Many warps share the same execution units.

## Hiding the wait

A read from global memory can take hundreds of cycles. If an SM had only one warp, it would sit idle for that whole time. With many warps, the scheduler simply runs another warp's instruction while the first one waits, then another, and comes back to the first when its data arrives.

```text
one warp:    W0 reads ... idle, waiting ... W0 goes on
four warps:  W0 W1 W2 W3 W0 W1 W2 W3 ...
```

In the second line, each warp starts its read and then waits, but by the time W3 has started, W0's data may be back.

This is called **latency hiding**. **Latency** is the time you wait for something, such as a memory read. The GPU does not make the wait shorter. It fills the wait with other useful work. It is the same idea as the processor overlapping instructions in Lecture 4, but on a much larger scale.

:::definition id=def-latency title="Latency" source="Lecture 8 - GPU and CUDA.pdf"
**Latency**: how long you wait for one operation to finish, such as a read from memory.
:::

:::definition id=def-latency-hiding title="Latency hiding" source="Lecture 8 - GPU and CUDA.pdf"
**Latency hiding**: keeping the hardware busy with other work while some work waits.
:::

To hide latency well, an SM needs **many warps** to choose from. Three words describe a warp's state:

- **Resident**: the warp is on the SM, with its registers and other resources set aside.
- **Eligible**: a resident warp whose next instruction is ready to go.
- **Issued**: an eligible warp whose instruction the scheduler picked this cycle.

A resident warp is not always eligible. Most of the time many resident warps are waiting for memory.

## Occupancy

**Occupancy** measures how full an SM is with warps:

$$
\text{occupancy} = \frac{\text{resident warps}}{\text{the most warps the SM can hold}} \times 100\%
$$

If an SM can hold 64 warps and 32 are resident, occupancy is 50%. Higher occupancy gives the scheduler more warps to choose from, which usually helps hide latency.

:::definition id=def-occupancy title="Occupancy" source="Lecture 8 - GPU and CUDA.pdf"
**Occupancy**: the number of warps resident on an SM, as a share of the most it can hold.
:::

## What limits occupancy

Blocks only fit on an SM if there is room for all of their resources. Each SM has fixed limits on:

- the number of threads (and so warps) it can hold,
- the number of blocks it can hold,
- the number of registers, shared by all its threads,
- the amount of shared memory, shared by all its blocks.

For each limit, work out how many blocks would fit if that were the only limit. The number of blocks that really fit is the **smallest** of those numbers. Whichever resource runs out first decides.

## A worked example

Take an example SM (real GPUs have different numbers) that can hold 2048 threads (64 warps), 16 blocks, 65,536 registers, and 64 KiB of shared memory. A kernel uses 256 threads per block, 64 registers per thread, and 16 KiB of shared memory per block. A block of 256 threads is 256 / 32 = 8 warps.

| Limit | Blocks that fit |
| --- | --- |
| Block slots | 16 |
| Threads: 2048 / 256 | 8 |
| Warps: 64 / 8 | 8 |
| Registers: 65,536 / (256 × 64) | 4 |
| Shared memory: 64 / 16 | 4 |

The smallest is 4 blocks. That is 4 × 8 = 32 resident warps, and 32 / 64 = **50% occupancy**. Registers and shared memory are the limits here: the SM still has free thread slots, but no free registers.

:::check id=chk-occupancy-calc
An SM holds at most 2048 threads, 64 warps, and 16 blocks, and has 65,536 registers and 64 KiB of shared memory. A kernel uses 128 threads per block, 32 registers per thread, and no shared memory. What is its occupancy?

- [ ] 25%
- [ ] 50%
- [x] 100%

A block is 4 warps. Threads allow 2048 / 128 = 16 blocks, warps allow 64 / 4 = 16, registers allow 65,536 / (128 × 32) = 16, and the block limit is 16. So 16 blocks fit, which is 64 warps out of 64.
:::

## Trade-offs

Giving each thread or block more resources can make each one faster, but fewer fit:

- **More registers per thread** means fewer spills to slow local memory, but fewer threads fit on the SM. **Fewer registers** fit more threads, but may cause spills.
- **More shared memory per block** allows more reuse, like bigger tiles. But with 64 KiB per SM, blocks of 8 KiB fit 8 at a time, and blocks of 32 KiB fit only 2.

There is no single right answer. That is why you measure.

## Choosing a block size

With the SM and kernel of the worked example (64 registers per thread, 16 KiB of shared memory per block):

| Threads per block | Resident warps | Occupancy |
| --- | --- | --- |
| 128 | 16 | 25% |
| 256 | 32 | 50% |
| 512 | 32 | 50% |
| 1024 | 32 | 50% |

Blocks of 128 threads are limited by shared memory: only 4 blocks fit, so 16 warps. From 256 threads on, the registers limit the SM to 1024 threads, so 32 warps. A good start is 128 or 256 threads, always a multiple of 32. Then try others and measure.

## Two kinds of parallelism

A warp can also hide its own latency, if its instructions do not all depend on each other. Compare:

```c
/* one chain: each line needs the one before */
float a = A[i];
float b = a * 2.0f;
float c = b + 1.0f;

/* two chains: the second load can start
   before the first one has finished */
float a = A[i];
float b = B[i];
float x = a * 2.0f;
float y = b + 1.0f;
```

Running many warps is **thread-level parallelism** (TLP). Having independent instructions inside one thread is **instruction-level parallelism** (ILP), the same idea as the multiple running sums of Lecture 4. Both help hide latency.

## Warp divergence

The 32 threads of a warp run **one instruction at a time, together**. This model is called **SIMT**: single instruction, multiple threads. Each thread still has its own variables and can take its own branch. But what happens when threads of one warp disagree at an `if`?

```c
if (threadIdx.x % 2 == 0)
    A[i] = A[i] * 2;
else
    A[i] = A[i] + 1;
```

In every warp, the even threads want one branch and the odd threads want the other. The warp runs the first branch with only the even threads switched on, then the second branch with only the odd threads switched on. Each branch keeps only half of the warp's 32 thread slots busy, so the warp takes the time of both branches. This is **warp divergence**.

Compare `if (threadIdx.x < 128)` in a block of 256 threads. Threads 0 to 127 are exactly warps 0 to 3, and threads 128 to 255 are warps 4 to 7. Every warp agrees, so no warp diverges. Both conditions split the threads in half, but only the first one splits inside the warps.

:::definition id=def-simt title="SIMT" source="Lecture 8 - GPU and CUDA.pdf"
**SIMT** (single instruction, multiple threads): the GPU model where the threads of a warp run the same instruction at the same time.
:::

:::definition id=def-warp-divergence title="Warp divergence" source="Lecture 8 - GPU and CUDA.pdf"
**Warp divergence**: when threads of one warp take different branches, so the warp runs each branch in turn with some threads switched off.
:::

:::check id=chk-divergence
A block has 256 threads. Which condition causes warp divergence?

- [ ] `if (threadIdx.x < 64)`
- [x] `if (threadIdx.x % 4 == 0)`
- [ ] `if (blockIdx.x == 0)`

With `threadIdx.x % 4 == 0`, every warp has some threads that take the branch and some that do not. `threadIdx.x < 64` splits on a warp boundary, since 64 is a multiple of 32, and `blockIdx.x` is the same for every thread of a block.
:::

## Occupancy is not the goal

Higher occupancy helps only until there are enough warps to hide the waiting. After that, more warps do not help, and a kernel that uses more registers or shared memory per thread can be faster at lower occupancy. The goal is the **shortest time**, not the highest occupancy.

So the work is a loop:

1. **Measure** the kernel's time, for example with CUDA events.
2. **Find the bottleneck**: too many bytes moved, too much waiting, divergence, or the math itself.
3. **Change** one thing: the access pattern, the data reuse, or the launch configuration.
4. **Measure again**, and check the result is still correct.

NVIDIA's tools, such as Nsight Compute and Nsight Systems, show where a kernel spends its time.

## What comes next

This lesson and the three before it were about the time inside the GPU. The last two lessons go back to the copies between the host and the device: first how to make each copy faster, then how to run copies at the same time as the kernels.
