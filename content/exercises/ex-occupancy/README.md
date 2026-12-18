---
title: Work out a kernel's occupancy
---

An SM, one of the GPU's processing units, can only hold as many blocks as its scarcest resource allows: thread slots, warp slots, block slots, registers, or shared memory. A warp is a group of 32 threads. Occupancy is the number of resident warps, the warps the SM holds at once, as a share of the most it can hold.

Take an SM that holds at most 2048 threads, 64 warps, and 16 blocks, and has 65,536 registers and 65,536 bytes of shared memory. Write `occupancy_percent(threads, regs, shared)`, where `threads` is the number of threads per block (from 32 to 1024), `regs` the registers each thread uses (1 or more), and `shared` the bytes of shared memory each block uses (0 or more). A block needs `threads / 32` warps, rounded up. Find how many blocks fit under each limit, take the smallest, and return the resident warps as a percentage of 64, rounded down to a whole number. A `shared` of 0 sets no limit.

You are done when Submit shows all five cases passing.

:::example
**Input:** `occupancy_percent(256, 64, 16384)`

**Output:** 50. Threads allow 8 blocks, warps 8, registers 65,536 / (256 × 64) = 4, shared memory 65,536 / 16,384 = 4, and the block limit 16. So 4 blocks of 8 warps fit, 32 of 64 warps.
:::

:::hint
Work out five numbers of blocks: 16, `2048 / threads`, `64 / warps`, `65536 / (threads * regs)`, and `65536 / shared` when `shared` is more than 0. The smallest one wins.
:::

:::hint
Multiply before dividing for the percentage: `blocks * warps * 100 / 64`.
:::

:::case name="worked example"
256 threads, 64 registers, 16 KiB of shared memory.
:::

:::case name="full"
128 threads, 32 registers, no shared memory.
:::

:::case name="partial warps"
96 threads, which is 3 warps, with 40 registers and no shared memory.
:::

:::case name="register limited"
256 threads using 128 registers each.
:::

:::case name="shared limited"
128 threads, 16 registers, and 48 KiB of shared memory per block.
:::
