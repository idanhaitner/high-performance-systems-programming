---
id: gpu-timing
title: "Measuring GPU speed: when a fast kernel loses"
sources:
  - "Lecture 8 - GPU and CUDA.pdf"
---

The previous lesson built a complete CUDA program. This lesson measures it. You will see that timing GPU code has a trap of its own, that "how fast is the kernel" and "how fast is the whole job" are different questions, and that a kernel 40 times faster than the CPU can still make the program slower.

## What exactly are you timing?

Lecture 4 said: measure before you optimize, and be clear about what you measure. On the GPU there are two very different times:

- **Kernel time** is only the time the GPU spends running the kernel.
- **End-to-end time** is everything the job needs: copying the input to the device, running the kernel, and copying the result back, plus small fixed costs.

$$
T_{\text{GPU, total}} \approx T_{\text{H2D}} + T_{\text{kernel}} + T_{\text{D2H}} + T_{\text{overhead}}
$$

The user only cares about the end-to-end time. A fast kernel does not help if the copies around it are slow.

## The trap: timing a launch that has not finished

Recall that a kernel launch returns right away. So this measurement is wrong:

```c
start = now();
vectorAdd<<<blocks, threads>>>(d_A, d_B, d_C, N);
/* the kernel may not even have started yet */
stop = now();
```

Here `now()` stands for any function that reads the clock, such as `omp_get_wtime()` from Lecture 7. This code measures how long it takes to **send** the kernel, not how long the kernel **runs**. The fix is to wait for the GPU before you read the clock each time:

```c
/* earlier GPU work must not leak into the timing */
cudaDeviceSynchronize();
start = now();
vectorAdd<<<blocks, threads>>>(d_A, d_B, d_C, N);
/* wait until the kernel has really finished */
cudaDeviceSynchronize();
stop = now();
```

The first wait makes sure older GPU work is not counted. The second makes sure the kernel is done.

:::check id=chk-timing-launch
A program reads the clock, launches a kernel, and reads the clock again, with no waiting in between. It reports 0.01 ms. What did it measure?

- [ ] The kernel's real running time, which is very short
- [x] Mostly the time to send the kernel to the GPU, because the launch returns before the kernel finishes
- [ ] The time of the kernel plus the copies around it

A launch is asynchronous, so the second clock read happens almost at once. To time the kernel itself, the host must wait for the GPU before reading the clock again.
:::

## Timing on the GPU itself: CUDA events

CUDA also has a clock that runs on the GPU. A **CUDA event** is a marker you put into the GPU's queue. When the GPU reaches the marker, it writes down the time. Two markers around a kernel give its time on the device:

```c
cudaEvent_t start, stop;
float ms;
cudaEventCreate(&start);
cudaEventCreate(&stop);

/* a marker before the kernel and one right after it */
cudaEventRecord(start);
vectorAdd<<<blocks, threads>>>(d_A, d_B, d_C, N);
cudaEventRecord(stop);

/* the host waits until the GPU reaches the second marker */
cudaEventSynchronize(stop);

/* the time between the two markers, in milliseconds */
cudaEventElapsedTime(&ms, start, stop);
cudaEventDestroy(start);
cudaEventDestroy(stop);
```

Record the second marker right after the launch, then wait for it. The time comes back in milliseconds.

## Two speedups

Lecture 5 defined speedup as the old time divided by the new time. With a GPU there are two of them, and they can tell very different stories:

$$
S_{\text{kernel}} = \frac{T_{\text{CPU}}}{T_{\text{kernel}}}
\qquad
S_{\text{end-to-end}} = \frac{T_{\text{CPU}}}{T_{\text{GPU, total}}}
$$

## Experiment 1: adding two arrays

An old experiment added two arrays of 25,600,000 floats, `C[i] = A[i] + B[i]`, on one CPU core and on a GPU. These numbers come from older hardware, but the lesson they teach still holds:

| | Time |
| --- | --- |
| CPU, one core | 62 ms |
| GPU, kernel only | 1.56 ms |
| GPU, end to end | 147.5 ms |

The kernel speedup is 62 / 1.56, about **40 times**. The end-to-end speedup is 62 / 147.5, about **0.42**: the GPU version takes more than twice as long as the CPU.

## Why did the GPU lose?

Count the bytes. Each element needs 4 bytes of `A`, 4 bytes of `B`, and 4 bytes of `C`. For 25.6 million elements that is about 102 MB per array, and about 307 MB copied in total. All of that, for **one addition per element**.

The copies and the other costs outside the kernel took about 99% of the end-to-end time, and the kernel about 1%. The GPU spent almost all its time waiting for data, and very little computing.

The useful measure is the **arithmetic intensity**: how much computing you do for each byte you move.

$$
\text{arithmetic intensity} = \frac{\text{floating-point operations}}{\text{bytes moved}}
$$

Here "bytes moved" means the bytes copied between the host and the device. Adding two arrays does 1 operation per 12 bytes, which is very low.

:::definition id=def-arithmetic-intensity title="Arithmetic intensity" source="Lecture 8 - GPU and CUDA.pdf"
**Arithmetic intensity**: the number of calculations done for each byte of data moved. Work with a low intensity spends most of its time moving data.
:::

## Experiment 2: more work for the same data

The second experiment kept the same arrays and the same copies, but did more math per element: `C[i] = sinf(sinf(A[i] * B[i]))`.

| | Experiment 1: `A + B` | Experiment 2: `sin(sin(A · B))` |
| --- | --- | --- |
| CPU | 62 ms | 249 ms |
| GPU kernel | 1.56 ms | 1.8 ms |
| GPU end to end | 147.5 ms | 147 ms |
| End-to-end speedup | 0.42 (slower) | 1.7 (faster) |

The CPU got 4 times slower, because it does all that math one element at a time. The GPU kernel barely changed: it spends most of its time waiting for memory, and the extra math fits into that waiting. The copies cost the same as before. With more work per byte, the GPU now wins.

:::check id=chk-intensity
A job copies 400 MB to the GPU and back, and does one addition per element. Which change is most likely to make the GPU version beat the CPU?

- [ ] A faster kernel, since the kernel is the GPU's part of the work
- [x] Doing much more calculation on the same data before copying it back, so the copy cost is shared by more work
- [ ] Splitting the copy into two copies of 200 MB, one after the other

With one addition per element, almost all of the time is copying, so a faster kernel changes little. Doing more work per byte moved, or moving fewer bytes, is what changes the total.
:::

## Making the GPU worth it

Three ways to make the copies matter less:

1. **Do more work per byte.** Send the GPU jobs with high arithmetic intensity.
2. **Copy less.** Send only what the kernel needs, and bring back only what the host needs.
3. **Keep data on the GPU.** If one kernel's output is the next kernel's input, leave it in device memory. Do not copy it to the host and back between kernels.

```text
wasteful:  host → K1 → host → K2 → host → K3 → host
better:    host → K1 → K2 → K3 → host
```

Here K1, K2, and K3 are three kernels that run one after another.

Look at the whole job, not just the kernel.

## What comes next

Copies between the host and the device are only one kind of data movement. Inside the GPU, threads also wait for memory. The next lesson looks at the GPU's own memories and how to read them quickly.
